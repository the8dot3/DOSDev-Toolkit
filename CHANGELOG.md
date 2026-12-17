# Changes

## 0.6.0 (2026-12-17)

- **TK and TKG build with Open Watcom** (32-bit, DOS/4GW or DOS/32A) as
  well as DJGPP: the same files. `TKWATCOM.H` makes the DJGPP calls
  `TKDOS.C` and `tkg/TKGDOS.C` use (`__dpmi_int`, `_farpeekw`,
  `dosmemput`, `ScreenRows`, `findfirst`...) out of Open Watcom's and
  DPMI's own, with the same names and meaning, so the two files stay
  one; the few places that need more say `#ifdef __WATCOMC__` (the full
  path, a file's attributes, closing a search, TKG's clock).
- Long file names with Open Watcom too: build every file with
  `-D__WATCOM_LFN__`, and its long-name library is linked in.
- `make watcom` (Linux) and `BUILDW.BAT` (DOS) build the examples with
  Open Watcom: `HELLOW.EXE` and `HELLOGW.EXE`. `make test` compiles every
  file with Open Watcom's every warning when `wcc386` is on the `PATH`.
- `tkg/TKG.C`: three things only C99 allows (a structure filled from
  variables, a compound literal) written the C89 way, which Open Watcom
  takes. `TKMAIN.C`: putting the signal handlers back without a `?:`
  between two kinds of function pointer, which Open Watcom warns of.
  Nothing changes for a DJGPP program.

Tried in DOSBox-X by eye, the Open Watcom build, with DOS/4GW and with
DOS/32A: HELLO (its menus, the screen sizes with VESA's, a dialog, long
names, the way out) and HELLOG (the 640 x 480 true-colour screen, the
file picker). Not tried: a real machine.

## 0.5.1 (2026-12-14)

- TKG: `tkg_dialog(w, h, title, &x, &y)`, for a dialog of a program's
  own making: it draws the whole screen afresh and a box in the middle,
  and says where the box is. DOSDev Paint's colour dialog is built on
  it. `tkg/README.md` shows the loop.
- TK itself is unchanged.

## 0.5.0 (2026-12-14)

- **TKG, a toolkit for graphics screens**, in the folder `tkg/`: the
  menu bar, the key row, the dialogs (a message, a question, a line to
  type, a list, a file picker), the mouse with its own pointer, and
  DOSDev's themes, drawn in pixels. A program draws into a frame buffer
  of 0x00RRGGBB pixels and TKG shows it: at 640 x 480 in true colour
  (VESA; 32, 24, 16 or 15 bits a pixel), or at 320 x 200 in 256 colours
  where there is no true colour. The menu tables, the keys and the two
  ways out are TK's own (`TK.H`), so a program written for one reads
  the same for the other. A TKG program needs `TKG.H`, `TKG.C`,
  `TKGDOS.C` and `TK.H`, and none of TK's `.C` files.
- `examples/HELLOG.C`, its example: a picture drawn with the mouse, one
  of each dialog, both screen sizes. `make` and `BUILD.BAT` build
  `HELLOG.EXE` beside `HELLO.EXE`.
- `tkg/README.md`, its guide: the example walked through, how the frame
  buffer, the two screens, the pointer and the dialogs work, what the
  DOS side does, and exercises.
- `host/TKGHOST.C`, a pretend machine for tests on Linux, which can
  save the screen as a picture at any step of a script; and
  `tests/TKGTESTS.C`, HELLOG run on it (`make test`).
- TK itself is unchanged from 0.4.3 but for its version number.

Tried in DOSBox-X by eye: HELLOG on both screens, with keys and mouse.
Not tried: a real video card (so the 24, 16 and 15 bit screens), a
wheel, a display with no VESA.

## 0.4.3 (2026-12-01)

- The wheel is smooth: steps of the wheel not yet given count as waiting
  (`tk_pending`), so a turn of several steps draws the screen once, not
  once a step. Long lists and DX's text view were sluggish under a quick
  turn.

## 0.4.2 (2026-12-01)

- `tk_rescan(path)`: inside DOSDev, DOSBox-X reads the drive of path
  again (its `RESCAN X: /Q`), so a file put into a folder from Linux is
  seen; outside DOSDev it does nothing. DOSBox-X keeps each host
  folder's list, and neither a new listing nor a lookup by the exact
  name sees such a file until then (tried in DOSBox-X).
- `tk_plat_mkdir` falls back to 39h only when the carry is set and AX is
  7100h, so a 7139h that worked is never tried again.

## 0.4.1 (2026-11-30)

- After "Exit to DOS" in a program DOSDev's menu started, `tk_exit_code`
  writes one line at the DOS prompt: "This is a DOS prompt: type EXIT to
  go back to DOSDev." (`tk_plat_say`, new on both platforms).
