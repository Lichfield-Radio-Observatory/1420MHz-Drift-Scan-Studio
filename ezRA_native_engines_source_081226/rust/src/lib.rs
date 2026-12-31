// SPDX-License-Identifier: AGPL-3.0-only
// 1420MHz Drift Scan Studio V5.6 BETA (081226) - processing engines, Rust version.
// Copyright (C) 2026 Andrew Thornett - astronomy.me.uk - GNU AGPL-3.0 (see LICENSE.txt). Permanent BETA: no
// guarantees, use at your own risk.
//
// The same three routines as the Python reference, the C++ and the assembly versions; every exported function takes
// ONE pointer to a #[repr(C)] structure and returns an i64 (see ezra_engines.cpp for the description).
// Build (Linux):   cargo build --release
// Build (Windows): cargo zigbuild --release --target x86_64-pc-windows-gnu
#![allow(clippy::missing_safety_doc)]
use std::os::raw::c_char;

#[repr(C)]
pub struct ParseArgs {
    buf: *const u8,
    len: i64,
    nbins: i64,
    vals: *mut f64,
    flags: *mut u8,
    offs: *mut i64,
    maxrows: i64,
    nrej: i64,
    nrows: i64,
    nbins_out: i64,
}

#[repr(C)]
pub struct OrderArgs {
    input: *const f64,
    out: *mut f64,
    rows: i64,
    n: i64,
    w: i64,
    k: i64,
}

#[repr(C)]
pub struct MeanArgs {
    input: *const f64,
    out: *mut f64,
    rows: i64,
    n: i64,
    w: i64,
}

const P10: [f64; 23] = [1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16,
                        1e17, 1e18, 1e19, 1e20, 1e21, 1e22];

#[inline]
fn is_space(c: u8) -> bool {
    c == b' ' || c == b'\t' || c == b'\r' || c == 0x0b || c == 0x0c
}

#[inline]
fn is_digit(c: u8) -> bool {
    c.is_ascii_digit()
}

/// One number at s[p..end]: Some((value, index after it)) or None. Same rules as the C++ version.
fn parse_number(s: &[u8], mut p: usize, end: usize) -> Option<(f64, usize)> {
    let start = p;
    let mut neg = false;
    if p < end && (s[p] == b'+' || s[p] == b'-') {
        neg = s[p] == b'-';
        p += 1;
    }
    if p < end && matches!(s[p] | 0x20, b'n' | b'i') {
        let word: &[u8; 3] = if (s[p] | 0x20) == b'n' { b"nan" } else { b"inf" };
        for &c in word.iter() {
            if p >= end || (s[p] | 0x20) != c {
                return None;
            }
            p += 1;
        }
        if word[0] == b'i' && end - p >= 5 && s[p..p + 5].iter().zip(b"inity").all(|(a, b)| (a | 0x20) == *b) {
            p += 5;
        }
        let v = if word[0] == b'n' { f64::NAN } else if neg { f64::NEG_INFINITY } else { f64::INFINITY };
        return Some((v, p));
    }
    let mut m: u64 = 0;
    let mut nd = 0;
    let mut e10: i64 = 0;
    let mut any = false;
    let mut extra = false;
    while p < end && is_digit(s[p]) {
        any = true;
        if nd < 18 {
            m = m * 10 + (s[p] - b'0') as u64;
            if m != 0 {
                nd += 1;
            }
        } else {
            e10 += 1;
            extra = true;
        }
        p += 1;
    }
    if p < end && (s[p] == b'.' || s[p] == b',') && ((p + 1 < end && is_digit(s[p + 1])) || any) {
        p += 1;
        while p < end && is_digit(s[p]) {
            any = true;
            if nd < 18 {
                m = m * 10 + (s[p] - b'0') as u64;
                if m != 0 {
                    nd += 1;
                }
                e10 -= 1;
            } else {
                extra = true;
            }
            p += 1;
        }
    }
    if !any {
        return None;
    }
    if p < end && (s[p] == b'e' || s[p] == b'E') {
        let mut q = p + 1;
        let mut eneg = false;
        if q < end && (s[q] == b'+' || s[q] == b'-') {
            eneg = s[q] == b'-';
            q += 1;
        }
        if q < end && is_digit(s[q]) {
            let mut ex: i64 = 0;
            while q < end && is_digit(s[q]) {
                if ex < 100000 {
                    ex = ex * 10 + (s[q] - b'0') as i64;
                }
                q += 1;
            }
            e10 += if eneg { -ex } else { ex };
            p = q;
        }
    }
    if extra || m > (1u64 << 53) || !(-22..=22).contains(&e10) {
        // beyond the exact fast path: the standard library's correctly rounded conversion
        let t: String = s[start..p].iter().map(|&c| if c == b',' { '.' } else { c as char }).collect();
        return t.parse::<f64>().ok().map(|v| (v, p));
    }
    let mut x = m as f64; // exact: m <= 2^53
    if e10 < 0 {
        x /= P10[(-e10) as usize];
    } else if e10 > 0 {
        x *= P10[e10 as usize];
    }
    Some((if neg { -x } else { x }, p))
}

