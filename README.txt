LAST CALL 1.2b FOR SPITFIRE-X BBS
Windows x86, Linux x86-64 and FreeBSD amd64

Last Call reads completed sessions from SFX's caller log and builds one
static ANSI file. It runs after the call. No caller interaction, drop file,
database access, background service or changes to SFXConfig are required
to generate the file.

UPDATING FROM 1.0b OR 1.1b
--------------------------
Replace only the executable. Keep your lastcall.cfg and lastcall-x.ans.
Run Last Call once to refresh your bulletin or wait for the next logoff.

Starting in 1.2b, Last Call compares the generated ANSI with the current
bulletin. If they match, it reports "unchanged" and exits successfully.
The file keeps its timestamp, so an excluded caller logging off will not
trigger another new bulletin notice. Changes to visible calls, colors or
artwork still refresh the bulletin. Missing output is created as usual.
No configuration or logoff script changes are needed.

MarkNewCallers=Yes under [Callers] puts an asterisk and a space before
the name on the call when SFX recorded a completed registration. A later
visit has no marker. With UniqueCallers=Yes, a return visit replaces the
registration row. Use MarkNewCallers=No to turn off the marker.

The default layout puts * in column 2, a space in column 3, the alias in
columns 4 through 20, a space in column 21 and the date in column 22.
For custom layouts, the asterisk is two columns before AliasColumn.
Older settings without MarkNewCallers enable it if AliasColumn is 3 or
higher. If you turn it on explicitly, reserve those two columns.
DateColumn must be at least AliasColumn + AliasWidth + 1.

QUICK START
-----------
Use SFX b31 or newer for the current caller log format. For automatic
updates use SFX b32 or later with its logoff script. With b31 run the
command manually or schedule it to refresh the display periodically.

Package 1.2b-r1 has the same program as 1.2b. No reinstall is needed.
The archive has FILE_ID.DIZ at the root and no enclosing folder.

1. Create Doors\LastCall on Windows or doors/lastcall on Linux or FreeBSD.
   Extract the matching platform archive directly into that folder.
   Keep the program, lastcall.cfg and lastcall-x.ans together.

2. Edit lastcall.cfg. The commented SFXPath and Output examples are optional.
   If Last Call is under Doors/LastCall, it looks two directories up for
   the board. Otherwise it tries the current working directory, which is
   the board root when SFX starts the hook. Set SFXPath explicitly if you
   run multiple boards or install elsewhere. Use your platform's paths.
   Relative paths are resolved beside the executable.

   With no Output setting, the result is lastcall.ans beside the program.
   To publish directly to your SFX display folder, remove the semicolon
   from one Output example and edit the path. Use a separate .ans file
   in an existing writable directory. Do not point it at existing artwork
   you want to keep. Last Call replaces the file only when it changes.

3. Run it once from the SFX root after at least one completed call.

   Windows x86
       Doors\LastCall\LastCall.exe

   Linux x86-64 or FreeBSD amd64
       ./doors/lastcall/lastcall

   Review lastcall.ans in an 80-column CP437 ANSI viewer. Choose the
   generated file wherever you want SFX to show the display. Creating a
   file does not add a menu entry or a login screen by itself.

4. For automatic updates append the same command to the appropriate
   existing logoff script. Leave other commands in place.

   Windows, Config\SFLOGOFF.BAT
       @Doors\LastCall\LastCall.exe

   Linux or FreeBSD, config/sflogoff.sh
       ./doors/lastcall/lastcall

   Keep shell scripts in Unix LF format and owned by the board user.
   Use mode 600 for sflogoff.sh and 755 for the lastcall executable.
   Run the command in the foreground. SFX queues the hook after the log
   entry is complete on any node, including Quick Logoff and network
   disconnects. The shared hook has a 60-second timeout. No restart needed.

HOW IT WORKS
------------
The active log is Logs\CALLERS.LOG on Windows or logs/callers.log on Unix.
Last Call reads newest completed entries first and follows SFX's timestamped
caller log archives when needed. A call spanning midnight uses the logon
date. Times use the BBS timestamps already recorded in the log. Midnight
is 12:00am and noon is 12:00pm. Dur is elapsed whole minutes from the
recorded Duration. Less than one minute shows as <1. Very large values
that cannot fit are shown with a trailing +.

UniqueCallers=Yes keeps the latest qualifying call per alias. Use No to
see every call. ExcludeCallers accepts comma-separated aliases with
case-insensitive ASCII matching. MinimumDuration is measured in seconds.
IncludeDisconnects=No hides network drops, timeouts and other sessions
reported as disconnected. GraphicsMode=Login uses the original selection.
Final follows subsequent graphics changes. Missing graphics or connection
data shows as ?. TEL means Telnet. Node is the SFX node number.

The generated table has no totals, IP addresses, hostnames, session IDs or
private messages. Anyone who sees it can read the displayed aliases and
call times. Review exclusions before making it public. A successful run
with all callers filtered out clears the rows.

ARTWORK
-------
The supplied lastcall-x.ans preserves the original LAST CALL header and
dividers. Use line-based ANSI with DOS colors and CP437 artwork. Reserve
blank lines 12 through 21 for the ten rows. The stock headings begin at
columns 4, 22, 32, 41, 51, 57, 65 and 73. The first AliasColors value
applies to the top visible caller. Colors advance in order and repeat.
Long aliases are clipped to AliasWidth. Use ASCII aliases for best results.

To use your own template, keep the rows blank, change Template and the
one-based Layout coordinates together, and leave a space between columns.
Use CRLF or LF line endings, no cursor positioning, no wrapping at column
80 and no more than 24 rows. Keep MaxCallers at 10 for the stock design.
For a taller table move the bottom divider and leave matching blank lines.
The program never edits the selected template.

TROUBLESHOOTING
---------------
Run the command manually as the same user who runs the board. Exit zero
means the output was published. A missing log, no complete records, a bad
setting, or a write error returns a nonzero exit code. Last Call writes
to a temporary file before replacing the display. If generation fails,
the previous display stays in place. Check paths and permissions first.
If the file changes but callers see the old screen, check which display
file SFX is showing.

When updating Last Call, keep your edited configuration and artwork.
Back them up before unpacking a newer build.

ACKNOWLEDGMENTS
---------------
David Pierron's SFLO (1992-1994) for the original Spitfire BBS inspired
Last Call's logoff bulletin and the asterisk for new callers.
