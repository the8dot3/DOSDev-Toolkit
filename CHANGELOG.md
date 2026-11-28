# Changes

## 0.1 (2026-11-28)

The first version: the screen, menu, dialog, mouse and platform code of
DS 0.2.1, taken out of DS and made into a library (`SHARED.md` says what
came from where).

- The screen: cells, DE's and DS's colour roles, the themes of DOSDev
  (following `DOSDEV_PALETTE`, else Borland blue), drawing calls, windows,
  25 or 50 lines, and character shapes of the program's own, given again
  after a change of lines or another program.
- Input: keys and the mouse in one call, with the double press and the
  wheel; a press on the key row is that item's key.
- A menu bar made from the program's table, with items that are ticked
  or left out by hooks, and each item's key. A menu shows as many items
  as fit above the status row.
- A main loop (`tk_run`), or the calls for a loop of the program's own
  (`tk_running` says when to stop).
- Dialogs: a message, a question with buttons, a line to type, a short
  list, a manual with topics, and the parts they are made of; a list in a
  window; a file picker with folders and drives, hidden files if asked.
  Text cut for room is marked with "...".
- Files: reading a folder, paths (a path that does not fit is refused,
  not cut), `.ini` files read and written keeping every line.
- Running another program with the screen as DOS had it.
- The screen, colours, character shapes and mouse put back on every way
  out: `tk_done`, `exit()` or a return from `main` without it, out of
  memory, a crash (SIGSEGV, SIGFPE, SIGABRT, SIGILL), and around another
  program. Ctrl+C is a key; Ctrl+Break does nothing.
  DOS's critical errors fail instead of asking "Abort, Retry, Fail?".
- For tests: a stand-in platform for Linux, scripted keys and mouse, and
  helpers to read the screen; a pretend DOS to test `TKDOS.C`.
- `examples/HELLO.C`, a whole program in 117 lines, and its tests.
- 0.1 was reviewed before its release; the fixes are in this version
  (`docs/REPORT-0.1.md`, "Review and fixes").
- `README.md`, `TOUR.md`, `MIGRATE.md`, `SHARED.md`.
