; SPDX-License-Identifier: AGPL-3.0-only
; 1420MHz Drift Scan Studio V5.6 BETA (081226) - processing engines, x86-64 assembly (machine code) version.
; Copyright (C) 2026 Andrew Thornett - astronomy.me.uk - GNU AGPL-3.0 (see LICENSE.txt). Permanent BETA: no
; guarantees, use at your own risk.
;
; Hand-written x86-64 assembly (NASM syntax) of the same three routines as the Python reference, C++ and Rust
; versions. Every exported function takes ONE pointer to a plain structure and returns a 64-bit integer, so only the
; register holding that pointer differs between Windows (rcx) and Linux (rdi). Uses only xmm0-xmm3 (Windows keeps
; xmm6-xmm15), saves every general register it uses, and calls nothing outside this file (no C library).
;
;   ezr_parse_rows   ezCol data lines -> rows of doubles, correctly rounded exactly as Python's float() does: a fast
;                    exact path for up to 15-16 digits and exponents up to 22, the Eisel-Lemire algorithm (128-bit
;                    powers of five, pow5_128.inc) for everything else; numbers with more than 18 significant digits
;                    are checked with the 18-digit value and the next one up (x87 estimate if they ever disagree)
;   ezr_runorder2d   running k-th smallest in a window of w along each row (interior points only)
;   ezr_runmean2d    running mean along each row (interior points only)
;
; Build (Windows): nasm -f win64 -DWIN64 ezra_engines.asm -o ezra_engines_asm.obj
;                  python3 -m ziglang cc -target x86_64-windows-gnu -shared -nostdlib -o ezra_engines_asm.dll
;                  ezra_engines_asm.obj
; Build (Linux):   nasm -f elf64 ezra_engines.asm -o ezra_engines_asm.o
;                  ld -shared -o libezra_engines_asm.so ezra_engines_asm.o

default rel
bits 64

%ifdef WIN64
  %define ARG1 rcx
  %macro EXPORTFN 1
    global %1
  %endmacro
%else
  %define ARG1 rdi
  %macro EXPORTFN 1
    global %1:function
  %endmacro
%endif

%macro SAVE 0
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    push rsi
    push rdi
%endmacro

%macro RESTORE 0
    pop rdi
    pop rsi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
%endmacro

; jump to %2 if the byte register %1 is NOT white space (space, tab, CR, VT, FF)
%macro JNOTSPACE 2
    cmp %1, 32
    je %%sp
    cmp %1, 9
    jb %2
    cmp %1, 13
    ja %2
%%sp:
%endmacro

; jump to %2 if the byte register %1 IS white space
%macro JSPACE 2
    cmp %1, 32
    je %2
    cmp %1, 9
    jb %%no
    cmp %1, 13
    jbe %2
%%no:
%endmacro

; jump to %2 if the byte at memory operand %1 is not a decimal digit (uses eax)
%macro JNOTDIGIT 2
    movzx eax, byte %1
    sub eax, '0'
    cmp eax, 9
    ja %2
%endmacro

%ifdef WIN64
section .rdata rdata align=16
%else
section .rodata align=16
%endif
align 16
NL16:     times 16 db 10
SIGNMASK: dq 0x8000000000000000, 0
P10:      dq 1.0e0, 1.0e1, 1.0e2, 1.0e3, 1.0e4, 1.0e5, 1.0e6, 1.0e7, 1.0e8, 1.0e9, 1.0e10, 1.0e11
          dq 1.0e12, 1.0e13, 1.0e14, 1.0e15, 1.0e16, 1.0e17, 1.0e18, 1.0e19, 1.0e20, 1.0e21, 1.0e22
E22:      dq 1.0e22
align 16
POW5:
%include "pow5_128.inc"
align 16
P10X:                                   ; 10^0 .. 10^27 as 80-bit numbers (all exact), 16 bytes apart
%assign k 0
%rep 28
          dt 1.0e %+ k
          times 6 db 0
