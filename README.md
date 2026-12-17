# SFX Last Call

Turn the last ten completed calls on your [Spitfire-X BBS](https://github.com/xbit44/spitfire-x-bbs) into an 80-column ANSI bulletin. Last Call reads the caller log and writes a static display file. Run it after logoff and the next caller can see the updated list.

[Download Last Call](https://github.com/xbit44/sfx-lastcall/releases/latest) · [Sysop guide](README.txt) · [Configuration](lastcall.cfg)

![Last Call in SyncTERM showing ten sample calls, with asterisks beside two new callers](screens/lastcall.png)

*SyncTERM with fictional callers. An asterisk marks the call when the user registered. Dur shows whole minutes, with `<1` for a call under a minute.*

## When the bulletin updates

Last Call 1.2b leaves the file and its timestamp alone when the generated ANSI is identical. An excluded Sysop can log off repeatedly without triggering a new bulletin notice. If a visible call, a setting or an artwork edit changes the display, Last Call replaces the file on the next run. Missing output is created automatically.

## Get started

Use SFX b31 or newer. **On b31, run Last Call manually or on a schedule.** Automatic updates after each call require the logoff hook in SFX b32 or later.

Package revision **1.2b-r1** contains the same executable as 1.2b. Existing 1.2b installations need no update. For BBS file lists, use the attached platform archive or the flat `LastCall-1.2b-r1-Source.zip`. Each includes `FILE_ID.DIZ` at the root.

1. Create `Doors\LastCall` on Windows or `doors/lastcall` on Linux and FreeBSD. Extract the platform archive directly inside that folder. Keep the program, `lastcall.cfg` and `lastcall-x.ans` together.
2. After at least one completed call, run the command below from your BBS root. Check the generated `lastcall.ans` beside the executable.
3. Set `Output` in `lastcall.cfg` to the ANSI bulletin file you want to refresh. Use a separate filename and an existing directory. Keep your template as `lastcall-x.ans`.
4. On boards with the logoff hook, append the command to the indicated script. Keep any existing commands. A logon script is unnecessary.

| System | Command from the BBS root | Logoff script |
| --- | --- | --- |
| Windows x86 | `Doors\LastCall\LastCall.exe` | `Config\SFLOGOFF.BAT` |
| Linux x86-64 and FreeBSD amd64 | `./doors/lastcall/lastcall` | `config/sflogoff.sh` |

**Upgrading from 1.0b or 1.1b?** Replace only the executable. Keep your artwork and settings. The new caller marker turns on automatically when the alias has room for it.

## Choose what callers see

- The default shows the latest call per alias. Set `UniqueCallers=No` to show repeat visits.
- Set `ExcludeCallers=Sysop,Guest` to hide specific aliases. Review the bulletin before making it public.
- Choose the graphics mode at logon or at the end of the session, filter short calls or disconnects, and select 12-hour or 24-hour time.
- Change the alias colors or supply your own CP437 ANSI template. Long names are clipped so the date stays in its column.

Last Call reads the active caller log and rotated logs as needed. It requires no database access or BBS drop file. The bulletin omits connection addresses, hostnames, session IDs and message text.

## Build and test

Use a C++17 compiler. On Windows run `./build.ps1` in PowerShell with Visual Studio 2022 Build Tools installed at the default location. On Linux and FreeBSD use the matching command.

```sh
# Linux
g++ -std=c++17 -O2 -Wall -Wextra -s -static-libstdc++ -static-libgcc lastcall.cpp -o lastcall

# FreeBSD
c++ -std=c++17 -O2 -Wall -Wextra -s lastcall.cpp -o lastcall
```

Run `python3 tests/run.py` from the project directory, or `py -3 tests/run.py` on Windows. The tests use a temporary board and synthetic calls. Add `--preview` to write the sample bulletin to `example.ans` in the current directory. Python is only needed for testing.

## Credits

David Pierron's **SFLO** (1992–1994) for the original Spitfire BBS inspired the logoff bulletin and the new caller marker. SFX Last Call and its ANSI template are by xbit44. OpenAI Codex assisted with development, testing and documentation.
