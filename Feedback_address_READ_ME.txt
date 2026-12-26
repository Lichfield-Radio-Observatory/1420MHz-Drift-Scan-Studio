1420MHz Drift Scan Studio V8.6 BETA (261226) - where the feedback goes
======================================================================

The feedback form (Feedback... at the top of the window, Send feedback... on the About tab) sends feedback to

    contact@astronomy.me.uk

That address is built into the program since V7.3 and is also in the file feedback_address.txt in this folder
(the top folder of the download, next to README.txt), which works for all three editions - GNU Radio, small
blocks and Standalone. The form shows the address it will use at the top.

To send feedback somewhere else, change the one line of feedback_address.txt (lines starting with # are
ignored), or, on one computer only:
  * "to" in the file .1420MHz_Drift_Scan_Studio_feedback.json in the user's home folder,
    e.g. {"to": "someone@example.org"}
  * the environment variable EZG_FEEDBACK_TO
The program uses the first of these it finds: the .json file, the environment variable, feedback_address.txt,
then the built-in address.

Send by email opens the user's own email program with everything filled in (and copies the text to the
clipboard, for webmail); Copy to clipboard and Save as file... are there too. Sending directly over the
internet (without an email program) needs a small script on a web server - see the folder
Feedback_server_script.

BETA software - provided free, with no warranty and no liability; use it at your own risk.
Andrew Thornett - astronomy.me.uk - feedback: contact@astronomy.me.uk