%assign k k+1
%endrep
QNAN:     dq 0x7FF8000000000000
PINF:     dq 0x7FF0000000000000
NINF:     dq 0xFFF0000000000000
NAME:     db "Assembly (x86-64)", 0

section .text

EXPORTFN ezr_version
EXPORTFN ezr_name
EXPORTFN ezr_parse_rows
EXPORTFN ezr_runorder2d
EXPORTFN ezr_runmean2d

ezr_version:
    mov eax, 10000                      ; engines interface 1.0
    ret

ezr_name:
    lea rax, [NAME]
    ret

; ----------------------------------------------------------------------------------------------- parse_number
; in:  rsi = start of the token, rdx = end of the line
; out: rax = address after the number (0 = not a number), xmm0 = value
; uses rax, rcx, r8-r11, xmm0 (r12 saved and restored); keeps rsi, rdx and everything else
parse_number:
    mov r8, rsi                         ; p
    xor r9d, r9d                        ; flags: 1 minus, 2 digits seen, 4 extra digits dropped, 8 exponent minus
    cmp r8, rdx
    jae .fail
    mov al, [r8]
    cmp al, '-'
    je .minus
    cmp al, '+'
    jne .nosign
    inc r8
    jmp .nosign
.minus:
    or r9d, 1
    inc r8
.nosign:
    cmp r8, rdx
    jae .fail
    movzx eax, byte [r8]
    or eax, 0x20
    cmp eax, 'n'
    je .nan
    cmp eax, 'i'
    je .inf
    xor r10d, r10d                      ; m (mantissa, at most 18 digits)
    xor ecx, ecx                        ; significant digits in m
    xor r11d, r11d                      ; decimal exponent
.intd:
    cmp r8, rdx
    jae .intend
    movzx eax, byte [r8]
    sub eax, '0'
    cmp eax, 9
    ja .intend
    or r9d, 2
    cmp ecx, 18
    jae .intextra
    lea r10, [r10 + r10*4]
    lea r10, [rax + r10*2]              ; m = 10 m + digit
    test r10, r10
    jz .intnext
    inc ecx
    jmp .intnext
.intextra:
    inc r11
    or r9d, 4
.intnext:
    inc r8
    jmp .intd
.intend:
    cmp r8, rdx
    jae .mant
    movzx eax, byte [r8]
    cmp eax, '.'
    je .dot
    cmp eax, ','
    jne .mant
.dot:                                   ; a point counts if a digit follows it or digits came before it
    lea rax, [r8 + 1]
    cmp rax, rdx
    jae .dotnodigit
    movzx eax, byte [r8 + 1]
    sub eax, '0'
    cmp eax, 9
    jbe .dotok
.dotnodigit:
    test r9d, 2
    jz .mant
.dotok:
    inc r8
.fracd:
    cmp r8, rdx
    jae .mant
    movzx eax, byte [r8]
    sub eax, '0'
    cmp eax, 9
    ja .mant
    or r9d, 2
    cmp ecx, 18
    jae .fracextra
    lea r10, [r10 + r10*4]
    lea r10, [rax + r10*2]
    test r10, r10
    jz .fracz
    inc ecx
.fracz:
    dec r11
    jmp .fracnext
.fracextra:
    or r9d, 4
.fracnext:
    inc r8
    jmp .fracd
.mant:
    test r9d, 2
    jz .fail                            ; no digits at all
    cmp r8, rdx
    jae .scale
    movzx eax, byte [r8]
    or eax, 0x20
    cmp eax, 'e'
    jne .scale
    push r12
    lea rcx, [r8 + 1]                   ; q
    xor r12d, r12d                      ; exponent value
    cmp rcx, rdx
    jae .expnone
    movzx eax, byte [rcx]
    cmp eax, '-'
    je .expminus
    cmp eax, '+'
    jne .expdig0
    inc rcx
    jmp .expdig0
.expminus:
    or r9d, 8
    inc rcx
