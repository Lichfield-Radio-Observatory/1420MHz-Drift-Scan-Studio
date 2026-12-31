#!/bin/bash
# Test of feedback.php V1.1 (audit A06) with PHP's own web server. Usage: test_feedback_server.sh feedback.php test_feedback.json
SRC=$(readlink -f "$1"); GOOD=$(readlink -f "$2")
T=$(mktemp -d); WEB=$T/web; DATA=$T/private_data; mkdir -p $WEB/feedback $DATA; PASS=0; FAIL=0
ok() { if [ "$1" = 0 ]; then echo "PASS  $2"; PASS=$((PASS+1)); else echo "FAIL  $2"; FAIL=$((FAIL+1)); fi; }
cat > $T/fake_sendmail.sh <<SH
#!/bin/bash
cat >> $T/mail_out.txt; echo "=====END" >> $T/mail_out.txt
SH
chmod +x $T/fake_sendmail.sh
setup() {   # $1 = data dir, $2 = keep copy
  sed -e "s|const FEEDBACK_TO   = '';|const FEEDBACK_TO   = 'andrew@feedback-test.net';|" \
      -e "s|const FEEDBACK_FROM = '';|const FEEDBACK_FROM = 'no-reply@feedback-test.net';|" \
      -e "s|const DATA_DIR      = '';|const DATA_DIR      = '$1';|" \
      -e "s|const KEEP_COPY     = false;|const KEEP_COPY     = $2;|" "$SRC" > $WEB/feedback/feedback.php
}
start() { php -d sendmail_path="$T/fake_sendmail.sh" -S 127.0.0.1:8097 -t $WEB > $T/server.log 2>&1 & SV=$!; sleep 0.7; }
stopsv() { kill $SV 2>/dev/null; wait $SV 2>/dev/null; }
post() { curl -s -o $T/resp.json -w "%{http_code}" -X POST -H "Content-Type: application/json" --data "$1" http://127.0.0.1:8097/feedback/feedback.php; }
J=$(cat "$GOOD")
mod() { python3 -c "import json,sys; d=json.loads(sys.argv[1]); exec(sys.argv[2]); print(json.dumps(d))" "$J" "$1"; }
# not set up: refuses everything
cp "$SRC" $WEB/feedback/feedback.php; start
c=$(post "$J"); ok $([ "$c" = 503 ] && echo 0 || echo 1) "not filled in: refused with 503 ($c)"; stopsv
# data folder inside the public web folder: refused
setup "$WEB/feedback/data" false; start
c=$(post "$J"); ok $([ "$c" = 503 ] && grep -q "outside the public web folder" $T/resp.json && echo 0 || echo 1) "data folder inside the web folder: refused (503)"; stopsv
setup "$DATA" false; start
c=$(curl -s -o /dev/null -w "%{http_code}" http://127.0.0.1:8097/feedback/feedback.php); ok $([ "$c" = 405 ] && echo 0 || echo 1) "GET refused (405)"
c=$(curl -s -o $T/resp.json -w "%{http_code}" -X POST -H "Content-Type: text/plain" --data "$J" http://127.0.0.1:8097/feedback/feedback.php); ok $([ "$c" = 415 ] && echo 0 || echo 1) "not JSON: refused (415)"
for case in "d['type']=['problem']" "d['ratings']['overall']=11" "d['ratings']['overall']='7'" "d['ratings']['speed']=3" "d['extra']='x'" "d['email']='not an address'" "d['text']=''; d['ratings']={'overall': None}" "d['name']={'a':1}" "d=[1,2]"; do
  c=$(post "$(mod "$case")"); ok $([ "$c" = 400 ] && ! grep -q "Fatal\|Warning" $T/server.log && echo 0 || echo 1) "invalid ($case): 400, no PHP error"
done
c=$(post '{"form": "1420MHz-Drift-Scan-Studio-feedback-1", "type": '); ok $([ "$c" = 400 ] && echo 0 || echo 1) "broken JSON: 400"
codes=""; for i in 1 2 3 4 5 6; do codes="$codes $(post "$J")"; done
ok $([ "$codes" = " 200 200 200 200 200 429" ] && echo 0 || echo 1) "invalid requests did not use up the limit: 5 accepted, the 6th refused ($codes)"
n=$(grep -c "=====END" $T/mail_out.txt); ok $([ "$n" = 5 ] && grep -q "Reply-To: \"Test User\" <tester@example.com>" $T/mail_out.txt && echo 0 || echo 1) "5 emails sent, Reply-To from the form ($n)"
ls $DATA | grep -q feedback_ ; ok $([ $? = 1 ] && echo 0 || echo 1) "no copy kept unless KEEP_COPY is on"
stopsv
rm -f $DATA/rate.json; setup "$DATA" true; start
c=$(post "$J"); ok $([ "$c" = 200 ] && ls $DATA | grep -q "feedback_$(date -u +%Y-%m).txt" && echo 0 || echo 1) "KEEP_COPY on: a copy in the private data folder"
c=$(curl -s -o /dev/null -w "%{http_code}" "http://127.0.0.1:8097/private_data/feedback_$(date -u +%Y-%m).txt"); ok $([ "$c" = 404 ] && echo 0 || echo 1) "the copy cannot be fetched from the web ($c)"
stopsv
rm -f $DATA/rate.json; mkdir $DATA/rate.json; setup "$DATA" true; start; m0=$(grep -c "=====END" $T/mail_out.txt)
c=$(post "$J"); ok $([ "$c" = 500 ] && [ $(grep -c "=====END" $T/mail_out.txt) = $m0 ] && echo 0 || echo 1) "rate file cannot be written: 500, nothing sent ($c)"
rmdir $DATA/rate.json; rm -f $DATA/feedback_*.txt; mkdir $DATA/feedback_$(date -u +%Y-%m).txt
c=$(post "$J"); ok $([ "$c" = 500 ] && [ $(grep -c "=====END" $T/mail_out.txt) = $m0 ] && echo 0 || echo 1) "copy cannot be written: 500, nothing sent ($c)"
stopsv
echo "RESULT: $PASS passed, $FAIL failed"; rm -rf $T; [ $FAIL = 0 ]
