<?php
/*
 * 1420MHz Drift Scan Studio - feedback receiver (V1.1, 091226)            BETA - no warranty, use at your own risk.
 *
 * The program's "Send directly" button posts the feedback form here as JSON; this script checks it and emails it
 * on. Nothing secret is in the program: this script only accepts well-formed feedback, limits how many messages
 * each computer (IP address) and the whole site can send, and never lets the sender change the email headers.
 *
 * V1.1 (1420MHz Drift Scan Studio V7.1, audit finding A06):
 *   - it refuses to run (HTTP 503) until FEEDBACK_TO, FEEDBACK_FROM and DATA_DIR are filled in, and DATA_DIR must be
 *     OUTSIDE the web site's public folder (the .htaccess file of V1.0 is not a protection on every web server);
 *   - every field is checked strictly (type, length, the ratings 0-10 or empty, no unknown fields) BEFORE the
 *     message counts against the hourly limit;
 *   - a failure to write the rate file or the copy of a message is an error, not ignored;
 *   - no copy is kept unless KEEP_COPY is switched on; copies are kept one file per month and deleted after
 *     KEEP_DAYS days.
 *
 * Set up (for the web-server administrator) - see README_feedback_server.txt:
 *   1. Fill in FEEDBACK_TO, FEEDBACK_FROM and DATA_DIR below (DATA_DIR outside the public web folder).
 *   2. Upload this file over HTTPS, e.g. https://<your site>/feedback/feedback.php
 *   3. Test it:  curl -X POST -H "Content-Type: application/json" --data @test_feedback.json <address>
 *      and check that https://<your site>/<anything under DATA_DIR> cannot be opened in a browser.
 *   4. Only then give the address to the program.
 * Andrew Thornett - astronomy.me.uk
 */

const FEEDBACK_TO   = '';          // who receives the feedback, e.g. 'feedback@yourdomain'          <-- fill in
const FEEDBACK_FROM = '';          // sender, an address on this web site's own domain              <-- fill in
const DATA_DIR      = '';          // a folder the web server can write, OUTSIDE the public web folder,
                                   // e.g. '/home/<account>/feedback_data'                         <-- fill in
const FORM_ID       = '1420MHz-Drift-Scan-Studio-feedback-1';
const MAX_BYTES     = 200000;      // largest request accepted
const PER_IP_HOUR   = 5;           // messages per IP address per hour
const PER_DAY       = 200;         // messages per day for the whole site
const KEEP_COPY     = false;       // true: also keep a copy of every message in DATA_DIR (one file per month)
const KEEP_DAYS     = 90;          // copies older than this are deleted
const SCALE         = 10;          // the ratings run 0..SCALE

header('Content-Type: application/json; charset=utf-8');
header('X-Content-Type-Options: nosniff');
header('Cache-Control: no-store');

function answer($code, $ok, $msg = '', $extra = array()) {
    http_response_code($code);
    echo json_encode(array_merge(array('ok' => $ok, 'error' => $ok ? null : $msg), $extra));
    exit;
}

function one_line($s, $max) {          // for anything that goes into an email header: no line breaks, short
    $s = preg_replace('/[\x00-\x1F\x7F]+/u', ' ', (string)$s);
    return mb_substr(trim($s), 0, $max);
}

function clean_text($s, $max) {        // for the body: keep line breaks and tabs, drop other control characters
    $s = preg_replace('/[\x00-\x08\x0B\x0C\x0E-\x1F\x7F]/u', '', (string)$s);
    return mb_substr($s, 0, $max);
}

function bad($why) {
    answer(400, false, $why);
}