.expdig0:
    cmp rcx, rdx
    jae .expnone
    movzx eax, byte [rcx]
    sub eax, '0'
    cmp eax, 9
    ja .expnone                         ; 'e' without digits is not part of the number
.expd:
    cmp rcx, rdx
    jae .expend
    movzx eax, byte [rcx]
    sub eax, '0'
    cmp eax, 9
    ja .expend
    cmp r12, 100000
    jae .expskip
    lea r12, [r12 + r12*4]
    lea r12, [rax + r12*2]
.expskip:
    inc rcx
    jmp .expd
.expend:
    test r9d, 8
    jz .exppos
    neg r12
.exppos:
    add r11, r12
    mov r8, rcx
.expnone:
    pop r12
.scale:
    mov rax, 1
    shl rax, 53
    cmp r10, rax
    ja .lem                             ; more than 53 bits of mantissa
    cmp r11, 22
    jg .lem
    cmp r11, -22
    jl .lem
    cvtsi2sd xmm0, r10                  ; exact: m <= 2^53
    test r11, r11
    jz .sign
    jg .mulup
    mov rax, r11
    neg rax
    lea rcx, [P10]
    divsd xmm0, [rcx + rax*8]           ; one correctly rounded division (10^22 is exact)
    jmp .sign
.mulup:
    lea rcx, [P10]
    mulsd xmm0, [rcx + r11*8]
    jmp .sign
.lem:                                   ; Eisel-Lemire: correctly rounded, as Python's float()
    test r10, r10
    jz .zero
    cmp r11, -342
    jl .zero
    cmp r11, 308
    jg .infinity
    mov rax, r10
    call lemire
    test r9d, 4
    jz .bits                            ; all digits were used: rax is the answer
    push rax                            ; digits were dropped: the answer must be the same for m and m + 1
    lea rax, [r10 + 1]
    call lemire
    pop rcx
    cmp rax, rcx
    jne .x87                            ; (practically never) between two doubles: x87 estimate
.bits:
    movq xmm0, rax
    jmp .sign
.zero:
    xorpd xmm0, xmm0
    jmp .sign
.infinity:
    movsd xmm0, [PINF]
    jmp .sign
.x87:                                   ; 64-bit mantissa arithmetic, then one rounding to double
    sub rsp, 24
    fnstcw [rsp + 16]                   ; keep the caller's control word
    mov word [rsp + 18], 0x037F         ; extended precision, round to nearest, exceptions masked
    fldcw [rsp + 18]
    mov [rsp], r10
    fild qword [rsp]                    ; m, exact (m < 2^63)
    mov rax, r11
    test rax, rax
    jz .x87done
    jg .x87mul
    neg rax
.x87div:
    cmp rax, 27
    jle .x87divlast
    lea rcx, [P10X]
    fld tword [rcx + 27*16]
    fdivp st1, st0
    sub rax, 27
    jmp .x87div
.x87divlast:
    shl rax, 4
    lea rcx, [P10X]
    fld tword [rcx + rax]               ; 10^k, exact for k <= 27
    fdivp st1, st0
    jmp .x87done
.x87mul:
    cmp rax, 27
    jle .x87mullast
    lea rcx, [P10X]
    fld tword [rcx + 27*16]
    fmulp st1, st0
    sub rax, 27
    jmp .x87mul
.x87mullast:
    shl rax, 4
    lea rcx, [P10X]
    fld tword [rcx + rax]
    fmulp st1, st0
.x87done:
    fstp qword [rsp + 8]                ; round to double
    fldcw [rsp + 16]
    movsd xmm0, [rsp + 8]
    add rsp, 24
.sign:
    test r9d, 1
    jz .ret
    xorpd xmm0, [SIGNMASK]
.ret:
    mov rax, r8
    ret
