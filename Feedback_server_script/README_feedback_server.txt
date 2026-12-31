1420MHz Drift Scan Studio - feedback receiver for a web server (V1.1, 091226)
==============================================================================
BETA software, provided free, with no warranty and no liability - use it at your own risk.
Andrew Thornett - astronomy.me.uk

What it is for
--------------
The program's feedback form (Feedback... at the top of the window, or Send feedback... on the About tab) can send
feedback in three ways:
  * Send by email   - opens the user's own email program (works without this script);
  * Copy to clipboard / Save as file... - for pasting or attaching by hand;
  * Send directly   - posts the feedback over the internet to feedback.php in this folder, which emails it on.
The Send directly button only appears once the address of this script has been given to the program. No password or
other secret is needed in the program: the script itself decides what it accepts.

What feedback.php does
----------------------
  * refuses everything (HTTP 503 "not set up yet") until FEEDBACK_TO, FEEDBACK_FROM and DATA_DIR are filled in -
    and DATA_DIR must be OUTSIDE the web site's public folder (V1.1);
  * accepts only POST requests of the program's feedback form, sent as JSON, at most 200 kB;
  * checks every field strictly BEFORE the message counts against the limits (V1.1): only the known fields, each of
    the right kind and length; the type one of problem / suggestion / question / praise; ratings 0 to 10 or empty;
    a valid email address or none; some text or at least one rating. Anything else gets HTTP 400 and does not use
    up anybody's allowance;
  * limits each computer (IP address) to 5 messages an hour and the whole site to 200 a day (IP addresses are only
    kept as a one-way hash, for one day, in DATA_DIR/rate.json);
  * removes line breaks from anything that goes into an email header, and only uses the sender's email address as
    Reply-To if it is a valid address - so the sender cannot add recipients;
  * emails the feedback with PHP's mail(); keeps NO copy unless KEEP_COPY is switched on (V1.1). With KEEP_COPY,
    the copies go into DATA_DIR, one file per month (feedback_YYYY-MM.txt), and files older than KEEP_DAYS (90)
    days are deleted;
  * a failure to write the rate file or the copy is an error (HTTP 500) and nothing is sent (V1.1);
  * answers {"ok":true,"id":...} or {"ok":false,"error":...} with HTTP 200, 400, 405, 413, 415, 429, 500 or 503.
Tested with PHP 8.3 and PHP's own web server (21 checks: tests/test_feedback_server.sh); PHP 7.2 or later needed.

Privacy
-------
Feedback can hold a name, an email address and, if the user ticks it, the end of the program's start-up log (which
can show folder names). The form's Preview shows the user exactly what is sent. Keep KEEP_COPY off unless you need
copies; if you switch it on, the copies are personal data: keep DATA_DIR private, delete what you no longer need,
and tell users (for example on the web page that mentions the feedback form) what is kept and for how long.

Setting it up (for the web-server administrator)
------------------------------------------------
1. Open feedback.php in a text editor and fill in:
     FEEDBACK_TO    who receives the feedback;
     FEEDBACK_FROM  an address on the web site's own domain (mail "from" other domains is often treated as spam);
     DATA_DIR       a folder the web server can write, OUTSIDE the public web folder, for example
                    /home/<account>/feedback_data (the script refuses a folder inside the web folder or beside
                    itself). It holds rate.json and, with KEEP_COPY, the copies.
   Optionally KEEP_COPY = true (and KEEP_DAYS).
2. Upload feedback.php over HTTPS, for example to  https://<your site>/feedback/feedback.php
3. Test it from any computer:
     curl -X POST -H "Content-Type: application/json" --data @test_feedback.json https://<your site>/feedback/feedback.php
   The answer should be {"ok":true,...} and the email should arrive. A sixth test within an hour is refused with
   HTTP 429 - that is the rate limit working. Before step 1 is done the answer is 503 "not set up yet".
   Also check that nothing in DATA_DIR can be opened in a web browser.
4. Only then give the address to the program:
     - to try it on one computer: add  "send_url": "https://<your site>/feedback/feedback.php"  to the file
       .1420MHz_Drift_Scan_Studio_feedback.json in the user's home folder (create it if needed: {"send_url": "..."}),
       or set the environment variable EZG_FEEDBACK_URL;
     - for everybody: send the address to Andrew, and the next version will have it built in (FEEDBACK_URL in the
       feedback block, ezg_feedback / ezgui_feedback).
   Only https:// addresses are used (http:// only to the same computer, for testing).

Version history
---------------
  V1.1  09 Dec 2026  After an independent software audit (finding A06): refuses to run until set up, with its data
                     folder outside the web folder; strict checks of every field before the rate limit; write
                     failures are errors; no copy kept unless KEEP_COPY; copies one file per month, deleted after
                     KEEP_DAYS; JSON only (415 otherwise).
  V1.0  08 Dec 2026  First version (1420MHz Drift Scan Studio V6.2).
