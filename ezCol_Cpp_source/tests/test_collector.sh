#!/bin/bash
# Test of the C++ ezCol collector V1-1 (audit A05, A12, A13). Usage: test_collector.sh <program> [old program]
P=$(readlink -f "$1"); OLD=${2:+$(readlink -f "$2")}; MOCK=${MOCK:-$(dirname "$(readlink -f "$0")")}
T=$(mktemp -d); cd "$T"; PASS=0; FAIL=0
ok() { if [ "$1" = 0 ]; then echo "PASS  $2"; PASS=$((PASS+1)); else echo "FAIL  $2"; FAIL=$((FAIL+1)); fi; }
# A05: standard input left open (a pipe nobody closes): must end within 3 s of @DONE
mkdir a && cd a
( sleep 30 | "$P" -ezColDriver test -ezColIntegQty 2000 -ezColSampleMax 3 > out.txt 2>&1 ) & BG=$!
for i in $(seq 1 100); do grep -q "@DONE" out.txt 2>/dev/null && break; sleep 0.1; done
t0=$(date +%s.%N); while kill -0 $(pgrep -f "^$P" | head -1) 2>/dev/null; do sleep 0.1; e=$(echo "$(date +%s.%N) - $t0" | bc); [ $(echo "$e > 5" | bc) = 1 ] && break; done
pgrep -f "^$P" >/dev/null; still=$?; e=$(echo "$(date +%s.%N) - $t0" | bc)
ok $([ $still = 1 ] && [ $(echo "$e < 3" | bc) = 1 ] && echo 0 || echo 1) "A05 input left open: ends $(printf %.2f $e) s after @DONE"
pkill -f "^$P" 2>/dev/null; kill $BG 2>/dev/null; cd ..
if [ -n "$OLD" ]; then
  mkdir old && cd old
  ( sleep 8 | "$OLD" -ezColDriver test -ezColIntegQty 2000 -ezColSampleMax 3 > out.txt 2>&1 ) &
  for i in $(seq 1 100); do grep -q "@DONE" out.txt 2>/dev/null && break; sleep 0.1; done; sleep 4
  pgrep -f "^$OLD" >/dev/null && echo "      (control: V1-0 still running 4 s after @DONE, as the audit found)" || echo "      (control: V1-0 ended)"
  pkill -f "^$OLD" 2>/dev/null; cd ..
fi
# A12: stop in the middle of a long spectrum - acknowledged, bias tee off, quick exit
mkdir b && cd b
( (sleep 1.5; echo stop; sleep 30) | "$P" -ezColDriver test -ezColIntegQty 100000000 -ezColBiasTeeOn 1 > out.txt 2>&1 ) &
for i in $(seq 1 60); do grep -q "@DONE" out.txt 2>/dev/null && break; sleep 0.1; done; sleep 0.5
grep -q "@STOPPING" out.txt && grep -q "bias tee OFF" out.txt && ! pgrep -f "^$P" >/dev/null; ok $? "A12 stop in the middle of a spectrum: @STOPPING, bias tee off, ended"
pkill -f "^$P" 2>/dev/null; cd ..
# Ctrl+C (SIGINT): same clean-up
mkdir c && cd c
"$P" -ezColDriver test -ezColIntegQty 100000000 -ezColBiasTeeOn 1 < /dev/null > out.txt 2>&1 & PID=$!
sleep 1.5; kill -INT $PID; for i in $(seq 1 50); do kill -0 $PID 2>/dev/null || break; sleep 0.1; done
grep -q "bias tee OFF" out.txt && grep -q "@DONE" out.txt && ! kill -0 $PID 2>/dev/null; ok $? "A12 Ctrl+C: bias tee off, @DONE, ended"
cd ..
# disk full (file size limit): stops with a message, bias tee off, exit code 1
mkdir d && cd d
bash -c "trap '' XFSZ; ulimit -f 4; exec \"$P\" -ezColDriver test -ezColIntegQty 300 -ezColSampleMax 200 -ezColBiasTeeOn 1 -ezColFreqBinQtyBits 10" < /dev/null > out.txt 2>&1; rc=$?
grep -q "disk full" out.txt && grep -q "bias tee OFF" out.txt && [ $rc = 1 ]; ok $? "A12 disk full: stops with a message (exit $rc), bias tee off"
cd ..
# relay command fails: stops (antenna / reference labels could be wrong)
mkdir e && cd e
"$P" -ezColDriver test -ezColIntegQty 300 -ezColSampleMax 5 -ezColUsbRelay 11 -ezColCenterFreqRef 1423 -ezColBiasTeeOn 1 < /dev/null > out.txt 2>&1; rc=$?
grep -q "relay command failed" out.txt && grep -q "bias tee OFF" out.txt && [ $rc = 1 ]; ok $? "A12 failed relay command: stops (exit $rc), bias tee off"
cd ..
# RTL-SDR settings refused / rate read back different (test-only stand-in library)
for case in rate freq gainmode gainset; do
  mkdir -p r_$case && cd r_$case
  MOCK_RTL_FAIL=$case LD_LIBRARY_PATH=$MOCK "$P" -ezColIntegQty 300 -ezColSampleMax 2 < /dev/null > out.txt 2>&1; rc=$?
  grep -q "FATAL ERROR: the RTL-SDR refused" out.txt && [ $rc = 1 ]; ok $? "A12 RTL-SDR refuses the $case setting: stops with a message"
  cd ..