.nan:
    lea rax, [r8 + 3]
    cmp rax, rdx
    ja .fail
    movzx eax, byte [r8 + 1]
    or eax, 0x20
    cmp eax, 'a'
    jne .fail
    movzx eax, byte [r8 + 2]
    or eax, 0x20
    cmp eax, 'n'
    jne .fail
    add r8, 3
    movsd xmm0, [QNAN]
    mov rax, r8
    ret
.inf:
    lea rax, [r8 + 3]
    cmp rax, rdx
    ja .fail
    movzx eax, byte [r8 + 1]
    or eax, 0x20
    cmp eax, 'n'
    jne .fail
    movzx eax, byte [r8 + 2]
    or eax, 0x20
    cmp eax, 'f'
    jne .fail
    add r8, 3
    lea rax, [r8 + 5]                   ; optional "inity"
    cmp rax, rdx
    ja .infval
    movzx eax, byte [r8]
    or eax, 0x20
    cmp eax, 'i'
    jne .infval
    movzx eax, byte [r8 + 1]
    or eax, 0x20
    cmp eax, 'n'
    jne .infval
    movzx eax, byte [r8 + 2]
    or eax, 0x20
    cmp eax, 'i'
    jne .infval
    movzx eax, byte [r8 + 3]
    or eax, 0x20
    cmp eax, 't'
    jne .infval
    movzx eax, byte [r8 + 4]
    or eax, 0x20
    cmp eax, 'y'
    jne .infval
    add r8, 5
.infval:
    movsd xmm0, [PINF]
    test r9d, 1
    jz .infret
    movsd xmm0, [NINF]
.infret:
    mov rax, r8
    ret
.fail:
    xor eax, eax
    ret

; ----------------------------------------------------------------------------------------------- lemire
; Eisel-Lemire decimal to binary64 (as in the fast_float library): w x 10^q, correctly rounded.
; in:  rax = w (not 0), r11 = q (-342 .. 308)
; out: rax = the IEEE-754 bits of the (positive) double; every other register is kept
lemire:
    push rbx
    push rdx
    push r8
    push r12
    push r13
    push r14
    push rcx
    mov rbx, rax
    bsr rcx, rbx
    xor ecx, 63                         ; lz = leading zero bits of w
    mov r14, rcx
    shl rbx, cl                         ; w normalised: top bit set
    mov rax, r11
    add rax, 342
    shl rax, 4
    lea r12, [POW5]
    add r12, rax                        ; this q's entry: high qword, low qword
    mov rax, rbx
    mul qword [r12]                     ; rdx:rax = w x high
    mov r13, rdx                        ; product high
    mov r8, rax                         ; product low
    mov rax, r13
    and eax, 0x1FF
    cmp eax, 0x1FF
    jne .prod                           ; the low bits decide: no need for the second product
    mov rax, rbx
    mul qword [r12 + 8]                 ; rdx = high part of w x low
    add r8, rdx
    adc r13, 0
.prod:
    mov rcx, r13
    shr rcx, 63                         ; upperbit
    mov rbx, rcx
    add rcx, 9                          ; shift = upperbit + 64 - 52 - 3
    mov rax, r13
    shr rax, cl                         ; mantissa (54-55 bits)
    mov r12, rcx
    mov rdx, r11
    imul rdx, rdx, 217706               ; power2 = ((217706 q) >> 16) + 63 + upperbit - lz + 1023
    sar rdx, 16
    add rdx, 63 + 1023
    add rdx, rbx
    sub rdx, r14
    test rdx, rdx
    jg .lnormal
    mov rcx, 1                          ; subnormal result
    sub rcx, rdx
    cmp rcx, 64
    jge .lzero
    shr rax, cl
    mov rcx, rax
    and rcx, 1
    add rax, rcx
    shr rax, 1
    mov rcx, 1
    shl rcx, 52
    xor edx, edx
    cmp rax, rcx
    jb .lassemble
    mov edx, 1
    jmp .lassemble