- `tk_mkdir` makes a folder by DOS's own call (7139h, or 39h without long
  names), not DJGPP's `mkdir`, which then sets the folder's attributes:
  on a host folder DOSBox-X keeps those in a file beside it,
  `.DBLOCALFILE_ATR_NAME`, which showed in the user's project. DOS's
  "access denied" is told apart as DJGPP's `mkdir` did: "already there"
  only when something of that name is there, else access denied (a full
  root folder, a read-only disk). A DOS without the long-name call (it
  answers 7100h) gets 39h.

## 0.4 (2026-11-30)

- Two ways out, as DOSDev wants them: `TK_EXIT_ITEMS(cmd)` at the end of
  a File menu, and `return tk_exit_code();` at the end of `main`.
  Started from DOSDev's menu (`DOSDEV_BACK=1`), the menu has "Exit to
  DOSDev" (Alt+X, exit code 100: DOSDev closes the session) and "Exit to
  DOS" (code 0); otherwise the one "Exit" (Alt+X, code 0). Both give the
  program the same command. `tk_host_back` says how it was started.
  `/CHECK` still ends with 0. HELLO uses them. A program run by
  `tk_exec` gets `DOSDEV_BACK` empty, so it shows the one Exit. An Exit
  to DOS the program declines is forgotten.
- The keys are the same in every dialog: Home and End light the first
  and the last button of a question, as in a list or a menu; in a short
  list (`tk_pick`, the drives, the screen sizes) PgUp and PgDn move the
  selection a page and the wheel moves it three items. (In a list in a
  window, the wheel scrolls the view and leaves the selection.)
- `make dos-test`: HELLO in real DOS (DOSBox-X), both exits and the
  screen back at 80x25 after them. `make release`: the version checked,
  the tests, `dist/` with checksums. `tools/spread.sh`: TK copied into
  DS and DX, and their tests run.

## 0.3.1 (2026-11-29)

- TK is under the zlib licence, in place of the GNU General Public
  License: any program may be built on it, under any licence. Each of
  TK's files says so in its first line. Nothing else changed.

## 0.3 (2026-11-29)

What DS, the DOSDev Shell, needed to move onto TK (DS 0.3 is built on
it), and DOSDev's default screen size.

- DOSDev's screen size: `tk_size_default(&cols, &rows)` reads
  `DOSDEV_SCREEN=COLSxROWS`, which DOSDev 0.19 sets in its DOS sessions
  when the user chose a default; 0 if it is there, well formed and a
  size this display offers, else -1, without a word. The rule for every
  program: its own saved size wins; else DOSDev's; else DOS's own.
  `tk_pick_size` lists the default first ("DOSDev's setting (132 x 50)",
  "DOSDev's setting (DOS's own size)", or outside DOSDev "No size of its
  own (DOS's)"); choosing it returns `TK_SIZE_DEFAULT`, which a program
  takes as "forget my own saved size". `tk_set_size(0, 0)` is DOS's own
  size. HELLO follows the rule.
- Menus made as they open: `TK_Menu` has a third field, `build`, which
  fills the menu's items each time it opens (a list of drives; "On" or
  "Off" at an item's right). Their keys work as any item's.
- `TK_App` has a last field, `first_menu`: the menu F10 lights first (1
  past a system menu).
- `tk_progress(text, ask)`: the status row during a long job, with Esc
  to stop and an optional question.
- File work: `tk_mkdir`, `tk_rmdir`, `tk_set_time`, `tk_set_attr`,
  `tk_free`, `tk_long_names`, `tk_true_name`, `tk_drive_dir`,
  `tk_which`, and their `tk_plat_` calls (DS 0.2.1's code, in
  `TKDOS.C`). `tk_ms`: a clock in milliseconds.
- The new struct fields go last, so 0.2's tables still compile.
- For tests: `t_free`, `t_lfn`, `t_true_name_off`, `t_path`;
  `t_dir_reads`, `t_file_opens` and `t_chdirs` count those calls.
- `TKDOS.C` includes `<fcntl.h>` for `_use_lfn`.

After the review of 0.3:

- `tk_boxed`: every box and menu TK draws over the program sets it, and
  `tk_progress` draws the program again first, so an answered question
  never stays on the screen while a job goes on (0.3 at first redrew
  only after its own question).
- `tk_keys_drop()`: lets go of every key waiting, for a question in the
  middle of a job.
- `tk_check(argc, argv, name)`: `PROGRAM /CHECK FILE` starts and stops
  without a key and writes "NAME ok" in FILE. HELLO uses it.
- A message wraps at 52 columns on 80 and up to 70 on a wider screen,
  and keeps up to `tk_rows - 9` lines (16 on 25 rows).
- A key is looked up only in the menus' `items` tables, never by
  calling a `build` hook, so a key makes no menu. A built menu whose
  items have keys lists those items in `items` too.
- `tk_pick_size` says so when its first entry can't be set;
  `DOSDEV_SCREEN` takes `x` or `X`.
- `tk_plat_done` empties the BIOS keyboard buffer and clears its
  Ctrl+Break bit.
- DOSMOCK tests `tk_plat_mkdir`, `rmdir`, `set_time`, `drive_dir` and
  `which` finding a program.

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