// ---- set up?  (A06: nothing is accepted until the script is filled in, with its data folder outside the web)
function inside($dir, $root) {
    $d = realpath($dir);
    $r = $root !== '' ? realpath($root) : false;
    if ($d === false || $r === false) {
        return false;
    }
    $d = rtrim(str_replace('\\', '/', $d), '/') . '/';
    $r = rtrim(str_replace('\\', '/', $r), '/') . '/';
    return strncasecmp($d, $r, strlen($r)) === 0;
}
if (FEEDBACK_TO === '' || FEEDBACK_FROM === '' || DATA_DIR === '' || strpos(FEEDBACK_TO, '@example.') !== false ||
        !filter_var(FEEDBACK_TO, FILTER_VALIDATE_EMAIL) || !filter_var(FEEDBACK_FROM, FILTER_VALIDATE_EMAIL)) {
    answer(503, false, 'the feedback script is not set up yet');
}
if (!is_dir(DATA_DIR) && !@mkdir(DATA_DIR, 0750, true)) {
    answer(503, false, 'the feedback script is not set up yet (data folder)');
}
$docroot = $_SERVER['DOCUMENT_ROOT'] ?? '';
if (inside(DATA_DIR, $docroot) || inside(DATA_DIR, __DIR__)) {
    answer(503, false, 'the feedback script is not set up yet (its data folder must be outside the public web folder)');
}

// ---- the request
if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {
    header('Allow: POST');
    answer(405, false, 'POST only');
}
if (stripos($_SERVER['CONTENT_TYPE'] ?? '', 'application/json') !== 0) {
    answer(415, false, 'JSON only');
}
$len = (int)($_SERVER['CONTENT_LENGTH'] ?? 0);
if ($len <= 0 || $len > MAX_BYTES) {
    answer(413, false, 'empty or too large');
}
$raw = file_get_contents('php://input', false, null, 0, MAX_BYTES + 1);
if ($raw === false || strlen($raw) > MAX_BYTES) {
    answer(413, false, 'too large');
}
$d = json_decode($raw, true, 6);
if (!is_array($d) || ($d && array_keys($d) === range(0, count($d) - 1)) || ($d['form'] ?? '') !== FORM_ID) {
    bad('not a feedback form');
}

// ---- every field checked BEFORE the message counts against the limits (A06)
$fields = array('form' => 'string', 'program' => 'string', 'version' => 'string', 'type' => 'string',
                'ratings' => 'array', 'text' => 'string', 'name' => 'string', 'email' => 'string',
                'details' => 'array', 'log' => 'string', 'report' => 'string');
$limits = array('program' => 80, 'version' => 40, 'type' => 20, 'text' => 40000, 'name' => 100, 'email' => 200,
                'log' => 60000, 'report' => 100000);
foreach ($d as $k => $v) {
    if (!isset($fields[$k])) {
        bad("unknown field $k");
    }
    $want = $fields[$k];
    if (($want === 'string' && !is_string($v)) || ($want === 'array' && !is_array($v))) {
        bad("field $k must be a " . ($want === 'array' ? 'list of values' : 'text'));
    }
    if ($want === 'string' && isset($limits[$k]) && mb_strlen($v) > $limits[$k]) {
        bad("field $k is too long");
    }
}
$types = array('problem' => 'Problem', 'suggestion' => 'Suggestion', 'question' => 'Question', 'praise' => 'Praise');
if (!isset($types[$d['type'] ?? ''])) {
    bad('unknown type of feedback');
}
$type = $types[$d['type']];
$rated = 0;
foreach (($d['ratings'] ?? array()) as $k => $v) {
    if (!in_array($k, array('overall', 'ease', 'reliability'), true)) {
        bad("unknown rating $k");
    }
    if ($v !== null && (!is_int($v) || $v < 0 || $v > SCALE)) {
        bad("rating $k must be a whole number from 0 to " . SCALE . ', or empty');
    }
    $rated += $v !== null;
}
if (count($d['details'] ?? array()) > 60) {
    bad('too many details');
}
foreach (($d['details'] ?? array()) as $k => $v) {
    if (!is_string($k) || !(is_string($v) || is_int($v) || is_float($v) || is_bool($v) || $v === null)
            || mb_strlen((string)$k) > 100 || mb_strlen((string)$v) > 2000) {
        bad('details must be short name = value pairs');
    }
}
$email = one_line($d['email'] ?? '', 200);
if ($email !== '' && !filter_var($email, FILTER_VALIDATE_EMAIL)) {
    bad('the email address is not valid - leave it empty or correct it');
}
if (trim($d['text'] ?? '') === '' && !$rated) {
    bad('empty feedback');
}