.lnormal:
    cmp r8, 1                           ; exactly half way? (only possible for q in -4 .. 23)
    ja .lround
    cmp r11, -4
    jl .lround
    cmp r11, 23
    jg .lround
    mov rcx, rax
    and rcx, 3
    cmp rcx, 1
    jne .lround
    mov rcx, r12
    mov rbx, rax
    shl rbx, cl
    cmp rbx, r13
    jne .lround
    and rax, -2                         ; round half to even
.lround:
    mov rcx, rax
    and rcx, 1
    add rax, rcx
    shr rax, 1
    mov rcx, 1
    shl rcx, 53
    cmp rax, rcx
    jb .lfit
    mov rax, 1
    shl rax, 52
    inc rdx
.lfit:
    mov rcx, 1
    shl rcx, 52
    not rcx
    and rax, rcx                        ; drop the implicit leading bit
    cmp rdx, 0x7FF
    jl .lassemble
    mov edx, 0x7FF                      ; overflow: infinity
    xor eax, eax
.lassemble:
    shl rdx, 52
    or rax, rdx
    jmp .lout
.lzero:
    xor eax, eax
.lout:
    pop rcx
    pop r14
    pop r13
    pop r12
    pop r8
    pop rdx
    pop rbx
    ret

; ----------------------------------------------------------------------------------------------- ezr_parse_rows
; ParseArgs: buf 0, len 8, nbins 16, vals 24, flags 32, offs 40, maxrows 48, nrej 56, nrows 64, nbins_out 72
; locals: [rsp] timestamp address, [rsp+8] values on this line, [rsp+16] reference flag
ezr_parse_rows:
    SAVE
    sub rsp, 40
    mov rbx, ARG1
    mov rbp, [rbx + 16]                 ; nb
    mov qword [rbx + 56], 0
    mov qword [rbx + 64], 0
    mov [rbx + 72], rbp
    mov rax, -1
    test rbp, rbp
    jle .done
    mov r12, [rbx]                      ; p = start of the next line
    mov r13, r12
    add r13, [rbx + 8]                  ; end of the buffer
    xor r14d, r14d                      ; rows stored
    xor r15d, r15d                      ; lines rejected
.line:
    cmp r12, r13
    jae .finish
    mov rsi, r12                        ; q
    mov rdx, r12                        ; search for the end of the line
.nlvec:
    lea rax, [rdx + 16]
    cmp rax, r13
    ja .nlbyte
    movdqu xmm0, [rdx]
    pcmpeqb xmm0, [NL16]
    pmovmskb eax, xmm0
    test eax, eax
    jnz .nl16
    add rdx, 16
    jmp .nlvec
.nl16:
    bsf eax, eax
    add rdx, rax
    jmp .nlgot
.nlbyte:
    cmp rdx, r13
    jae .nlgot
    cmp byte [rdx], 10
    je .nlgot
    inc rdx
    jmp .nlbyte
.nlgot:                                 ; rdx = end of this line
    lea r12, [rdx + 1]
    cmp rdx, r13
    jb .lsp
    mov r12, r13
.lsp:                                   ; leading white space
    cmp rsi, rdx
    jae .line
    mov al, [rsi]
    JNOTSPACE al, .lspdone
    inc rsi
    jmp .lsp
.lspdone:                               ; a data line starts like 2026-12-08T  (\d{4}-\d\d-\d\dT)
    mov rax, rdx
    sub rax, rsi
    cmp rax, 11
    jl .line
    JNOTDIGIT [rsi], .line
    JNOTDIGIT [rsi + 1], .line
    JNOTDIGIT [rsi + 2], .line
    JNOTDIGIT [rsi + 3], .line
    cmp byte [rsi + 4], '-'
    jne .line
    JNOTDIGIT [rsi + 5], .line
    JNOTDIGIT [rsi + 6], .line
    cmp byte [rsi + 7], '-'
    jne .line
    JNOTDIGIT [rsi + 8], .line
    JNOTDIGIT [rsi + 9], .line
    cmp byte [rsi + 10], 'T'
    jne .line
    cmp r14, [rbx + 48]
    jge .finish                         ; no room for more rows
    mov [rsp], rsi