fn ts_like(s: &[u8], q: usize, le: usize) -> bool {
    if le < q + 11 {
        return false;
    }
    let pat = b"dddd-dd-ddT";
    for i in 0..11 {
        let c = s[q + i];
        if pat[i] == b'd' {
            if !is_digit(c) {
                return false;
            }
        } else if c != pat[i] {
            return false;
        }
    }
    true
}

#[no_mangle]
pub extern "C" fn ezr_version() -> i64 {
    10000
}

#[no_mangle]
pub extern "C" fn ezr_name() -> *const c_char {
    b"Rust\0".as_ptr() as *const c_char
}

#[no_mangle]
pub unsafe extern "C" fn ezr_parse_rows(a: *mut ParseArgs) -> i64 {
    let a = &mut *a;
    let nb = a.nbins;
    a.nrej = 0;
    a.nrows = 0;
    a.nbins_out = nb;
    if nb <= 0 || a.len < 0 {
        return -1;
    }
    let s = std::slice::from_raw_parts(a.buf, a.len as usize);
    let end = s.len();
    let nbu = nb as usize;
    let mut p = 0usize;
    let mut rows: i64 = 0;
    let mut rej: i64 = 0;
    while p < end {
        let ls = p;
        let le = match s[p..].iter().position(|&c| c == b'\n') {
            Some(i) => p + i,
            None => end,
        };
        p = if le < end { le + 1 } else { end };
        let mut q = ls;
        while q < le && is_space(s[q]) {
            q += 1;
        }
        if !ts_like(s, q, le) {
            continue;
        }
        if rows >= a.maxrows {
            break;
        }
        let ts = q;
        while q < le && !is_space(s[q]) {
            q += 1;
        }
        let dst = std::slice::from_raw_parts_mut(a.vals.add(rows as usize * nbu), nbu);
        let mut cnt = 0usize;
        let mut ok = true;
        let mut refl = false;
        loop {
            while q < le && is_space(s[q]) {
                q += 1;
            }
            if q >= le {
                break;
            }
            if let Some((v, r)) = parse_number(s, q, le) {
                if r >= le || is_space(s[r]) {
                    if cnt < nbu {
                        dst[cnt] = v;
                    }
                    cnt += 1;
                    q = r;
                    continue;
                }
            }
            if (s[q] == b'R' || s[q] == b'r') && (q + 1 >= le || is_space(s[q + 1])) {
                let mut t = q + 1;
                while t < le && is_space(s[t]) {
                    t += 1;
                }
                if t >= le {
                    refl = true;
                    break;
                }
            }
            ok = false;
            break;
        }
        if !ok || cnt != nbu {
            rej += 1;
            continue;
        }
        *a.flags.add(rows as usize) = if refl { 1 } else { 0 };
        *a.offs.add(rows as usize) = ts as i64;
        rows += 1;
    }
    a.nrej = rej;
    a.nrows = rows;
    rows
}

#[no_mangle]
pub unsafe extern "C" fn ezr_runorder2d(a: *const OrderArgs) -> i64 {
    let a = &*a;
    let (w, n, k) = (a.w, a.n, a.k);
    if w < 1 || w % 2 == 0 || w > 255 || k < 0 || k >= w || n < w {
        return -1;
    }
    let (wu, nu, ku, h) = (w as usize, n as usize, k as usize, (w / 2) as usize);
    let mut s = [0f64; 256];
    for r in 0..a.rows as usize {
        let x = std::slice::from_raw_parts(a.input.add(r * nu), nu);
        let o = std::slice::from_raw_parts_mut(a.out.add(r * nu), nu);
        for j in 0..wu {
            let v = x[j];
            let mut i = j;
            while i > 0 && s[i - 1] > v {
                s[i] = s[i - 1];
                i -= 1;
            }
            s[i] = v;
        }
        o[h] = s[ku];
        for c in h + 1..nu - h {
            let (xo, yi) = (x[c - h - 1], x[c + h]);
            let mut i = 0;
            while i < wu && s[i] != xo {
                i += 1;
            }
            if i == wu {
                i = wu - 1;
            }
            while i + 1 < wu && s[i + 1] < yi {
                s[i] = s[i + 1];
                i += 1;
            }
            while i > 0 && s[i - 1] > yi {
                s[i] = s[i - 1];
                i -= 1;
            }
            s[i] = yi;
            o[c] = s[ku];
        }
    }
    a.rows
}

#[no_mangle]
pub unsafe extern "C" fn ezr_runmean2d(a: *const MeanArgs) -> i64 {
    let a = &*a;
    let (w, n) = (a.w, a.n);
    if w < 1 || w % 2 == 0 || n < w {
        return -1;
    }
    let (wu, nu, h) = (w as usize, n as usize, (w / 2) as usize);
    for r in 0..a.rows as usize {
        let x = std::slice::from_raw_parts(a.input.add(r * nu), nu);
        let o = std::slice::from_raw_parts_mut(a.out.add(r * nu), nu);
        for c in h..nu - h {
            let mut sum = 0.0f64;
            for v in &x[c - h..c - h + wu] {
                sum += *v;
            }
            o[c] = sum / w as f64;
        }
    }
    a.rows
}
