# TK, the DOSDev Toolkit 0.6.0

TK is a small C library for text-mode DOS programs in the style of DE
(the DOSDev Editor) and DS (the DOSDev Shell): a menu bar, windows with
frames and shadows, dialogs, a status row and a key row, the mouse, and
DOSDev's colour themes, at every screen size the display has, from 80 x
25 to 132 x 60. It began as the screen, menu, dialog, mouse and platform
code of DS 0.2.1, taken out of DS and made into one library; 0.2 adds
DE 0.8.1's screen sizes and mouse pointer, and what DX, the first
program built on TK, found missing; 0.3 adds what DS needed to move onto
TK (menus made as they open, a progress line, the file work's calls) and
DOSDev's default screen size; 0.4 adds the two ways out DOSDev wants
(to DOSDev's menu, or to the DOS prompt), and a test in real DOS. TK
draws the mouse pointer itself,
so it shows in every size (the DOS mouse driver draws none in the VESA
text modes).

With TK, a new program with a menu bar, a window and a dialog is about
a hundred lines. The example in this repository, `examples/HELLO.C`, is
126 lines with its comments.

Since 0.5.0 there is a second toolkit beside it: **TKG**, for programs
on a graphics screen (a paint program, a map editor, a viewer). It has
the same menu bar, key row, dialogs, mouse and themes, drawn in pixels,
at 640 x 480 in true colour or 320 x 200 in 256 colours. It lives in
the folder `tkg/`, with a guide of its own, `tkg/README.md`, and its
example is `examples/HELLOG.C`.

Since 0.6.0 both build with **Open Watcom** too (32-bit, DOS/4GW or
DOS/32A), as well as with DJGPP: the same files, nothing to choose.
`TKWATCOM.H` gives `TKDOS.C` and `tkg/TKGDOS.C` the few DJGPP calls they
use, made with Open Watcom's and DPMI's own.

TK is written to be read. `TOUR.md` explains how each part works and
why. `TK.H` says what every call does, what it returns, and how it fails.

## What is in it

| File | Holds |
| --- | --- |
| `TK.H` | Everything a program needs, with a comment on every call |
| `TKSCREEN.C` | Cells, colour roles, themes, drawing, character shapes |
| `TKMAIN.C` | Taking the screen and giving it back on every way out, the main loop, the status and key rows, running another program |
| `TKMENU.C` | The menu bar, made from the program's table |
| `TKDIALOG.C` | A message, a question, a line to type, a short list, a manual; a list in a window |
| `TKFILES.C` | Reading a folder, paths, files, the file picker |
| `TKINI.C` | Reading and writing `.ini` files, keeping what it does not understand |
| `TKDOS.C` | The only file that knows DOS: video, keys, mouse, colours, shapes, folders, running programs |
| `host/TKHOST.C`, `host/TKTEST.H` | A stand-in for `TKDOS.C` on Linux, and the helpers tests use |
| `examples/HELLO.C` | The example |
| `tests/` | TK's tests, HELLO's tests, and a test of `TKDOS.C` on a pretend DOS |
| `tkg/TKG.H`, `tkg/TKG.C`, `tkg/TKGDOS.C` | TKG, the toolkit for graphics screens (`tkg/README.md`) |
| `host/TKGHOST.C`, `host/TKGHOST.H` | A stand-in for `TKGDOS.C` on Linux, for tests |
| `examples/HELLOG.C` | TKG's example |

A program includes `TK.H` and compiles TK's `.C` files in with its own.
There is no library file to link. You can read and step into every line.

## The example, walked through

HELLO lists the files in the folder it starts in. Enter shows the size
of the file that is lit. File > Open finds a file in any folder. View >
Screen size changes the screen's size. F1 shows a manual with two topics.
Alt+X leaves.

Here is how it is built, from the top of `examples/HELLO.C` down.

**The commands.** Every menu item has a command number. HELLO names its
five:

```c
enum { CMD_OPEN = 1, CMD_EXIT, CMD_SIZE, CMD_MANUAL, CMD_ABOUT };
```

**The menu bar is data.** Each item has a label (the letter between `~`
is its hot letter), the key shown at its right, that key, and its
command:

```c
static const TK_Item file_menu[] = {
    { "~O~pen...", "F3", TK_F3, CMD_OPEN },
    TK_MENU_LINE,
    { "E~x~it", "Alt+X", TK_ALT | 'X', CMD_EXIT },
    TK_MENU_END
};
```

TK draws the bar and the menus from these tables. F10, Alt+F and a press
of the mouse on "File" open them. Pressing F3 does what File > Open does,
because the item says its key is `TK_F3`. HELLO writes no code for any
of this.

**The key row is data too:** `{ "F1 Help", TK_F1 }` and so on. A press of
the mouse on an item of the key row is that item's key.

**The manual** is an array of lines. A line underlined with dashes starts
a topic. `tk_manual(manual, NULL)` shows its contents, then a topic.

**Drawing.** TK calls the program's `draw` function whenever it draws
the screen. HELLO's draws a window over the desktop, the list of files in
it, and the status row:

```c
static void draw(void)
{
    char count[32];
    tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, tk_cols, folder, 1);
    tk_list_draw(&list, TK_DESK_TOP + 1, 1, TK_DESK_ROWS - 2, tk_cols - 2, file_name, NULL, 1);
    snprintf(count, sizeof count, "%d files", list.n);
    tk_status(list.n ? files[list.cur].name : "No files here.", count);
}
```

`tk_list_draw` asks `file_name(i, ctx)` for each row's label. The list
itself is a `TK_List`: how many items (`n`), which is lit (`cur`), which
is at the top (`top`).

**Commands.** TK calls `command` with the command of the item chosen,
from a menu or by its key. `CMD_OPEN` runs the file picker,
`tk_pick_file`, which returns 0 and the chosen file's path (its last
argument, 0, leaves hidden files out; `TK_DIR_HIDDEN` would show them).
`CMD_EXIT`
calls `tk_quit`, which ends the main loop. `CMD_SIZE` calls
`tk_pick_size`, TK's own list of the screen sizes this display has.

**Keys.** Every other key goes to `key` (after the menus, and after the
items' F keys and Ctrl and Alt keys, so `key` can never switch off F3 or
Alt+X). HELLO gives it to its list:

```c
static int key(int k)
{
    int used = tk_list_key(&list, k);
    if (used == TK_CHOSEN)
        show_size(files[list.cur].name, files[list.cur].size);
    return used != 0;
}
```

`tk_list_key` moves the light for Up, Down, PgUp, PgDn, Home, End, the
wheel and a press of the mouse. It answers `TK_CHOSEN` for Enter, or for
a double press on a row. `show_size` puts the size in a message box with
`tk_message`, which waits for Enter or Esc and then returns.

**`main`.** It answers `HELLO /CHECK FILE` (below), reads the folder,
takes the screen with `tk_init`, takes DOSDev's screen size if DOSDev set
one, runs TK's main loop with `tk_run`, and gives the screen back with
`tk_done`:

```c
    static const TK_App app = { menus, key_row, draw, command, key };
    int cols, rows, st = tk_check(argc, argv, "HELLO 0.4");
    if (st >= 0)                       /* HELLO /CHECK FILE: started, stopped, said so in FILE */
        return st;
    tk_cwd(folder);
    read_folder();
    if (tk_init(&app)) {
        fputs("HELLO needs a text screen of at least 80 columns and 25 rows.\n", stderr);
        return 1;
    }
    if (!tk_size_default(&cols, &rows))  /* DOSDev's screen size, if it set one */
        tk_set_size(cols, rows);
    tk_run();                          /* until tk_quit */
    tk_done();
    return tk_exit_code();             /* 100: back to DOSDev's menu; 0: DOS */
```

`TK_App` is what the program gives TK: its menus, its key row, and its
three functions (a sixth field, `first_menu`, left out here, is 0).

**The screen's size.** DOSDev sets `DOSDEV_SCREEN` (such as `132x50`) in
its DOS sessions when the user chose a default size. `tk_size_default`
reads it, and answers 0 only if it is well formed and a size this
display offers. Every program follows one rule: its own saved size wins;
else DOSDev's; else DOS's own. HELLO saves no size of its own, so it
takes DOSDev's, or keeps DOS's. A program that saves one (DS does, in
`DS.INI`) sets it first, and asks `tk_size_default` only when it has
none. In `tk_pick_size`'s list the first entry is that default; choosing
it returns `TK_SIZE_DEFAULT`, and the program forgets its own.

**Two ways out.** DOSDev starts a program straight from its menu with
`DOSDEV_BACK=1` set, and after it ends closes the DOS session when the
exit code is exactly 100 (`IF ERRORLEVEL 100 IF NOT ERRORLEVEL 101 EXIT`).
So HELLO's File menu ends with one line, `TK_EXIT_ITEMS(CMD_EXIT)`, and
`main` with `return tk_exit_code();`. Started from DOSDev's menu, the
File menu shows "Exit to DOSDev" (Alt+X: exit code 100, and DOSDev
closes the DOS session, so its menu is back) and "Exit to DOS" (code 0:
you stay at the DOS prompt, and `tk_exit_code` writes there "This is a
DOS prompt: type EXIT to go back to DOSDev."). Started any other way, it shows the one
"Exit" on Alt+X, code 0, as before. Both items give the program the same
command, so whatever leaving needs (DS saves its settings, a note-taker
its notes) is written once; TK remembers which was chosen.
`tk_host_back` says whether the program was started from DOSDev's menu.

**`/CHECK`.** `HELLO /CHECK FILE` takes the screen and gives it back
without waiting for a key, and writes "HELLO 0.4 ok" in FILE: a build
runs it to see that the program it made starts (DOSDev does this for DE
and DS). `tk_check` does it for any TK program: it returns -1 when the
program was not started so, else the exit status.

If HELLO crashes, TK still puts the screen, the colours and the character
shapes back before DOS says what happened; and if it ends by `exit()`
without `tk_done`, TK still gives the screen back. Ctrl+C does not stop
it: TK makes Ctrl+C a key like any other. Ctrl+Break does nothing.

## Building and testing

On Linux, with DJGPP's cross compiler (`i586-pc-msdosdjgpp-gcc`) on the
`PATH`:

```
make            # build/HELLO.EXE and build/HELLOG.EXE
make test       # all the tests, on Linux
make dos-test   # HELLO in real DOS, in DOSBox-X (below)
make release    # checks the version, tests, makes dist/ (below)
make clean      # removes build/
```

In DOS, with DJGPP (in the DOSDev Workbench), from this folder:

```
BUILD
```

`BUILD.BAT` makes `BUILD\HELLO.EXE` and `BUILD\HELLOG.EXE` with the same compiler options as
the Makefile: `-Wall -O2 -g`, and `-x c`, because GCC would take a file
ending in `.C` for C++.

With Open Watcom, `make watcom` on Linux (with `wcl386` on the `PATH` and
`WATCOM` set, as in DOSDev's Terminal), or `BUILDW` in DOS, makes
`HELLOW.EXE` and `HELLOGW.EXE`: the same two programs, run with DOS/4GW.
The options are `-cc` (C: `wcl386` too would take `.C` for C++), `-wx`
(every warning) and `-D__WATCOM_LFN__`, for long file names; every file
of a program needs that last one, as it changes the size of a name in
Open Watcom's headers. A program of your own on TK, built with Open
Watcom: compile TK's `.C` files in with it, with those options.

`make test` runs `tests/run.sh`. It needs `gcc` and builds everything
with the address and undefined-behaviour sanitizers:

1. `TKDOS.C` is type-checked against stand-ins for DJGPP's headers
   (`tests/stubs/`).
2. `TKDOS.C` is run against a pretend DOS (`tests/DOSMOCK.C`), which
   writes down every change to the machine, so the test can check the
   order: what TK changed is put back before a program runs, when TK
   ends, and on a crash.
3. TK's own tests (`tests/TKTESTS.C`) drive each part with scripted keys
   and mouse on a stand-in screen, and check real cells and colours.
4. HELLO's tests (`tests/HELLOT.C`) run HELLO from start to end the same
   way.
5. TKG's tests (`tests/TKGTESTS.C`) run HELLOG from start to end on
   TKG's own pretend machine, with scripted keys and mouse, and check
   the files it saved, its exit codes and the screen's sizes.
6. With Open Watcom's `wcc386` on the `PATH` (and `WATCOM` set), every
   file is compiled by it with every warning; any warning fails.

Each prints a line for each failure and its totals. What the tests cannot
check is how a real BIOS, VGA and mouse driver behave: that needs DOS.

`make dos-test` runs HELLO in DOSBox-X on a virtual display, with keys
typed by DOSBox-X's AUTOTYPE (`tests/dos/dostest.sh`): `HELLO /CHECK`,
then three runs that each open a menu, change to 80x50 and to 132x43,
open a dialog and leave, once as from a DOS prompt (Exit, code 0) and
twice as from DOSDev's menu (Exit to DOSDev, 100; Exit to DOS, 0). After
each run DOS writes down the exit code and the screen's size, and the
test checks that DOS is back at 80x25. Each run is a DOSBox-X of its
own. On a virtual display, DOSBox-X now and then stops part way (it
hangs while changing to the VESA size, or AUTOTYPE stops typing); the
program then never ends, so that run is tried again, up to five times,
and the result names how many were. A run that ends with any other code
than the one it should (1 to 99 too), or at a wrong size, fails at once.
It needs docker with the image `dosdev-x` (`DOS_IMAGE`), DOSBox-X
(`DOSBOX_X`, a folder with `bin/dosbox-x`, or `dosbox-x` on the PATH),
its libraries if the image lacks them (`DOSBOX_LIBS`), `CWSDPMI.EXE`
(`CWSDPMI`) and the cross compiler. Without one of them it says what is
missing, says that nothing was tested, and ends with 0. The same test,
with each program's own keys, is in DS and DX. For example:

    make dos-test DOSBOX_X=/opt/dosbox-x CWSDPMI=/opt/djgpp/bin/CWSDPMI.EXE

`make release` checks that the version is the same in `TK.H`, this
file's title and `CHANGELOG.md`, runs the tests, makes
`dist/tk-VERSION.tar.gz` (TK's and TKG's files, the stand-ins, the examples, the
tests and tools, so that `make test` runs in it too, and the docs) with `dist/SHA256SUMS`, and prints the git commands to commit and
tag it. It commits, tags and pushes nothing.

`tools/spread.sh DS-CHECKOUT DX-CHECKOUT ...` copies this TK into the
programs built on it (`make tk-refresh` in each), runs their tests, and
lists DOSDev's project templates that carry TK. It commits nothing.

## Starting a new program

1. Make a folder for it, and copy `TK.H` and the seven `TK*.C` files
   into it (or point the compiler at this folder with `-I`).
2. Copy `examples/HELLO.C` as your program's main file, and change its
   tables: the menus, the key row, the manual.
3. Change `draw`, `command` and `key` to do your program's work.
4. End its File menu with `TK_EXIT_ITEMS(CMD_EXIT)` and its `main` with
   `return tk_exit_code();`, as HELLO does.
5. Build it with all of TK's files:

   ```
   gcc -Wall -O2 -g -o PROG.EXE -x c PROG.C TK*.C
   ```

6. Test it on Linux as HELLO is tested: compile it with
   `host/TKHOST.C` in place of `TKDOS.C`, and with `-Dmain=prog_main`, and
   write a test program that queues keys with `t_keys`, calls
   `prog_main`, and checks the screen with `t_find`, `t_has` and
   `t_attr`. `tests/HELLOT.C` and `tests/run.sh` show each step.

`TOUR.md` has three exercises that change HELLO: a new menu item, a
dialog with two lines to type, and a second window.

## Licence

TK is under the zlib licence (`LICENSE`). In plain words:

- You may use TK in any program, free or sold, open source or closed.
- You may change TK's files. If you give changed ones away, say that
  they are changed.
- Keep the licence notice with TK's source files: each file's first
  line points to `LICENSE`, and `LICENSE` must stay as it is.
- There is no warranty.

DS and DX, the DOSDev programs built on TK, are under the GNU General
Public License, version 2 or later. The zlib licence allows that: a
program built on TK may be under any licence.