// ---- rate limits (a small JSON file with recent times per IP address, kept for one day; addresses hashed)
$ip = $_SERVER['REMOTE_ADDR'] ?? 'unknown';
$key = hash('sha256', $ip);
$now = time();
$fh = @fopen(DATA_DIR . '/rate.json', 'c+');
if (!$fh || !flock($fh, LOCK_EX)) {
    answer(500, false, 'server busy or not writable');
}
$rate = json_decode(stream_get_contents($fh) ?: '{}', true) ?: array();
$all = 0;
foreach ($rate as $k => $times) {
    $rate[$k] = array_values(array_filter((array)$times, function ($t) use ($now) { return $t > $now - 86400; }));
    if (!$rate[$k]) { unset($rate[$k]); continue; }
    $all += count($rate[$k]);
}
$mine = array_filter($rate[$key] ?? array(), function ($t) use ($now) { return $t > $now - 3600; });
if (count($mine) >= PER_IP_HOUR || $all >= PER_DAY) {
    flock($fh, LOCK_UN);
    fclose($fh);
    answer(429, false, 'too many messages - please try again later, or send it by email');
}
$rate[$key][] = $now;
$js = json_encode($rate);
$okw = ftruncate($fh, 0) && rewind($fh) && fwrite($fh, $js) === strlen($js) && fflush($fh);
flock($fh, LOCK_UN);
fclose($fh);
if (!$okw) {
    answer(500, false, 'the server could not record the message (disk full?)');
}

// ---- the message
$version = one_line($d['version'] ?? '', 40);
$name = one_line($d['name'] ?? '', 100);
$report = clean_text($d['report'] ?? '', 100000);
if (trim($report) === '') {                          // build it if the program did not send one
    $report = "Type: $type\n\n" . clean_text($d['text'] ?? '', 40000);
}
$id = gmdate('Ymd-His') . '-' . substr(bin2hex(random_bytes(4)), 0, 6);
$subject = one_line("1420MHz Drift Scan Studio $version feedback - $type" . ($name !== '' ? " from $name" : ''), 150);
$body = $report . "\n--\nFeedback number $id, received " . gmdate('Y-m-d H:i:s') . " UTC by the feedback script.\n";
$headers = array('From' => FEEDBACK_FROM, 'Content-Type' => 'text/plain; charset=utf-8',
                 'X-Mailer' => '1420MHz-Drift-Scan-Studio-feedback');
if ($email !== '') {
    $headers['Reply-To'] = $name !== '' ? '"' . str_replace(array('"', '\\'), '', $name) . '" <' . $email . '>' : $email;
}
if (KEEP_COPY) {                                       // one file per month; old ones deleted
    foreach (glob(DATA_DIR . '/feedback_*.txt') ?: array() as $old) {
        if (filemtime($old) < $now - KEEP_DAYS * 86400) {
            @unlink($old);
        }
    }
    $copy = DATA_DIR . '/feedback_' . gmdate('Y-m') . '.txt';
    if (file_put_contents($copy, "===== $id\nSubject: $subject\n\n$body\n", FILE_APPEND | LOCK_EX) === false) {
        answer(500, false, 'the server could not keep a copy of the message - nothing was sent');
    }
    @chmod($copy, 0640);
}
$sent = mail(FEEDBACK_TO, '=?UTF-8?B?' . base64_encode($subject) . '?=', $body, $headers);
if (!$sent) {
    answer(500, false, 'the server could not send the email' . (KEEP_COPY ? ' (a copy was kept)' : ''), array('id' => $id));
}
answer(200, true, '', array('id' => $id));