.tsk:                                   ; skip the timestamp
    cmp rsi, rdx
    jae .tsdone
    mov al, [rsi]
    JSPACE al, .tsdone
    inc rsi
    jmp .tsk
.tsdone:
    mov rax, r14
    imul rax, rbp
    mov rdi, [rbx + 24]
    lea rdi, [rdi + rax*8]              ; this row in vals
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
.tok:
    cmp rsi, rdx
    jae .eol
    mov al, [rsi]
    JNOTSPACE al, .tokstart
    inc rsi
    jmp .tok
.tokstart:
    call parse_number
    test rax, rax
    jz .notnum
    cmp rax, rdx
    jae .numok
    mov cl, [rax]
    JNOTSPACE cl, .notnum               ; the token goes on after the number: not a number
.numok:
    mov rcx, [rsp + 8]
    cmp rcx, rbp
    jae .nostore
    movsd [rdi + rcx*8], xmm0
.nostore:
    inc rcx
    mov [rsp + 8], rcx
    mov rsi, rax
    jmp .tok
.notnum:                                ; only a lone R (reference row) may end the line
    mov al, [rsi]
    or al, 0x20
    cmp al, 'r'
    jne .bad
    lea rax, [rsi + 1]
.rsp:
    cmp rax, rdx
    jae .isref
    mov cl, [rax]
    JNOTSPACE cl, .bad
    inc rax
    jmp .rsp
.isref:
    mov qword [rsp + 16], 1
.eol:
    cmp [rsp + 8], rbp
    jne .bad
    mov rax, [rbx + 32]
    mov rcx, [rsp + 16]
    mov [rax + r14], cl                 ; flags[rows]
    mov rax, [rsp]
    sub rax, [rbx]
    mov rcx, [rbx + 40]
    mov [rcx + r14*8], rax              ; offs[rows] = timestamp - buf
    inc r14
    jmp .line
.bad:
    inc r15
    jmp .line
.finish:
    mov [rbx + 56], r15
    mov [rbx + 64], r14
    mov rax, r14
.done:
    add rsp, 40
    RESTORE
    ret

; ----------------------------------------------------------------------------------------------- ezr_runorder2d
; OrderArgs: in 0, out 8, rows 16, n 24, w 32, k 40.  The sorted window s[] (up to 255 doubles) is on the stack.
ezr_runorder2d:
    SAVE
    sub rsp, 2056
    mov rbx, ARG1
    mov r8,  [rbx]                      ; in
    mov r9,  [rbx + 8]                  ; out
    mov r10, [rbx + 16]                 ; rows
    mov r11, [rbx + 24]                 ; n
    mov r12, [rbx + 32]                 ; w
    mov r13, [rbx + 40]                 ; k
    mov rax, -1
    cmp r12, 1
    jl .done
    test r12, 1
    jz .done
    cmp r12, 255
    jg .done
    test r13, r13
    js .done
    cmp r13, r12
    jge .done
    cmp r11, r12
    jl .done
    mov r15, r12
    shr r15, 1                          ; h
    xor r14d, r14d                      ; row
.row:
    cmp r14, r10
    jge .ok
    mov rax, r14
    imul rax, r11
    lea rsi, [r8 + rax*8]               ; x
    lea rdi, [r9 + rax*8]               ; o
    xor ecx, ecx                        ; first window: insertion sort of x[0 .. w-1]
.ins:
    cmp rcx, r12
    jge .insdone
    movsd xmm0, [rsi + rcx*8]
    mov rdx, rcx
.insloop:
    test rdx, rdx
    jz .insput
    movsd xmm2, [rsp + rdx*8 - 8]
    ucomisd xmm2, xmm0
    jbe .insput                         ; s[i-1] <= v
    movsd [rsp + rdx*8], xmm2
    dec rdx
    jmp .insloop
.insput:
    movsd [rsp + rdx*8], xmm0
    inc rcx
    jmp .ins