done
mkdir -p r_back && cd r_back
MOCK_RTL_RATE=2048000 LD_LIBRARY_PATH=$MOCK "$P" -ezColIntegQty 300 -ezColSampleMax 2 -ezColBiasTeeOn 1 < /dev/null > out.txt 2>&1; rc=$?
grep -q "runs at 2.048e+06 samples/s" out.txt && grep -q "MOCK close" out.txt && ! grep -q "MOCK bias tee" out.txt && [ $rc = 1 ]; ok $? "A12 RTL-SDR runs at another rate than asked: stops, receiver closed (bias tee never on)"
cd ..
mkdir -p r_read && cd r_read
MOCK_RTL_FAIL=read LD_LIBRARY_PATH=$MOCK "$P" -ezColIntegQty 300 -ezColSampleMax 50 -ezColBiasTeeOn 1 < /dev/null > out.txt 2>&1; rc=$?
grep -q "read failed (unplugged" out.txt && grep -q "MOCK bias tee off" out.txt && grep -q "MOCK close" out.txt && [ $rc = 1 ]; ok $? "A12 receiver unplugged while reading: bias tee off, receiver closed"
cd ..
mkdir -p r_ok && cd r_ok
LD_LIBRARY_PATH=$MOCK "$P" -ezColIntegQty 300 -ezColSampleMax 2 < /dev/null > out.txt 2>&1; rc=$?
grep -q "@DONE samples=2" out.txt && [ $rc = 0 ]; ok $? "RTL-SDR (stand-in) normal run: 2 spectra, exit 0"
cd ..
# A13: a steady test tone 0.3 MHz above the centre - where it lands on the file's frequency axis
cat > tone.py <<'PY'
import sys, numpy as np, re
lines = open(sys.argv[1]).read().splitlines()
fmin = fmax = nb = c0 = c1 = None
rows = []
for l in lines:
    t = l.split()
    if t and t[0] == 'freqMin': fmin, fmax, nb = float(t[1]), float(t[3]), int(t[5])
    m = re.match(r'#\s*freqBinCentres\s+(\S+)\s+(\S+)', l)
    if m: c0, c1 = float(m.group(1)), float(m.group(2))
    if re.match(r'^\d{4}-', l): rows.append([float(x) for x in t[1:]])
y = np.mean(rows, axis=0); k = int(np.argmax(y))
true = 1420.405 + 0.3
hdr = np.linspace(fmin, fmax, nb)[k]; cen = np.linspace(c0, c1, nb)[k]
print('%.6f %.3f %.3f' % (hdr, (hdr - true) * 1e3, (cen - true) * 1e3))
PY
for mode in 0 1; do
  mkdir f$mode && cd f$mode
  "$P" -ezColDriver test -ezColIntegQty 400 -ezColSampleMax 2 -ezColTestTone 0.3 -ezColLegacyFreqMax $mode < /dev/null > out.txt 2>&1
  read hdr dh dc < <(python3 ../tone.py data/*.txt)
  if [ $mode = 0 ]; then
    ok $([ $(echo "${dh#-} < 0.1" | bc) = 1 ] && [ $(echo "${dc#-} < 0.1" | bc) = 1 ] && echo 0 || echo 1) "A13 test tone at 1420.705 MHz: freqMin/freqMax (channel centres) put it at $hdr MHz (${dh} kHz)"
  else
    ok $([ $(echo "${dh#-} > 3" | bc) = 1 ] && [ $(echo "${dc#-} < 0.1" | bc) = 1 ] && echo 0 || echo 1) "A13 -ezColLegacyFreqMax 1: the old header puts it ${dh} kHz out; freqBinCentres ${dc} kHz"
  fi
  cd ..
done
# A13: time stamps at the middle of the integration
mkdir g && cd g
"$P" -ezColDriver test -ezColIntegSec 2 -ezColSampleMax 1 -ezColTimeStampMid 1 < /dev/null > out.txt 2>&1
grep -q "time stamps mark the MIDDLE" data/*.txt; ok $? "A13 -ezColTimeStampMid 1: the file says time stamps mark the middle"
cd ..
echo "RESULT: $PASS passed, $FAIL failed"; rm -rf "$T"; [ $FAIL = 0 ]
