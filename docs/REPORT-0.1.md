# TK 0.1: the builder's report

Plan items 1 and 2 of `docs/DESIGN.md` are done: the library, its tests,
the example and the documents.

## What was built

- `TK.H`: the whole API, with a comment on every call.
- The library: `TKSCREEN.C`, `TKMAIN.C`, `TKMENU.C`, `TKDIALOG.C`,
  `TKFILES.C`, `TKINI.C`, `TKDOS.C`, taken from DS 0.2.1 at `03ec212`
  (`SHARED.md` says where each file came from and what changed).
- `host/TKHOST.C` and `host/TKTEST.H`: the stand-in platform and test
  helpers, for TK and for any program built on it.
- `examples/HELLO.C`: 117 lines with comments.
- Tests: `tests/TKTESTS.C` (268 checks), `tests/HELLOT.C` (20),
  `tests/DOSMOCK.C` (37: runs `TKDOS.C` itself against a pretend DOS and
  checks the order of what is changed and put back).

`make test`: 325 checks, all passing (283 before the review), under the address and
undefined-behaviour sanitizers. Every make target was run with GNU Make
4.3 and with DOSDev's GNU Make 4.2.1.

## Left out, and why

- DS's file-work platform calls (attributes, free space, true names) and
  its progress line: nothing in TK 0.1 uses them. DS needs them to move
  onto TK.
- Menu items made when a menu opens, and text at an item's right; DE's
  dialog extras (a question placed away from the text, the filtered pick
  list, a typed name in the file box, a program run with its output kept
  in a log). All are listed in `MIGRATE.md`.
- Scroll bars on lists, and Tab between the file picker's list and its
  buttons.

## Different from DS on purpose

- F10 lights the first menu title.
- A dialog's hot letter works only with no Ctrl or Alt held.
- The key row draws only as many items as the mouse can press.
- The shapes are put back with the mouse pointer off, and nothing is
  freed on the crash path.

## Found in DS's code while extracting it

- A dialog's hot letter also answers with Ctrl or Alt held (`box_run` in
  DS's `UI.C`, and DE's `msg_box`): Ctrl+S answers "Stop here?" as Stop.
- The key row can draw a 17th item the mouse cannot press (DS has 12).
- One rough edge stays, in `TKDOS.C` as in DS: a critical error that
  allows neither Fail nor Ignore gets Fail, which DOS turns into Abort,
  and the program then ends without the screen put back.

## Real DOS

HELLO.EXE has been run in real DOS: the list, the menus, the file
picker, the manual, the message and a clean exit worked.

Still to try there: the menus and the picker with the mouse (CuteMouse:
press, drag, double press, wheel); an empty floppy drive in the picker
("A:\ can't be read.", no "Abort, Retry, Fail?"); HELLO in DOSDev with
each theme's `DOSDEV_PALETTE`, and started on a screen that already has
50 lines (HELLO keeps the lines it finds; it cannot change them itself);
Ctrl+C and Ctrl+Break, which should not stop it. Not reachable from
HELLO at all: redefined character shapes on a real VGA, running a child
program, changing lines, and the restore after a crash. These are tested
on the host and the pretend DOS until a program uses them.

## Review and fixes

The review of 0.1 found 16 things. Each was checked against the code
first; all 16 were right. Each code fix has a test written first, seen
to fail, and seen to fail again when the fix is undone.

1. `tk_join` cut a long path silently, and the picker returned it.
   Now `tk_join` returns 0 or -1; the picker shows a message instead.
   Its other callers check it too (`tk_plat_dir`), and `tk_ini_save`
   now checks that its temporary name fits.
2. No safety net for `exit()` without `tk_done`. `tk_init` registers
   `tk_done` with `atexit`, once; out of memory no longer restores twice.
3. `tk_message`/`tk_ask` dropped text past 12 lines and drew a long
   title past the frame. The box widens for the title (cut with "..."
   past the screen's width less 4); the 12th line ends with "...".
   `TK.H` states both limits.
4. The picker could not show hidden files. `tk_pick_file` has a `flags`
   argument (`TK_DIR_HIDDEN`; 0 as before). HELLO, the tests, `README.md`
   and `TOUR.md` follow.
5. A menu taller than the desktop. A menu shows at most
   `TK_DESK_ROWS - 2` items; the rest can't be chosen in it (their keys
   still work). Documented in `TK.H`.
6. `tk_input` with `max` below 1 wrote `buf[-1]`. It returns -1.
7. Ctrl+Break was said to be a key. It is not: DJGPP's
   `__djgpp_set_ctrl_c(0)` turns off only Ctrl+C's signal (flag 1 of
   `__djgpp_hwint_flags`; Ctrl+Break is flag 2), so Ctrl+Break still
   raises SIGINT, which TK ignores; and its BIOS word 0000h becomes
   `TK_NONE` and is passed over. `TK.H`, `TOUR.md`, `README.md` and
   `CHANGELOG.md` say so; the 0000h part is tested on the pretend DOS,
   the SIGINT part is from DJGPP's header and library, untried on real DOS.
8. `tk_done`'s comment said "what DOS showed"; after `tk_exec` it is the
   last program's screen. The comment says that.
9. "A double press does nothing" in dialogs was untrue for the picker's
   list. The comment names that one place.
10. `tk_shapes` crashed with `dots8` NULL. Either may be NULL: that height
    keeps the display's shapes.
11. When `tk_ini_save`'s last rename failed, both copies were gone. The
    temporary file is kept, and `TK.H` says so.
12. Tests: the empty SIGINT check now runs in a child; the pretend DOS
    checks the mouse pointer is hidden on exit and on a crash (counting
    hides as the driver does), Ctrl+Break, and `TK_EXEC_SHELL`'s line;
    new tests for paging in `tk_pick` and `tk_manual`, a dialog and the
    manual at 50 lines, `TK_EXEC_SHELL` on the host, and items 1-6, 10,
    11.
13. `TOUR.md`'s own loop did not stop on `tk_quit`. New `tk_running`;
    `tk_run` is that loop, the tour shows it exactly, and
    `test_own_loop` runs it.
14. `TOUR.md` had no help with C. New chapter 0, "The C you will meet",
    and the glossary to match.
15. `MIGRATE.md` put `plat_drive_dir` in `OPEN.C`; it is `PANEL.C`'s.
16. This report listed themes and 50 lines under HELLO without saying
    HELLO cannot change them; "Real DOS" above now says what HELLO can
    and cannot show.

Public signatures changed: `int tk_join(...)` (was `void`),
`tk_pick_file(title, dir, out, flags)`. Added: `int tk_running(void)`,
and `t_rename_fail` in `host/TKTEST.H`.
