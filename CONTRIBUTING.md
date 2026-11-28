# Adding to picocalc-extras

New pieces, fixes and better ideas are welcome. If you've written something
for your own PicoCalc program that another program could use, it may belong
here rather than in a copy of its own: one place to fix it, and everyone
who pins a release gets the fix.

## What a piece looks like

- **A folder of its own** (`mything/`), with the code and a `.cmake` file
  that a program brings in with one `include()`.
- **A README** in the folder: what it does, what it needs, and a section
  called **"Using it in a program"** with the lines to copy (CMake and C),
  like the one in [`bluetooth/README.md`](bluetooth/README.md).
- **The same ground as the rest:** an RP2350 PicoCalc, the Pico SDK, and
  Blair Leduc's [picocalc-text-starter](https://github.com/BlairLeduc/picocalc-text-starter)
  drivers where it touches the screen, keyboard or card. Say so in the
  README if it needs more (a Pico 2 W, the SDK's `develop` branch).
- **MIT-licensed**, like the rest, or under the licence of the code it's
  built on if that's what that code requires; say which at the top of
  each file.
- **A line in the table** in the main README.
- If you can, **a program that uses it** (yours, or a small one in
  `examples/`), so others have something to copy from.

## Keys every program shares

So that someone moving between PicoCalc programs doesn't have to remember
each one's way out, programs built with picocalc-extras keep to these:

| Key | Does |
|---|---|
| **Ctrl+Esc** | Quits, back to the shell, in every program. If there's unsaved work, ask first. |
| **Esc** | Also quits, in a program that has no other use for Esc. A program that needs Esc itself (a terminal, an editor, an emulator) keeps it, and Ctrl+Esc is the way out. |
| **Shift+F5** | A screenshot to `/screenshots` (`lcd_screenshot()` in `screenshot/`). The keyboard sends it as `KEY_F10`. |

The program's help or status line says it the same way:
`Ctrl+Esc: quit   Shift+F5: screenshot`. A game's own quit command
(Adventure's QUIT, say) stays as well. The PicoCalc's keyboard and a
Bluetooth keyboard both report Ctrl as a key of its own, so Ctrl+Esc
needs nothing special to read. (On a PC, Windows takes Ctrl+Esc for its
Start menu, so in an emulator press it with the on-screen keys.)

## How to send it

Open a pull request, or an issue first if you'd like to talk it over.
Pieces are tried on a real PicoCalc before a release, and each release is
tagged so programs can pin it as a git submodule; a change that would
break programs pinned to the current release goes in the next major
version, and the release notes say what to change.

Fixes to an existing piece are just as welcome: a pull request with what
was wrong and how you found it.
