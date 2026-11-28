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
- Tests: `tests/TKTESTS.C` (230 checks), `tests/HELLOT.C` (20),
  `tests/DOSMOCK.C` (33: runs `TKDOS.C` itself against a pretend DOS and
  checks the order of what is changed and put back).

`make test`: 283 checks, all passing, under the address and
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

## Still needs a real DOS run

HELLO in DOSBox-X: the screen given back as it was; menus by keys and
mouse; the file picker; the manual; the themes; 50 lines; an empty floppy
drive in the picker. Not reachable from HELLO: redefined character shapes
on a real VGA, running a child program, changing lines, and the restore
after a crash; these are tested on the host and the pretend DOS until a
program uses them.
