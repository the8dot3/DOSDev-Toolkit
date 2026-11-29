# Changes

## 0.2 (2026-11-29)

- Screen sizes: `tk_sizes`, `tk_set_size(cols, rows)` and a ready-made
  dialog, `tk_pick_size`: 80 x 25, 43 and 50 on a VGA, and the VESA text
  modes 108h-10Ch (80 x 60, 132 x 25, 43, 50, 60) the card lists.
  `tk_lines` stays. DOS gets its own size back on every way out and
  around `tk_exec`; the program's size comes back after a child. After a
  change, failed or not, TK's cells follow the screen. Everything TK
  draws is laid out for every size from 80 x 25 to 132 x 60.
- TK draws the mouse pointer itself, in every size (the DOS mouse driver
  draws none in the VESA text modes). From DE 0.8.1.
- `tk_peek`: the waiting key, left waiting.
- `tk_status_parts`: the status row from parts, the last dropped whole.
- `tk_window_foot`: a text in a window's bottom edge.
- Menu items' F keys and Ctrl and Alt keys come before the program's key
  function, which can no longer switch them off.
- `TK_A_MARK1` to `TK_A_MARK3`: colours for marking data, tested for
  contrast on all four palettes.
- `tk_screen_give` and `tk_screen_take`: the display for the program
  itself (a picture in a graphics mode), and back; DOS's text mode on a
  crash or exit in between.
- After leaving, DOS's text is put back when DOS was in a VESA text mode
  too, and a program's last screen at another size is shown as much as
  fits; character shapes are kept for a size that allows them; a
  question's buttons wrap onto more rows; the file picker's shadow stays
  off the status row; `tk_peek` passes over Ctrl+Break and keeps the
  pointer following the mouse.
- HELLO: View > Screen size.
- For platforms: `tk_plat_peek`, `tk_plat_sizes`, `tk_plat_set_size`
  (in place of `tk_plat_lines`), `tk_plat_cell`, `tk_pointer`,
  `tk_pointer_lost`. For tests: `t_move`, `t_cell_writes`, `t_size_fail`;
  `t_reset` puts the screen back to 80 x 25.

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
