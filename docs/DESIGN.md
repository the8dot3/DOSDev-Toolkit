# The DOSDev Toolkit 0.1: design and plan

Written 2026-11-28 by Claude for Ardenne, who gave free rein on the
details. Claude's calls are listed at the end for review.

## What it is, and why

DE (the editor) and DS (the shell) are both text-mode DOS programs with
the same look: a menu bar, windows with frames and shadows, dialogs, a
status row and a key row, a mouse, and DOSDev's colour themes. DS was
started from a copy of DE's code for all that. The toolkit is that code
made into one small library, so the next program starts from a library
and a 100-line example, not from a copy of a whole program.

It is called TK. A program includes `TK.H` and compiles the `TK*.C`
files in with its own.

## Goals

- A new program with a menu bar, a dialog and a list is about 100 lines.
- Only one file knows it runs on DOS; everything else, and every program
  built on TK, also builds on Linux against a stand-in screen, so
  programs are tested with scripted keys as DE and DS are.
- The code is read as a lesson: `TOUR.md` explains each part and why.
- Proven by a real program: DX, the file inspector (repository
  DOSDev-Inspect), is built on it straight away.

## Not in 0.1

- **Moving DE and DS onto TK.** They work today and are in daily use.
  Changing what they are built from is a risk that should wait until
  Ardenne has used the new DE 0.7 and DS 0.2, and until DX has shown TK
  holds up. TK is built so that this move is possible; `MIGRATE.md` says
  what it would take for each.
- Graphics modes, sound, more than one window on screen at once that the
  user moves or resizes (TK draws frames and dialogs; it is not a window
  manager).

## Where the code comes from

DS 0.2.1's `DOS.C`, `SCREEN.C`, `UI.C`, part of `FS.C` (reading a folder,
drives, paths), `CONFIG.C`'s INI reading, and its test platform. DS's are
the newer forks of DE's code and already have what DE's lack: character
shapes for icons, 50 lines, the mouse wheel and double press, the
critical-error handler, restoring everything on a crash, running other
programs. `SHARED.md` records where each file came from and what changed.

## What TK gives a program

- **The screen:** a grid of cells with colour roles, drawing calls (text,
  boxes, shadows, fills), themes that follow DOSDev, 25 or 50 lines.
- **Input:** one call that returns the next key or mouse event, with
  single and double press told apart and the wheel.
- **A menu bar** described by a table the program supplies (names, keys
  shown, command numbers, items that can be ticked or left out), F10 and
  Alt+letter, the mouse.
- **The status row and the key row.**
- **Dialogs:** a message, a question with buttons (one lit by default),
  a one-line input, a list to pick from, a file picker (folders and
  files, drives), and a text viewer for a manual with topics.
- **Running another program** and coming back with the screen right.
- **Files and settings:** reading a folder, path helpers, a small INI
  reader and writer that keeps what it does not understand.
- **A safe exit on every way out:** screen, colours, character shapes
  and the mouse are put back on exit, before a program is run, and on a
  crash.
- **For tests:** a stand-in platform, scripted keys and mouse, and
  helpers to read the screen.

A program supplies: its menu table, a function that draws its screen,
and a function that handles a command or a key.

## Files

| File | Holds |
| --- | --- |
| `TK.H` | Everything a program needs, with a comment on every call |
| `TKSCREEN.C` | Cells, colour roles, themes, drawing |
| `TKDOS.C` | The only file that knows DOS: video, keys, mouse, palette, shapes, running programs, the clock |
| `TKMENU.C` | The menu bar and its menus |
| `TKDIALOG.C` | Message, question, input, list, text viewer |
| `TKFILES.C` | Reading folders, paths, the file picker |
| `TKINI.C` | The INI reader and writer |
| `TKMAIN.C` | The main loop a program can use, the status and key rows, safe exit |
| `host/TKHOST.C`, `host/TKTEST.H` | The stand-in platform and test helpers |
| `examples/HELLO.C` | The 100-line program |
| `tests/` | TK's own tests |
| `TOUR.md`, `README.md`, `MIGRATE.md`, `SHARED.md`, `CHANGELOG.md` | Documents |

## Plan

1. **The library.** Bring the code over from DS 0.2.1, cut every DS-only
   part out of it (its menus, its panels, its commands), turn the menu
   bar into a table-driven one, name everything `tk_`, write `TK.H`,
   the host platform and TK's tests (each call, the menu bar from a
   table, each dialog, the file picker on real temporary folders, safe
   exit on a crash, 25 and 50 lines).
2. **The example and the documents.** `HELLO.C`: a menu bar with File and
   Help, a list of the current folder's files in a window, Enter shows a
   file's size in a message, F1 shows a two-topic manual, Alt+X leaves.
   `TOUR.md`, `README.md`, `MIGRATE.md`.
3. **Review, one fix pass, a run in real DOS.**

## Constraints

- GPL version 2 or later. C99 for DJGPP, `-Wall -O2`, `.C` names,
  compiled with `-x c`; a 386 and CWSDPMI, as DE and DS.
- No program-specific names or behaviour in the library.
- Every call that can fail says how in `TK.H`; nothing in the library
  ends the program except running out of memory, which restores the
  screen first.
- Plain wording in comments and documents; every claim true of the code.

## Claude's calls, for Ardenne to review

1. The name TK and the `tk_` prefix.
2. TK starts from DS's code, the newer fork, not DE's.
3. DE and DS are not moved onto TK in this version.
4. Programs compile TK's source files in; there is no built library file
   (the cross compiler's archiver is not needed, and a learner can read
   and step into everything).