.insdone:
    movsd xmm0, [rsp + r13*8]
    movsd [rdi + r15*8], xmm0           ; o[h] = s[k]
    lea rbp, [r15 + 1]                  ; c
.slide:
    mov rax, r11
    sub rax, r15
    cmp rbp, rax
    jge .nextrow
    mov rax, rbp
    sub rax, r15
    movsd xmm1, [rsi + rax*8 - 8]       ; leaving: x[c-h-1]
    mov rax, rbp
    add rax, r15
    movsd xmm3, [rsi + rax*8]           ; entering: x[c+h]
    xor edx, edx
.find:
    cmp rdx, r12
    jge .notfound
    movsd xmm2, [rsp + rdx*8]
    ucomisd xmm2, xmm1
    jne .findnext
    jp .findnext
    jmp .right
.findnext:
    inc rdx
    jmp .find
.notfound:
    lea rdx, [r12 - 1]
.right:
    lea rax, [rdx + 1]
    cmp rax, r12
    jge .left
    movsd xmm2, [rsp + rax*8]
    ucomisd xmm2, xmm3
    jae .left                           ; s[i+1] >= y
    movsd [rsp + rdx*8], xmm2
    mov rdx, rax
    jmp .right
.left:
    test rdx, rdx
    jz .put
    movsd xmm2, [rsp + rdx*8 - 8]
    ucomisd xmm2, xmm3
    jbe .put                            ; s[i-1] <= y
    movsd [rsp + rdx*8], xmm2
    dec rdx
    jmp .left
.put:
    movsd [rsp + rdx*8], xmm3
    movsd xmm0, [rsp + r13*8]
    movsd [rdi + rbp*8], xmm0           ; o[c] = s[k]
    inc rbp
    jmp .slide
.nextrow:
    inc r14
    jmp .row
.ok:
    mov rax, r10
.done:
    add rsp, 2056
    RESTORE
    ret

; ----------------------------------------------------------------------------------------------- ezr_runmean2d
; MeanArgs: in 0, out 8, rows 16, n 24, w 32
ezr_runmean2d:
    SAVE
    mov rbx, ARG1
    mov r8,  [rbx]
    mov r9,  [rbx + 8]
    mov r10, [rbx + 16]
    mov r11, [rbx + 24]
    mov r12, [rbx + 32]
    mov rax, -1
    cmp r12, 1
    jl .done
    test r12, 1
    jz .done
    cmp r11, r12
    jl .done
    mov r13, r12
    shr r13, 1                          ; h
    cvtsi2sd xmm1, r12                  ; w as a double
    xor r14d, r14d
.row:
    cmp r14, r10
    jge .ok
    mov rax, r14
    imul rax, r11
    lea rsi, [r8 + rax*8]
    lea rdi, [r9 + rax*8]
    mov r15, r13                        ; c = h
    mov rbp, r11
    sub rbp, r13                        ; up to n - h
.col:
    cmp r15, rbp
    jge .nextrow
    xorpd xmm0, xmm0
    mov rcx, r15
    sub rcx, r13
    mov rdx, r15
    add rdx, r13
.sum:                                   ; left to right, as numpy does for short windows
    addsd xmm0, [rsi + rcx*8]
    inc rcx
    cmp rcx, rdx
    jle .sum
    divsd xmm0, xmm1
    movsd [rdi + r15*8], xmm0
    inc r15
    jmp .col
.nextrow:
    inc r14
    jmp .row
.ok:
    mov rax, r10
.done:
    RESTORE
    ret

%ifdef WIN64
; a DLL needs an entry point; this one has nothing to set up
global DllMainCRTStartup
DllMainCRTStartup:
    mov eax, 1
    ret

section .drectve info
    db '-export:ezr_version -export:ezr_name -export:ezr_parse_rows -export:ezr_runorder2d -export:ezr_runmean2d '
%else
section .note.GNU-stack noalloc noexec nowrite progbits
%endif
