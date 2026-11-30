# A tour of TK 0.4

This tour is for reading beside the source. It explains how each part of
TK works and why it is built that way. Many of the reasons are lessons
DS learnt from its reviews; where that is so, the tour says what went
wrong first.

Read `examples/HELLO.C` first (the `README.md` walks through it), then
`TK.H`, then this tour, with the `.C` file each chapter names open beside
it. Functions are named, not line numbers, so the tour stays true when
lines move.

## Contents

0. The C you will meet
1. The platform split, and why
2. Cells and colour roles
3. The event loop
4. How the menu table becomes a menu
5. A dialog is a small loop inside the big one
6. The file picker
7. A safe exit, on every way out
8. Screen sizes, and TK's own mouse pointer
9. How to test a TK program
10. Exercises
11. Glossary

---

## 0. The C you will meet

TK uses a few pieces of C that a first book on C may leave for later.
Here is each one, with an example from TK's own code and where it is.

**`typedef struct`: several values as one, with a name.** `TK.H` says
what a list in a window is:

```c
typedef struct { int n, cur, top, own_press, r, c, h, w; } TK_List;
```

`struct { ... }` puts eight `int`s together; `typedef ... TK_List` gives
that a name, so the code can say `TK_List list;` (HELLO.C) and then
`list.cur`, the item lit.

**`enum`: names for numbers.** HELLO names its commands:

```c
enum { CMD_OPEN = 1, CMD_EXIT, CMD_SIZE, CMD_MANUAL, CMD_ABOUT };
```

`CMD_OPEN` is 1, and each name after it is one more: `CMD_EXIT` is 2,
and so on. The code then says `cmd == CMD_EXIT`, not `cmd == 2`. `TK.H`
does the same for the keys (`TK_UP = 0x100, TK_DOWN, ...`) and for
`tk_list_key`'s answers (`enum { TK_USED = 1, TK_CHOSEN = 2 };`).

**Pointers, and `->`.** A pointer holds where a value is, not the value.
`tk_list_key(TK_List *l, int k)` (`TKDIALOG.C`) is given the address of
the program's list, so it can change the program's own `cur`:
`l->cur++` means "the `cur` of the list `l` points to, one more". HELLO
passes the address with `&`: `tk_list_key(&list, k)`.

**Pointers to functions.** A function has an address too, and a variable
can hold it. `TK_App`'s fields are such variables (`TK.H`):

```c
    void (*draw)(void);
    void (*command)(int cmd);
    int  (*key)(int k);
```

Read `void (*draw)(void)` as "`draw` is a pointer to a function that
takes nothing and returns nothing". HELLO fills them with its own
functions, `{ menus, key_row, draw, command, key }`, and TK calls them
without knowing their names: `tk_app->draw();` (`tk_paint` in
`TKMAIN.C`). A menu item's hook is the same idea, `int (*ticked)(int
cmd);`: a function TK calls to ask whether the item is ticked, or `NULL`
for none.

**`void *ctx`: a pointer to anything.** `tk_list_draw` asks a function
for each row's label, `const char *(*label)(int i, void *ctx)`, and
passes it the `ctx` the program gave, untouched. TK does not know what
it points to; the label function does, and turns it back into its own
type. The file picker's does (`pick_label` in `TKFILES.C`):

```c
    Picker *p = ctx;
```

HELLO needs nothing there, passes `NULL`, and says it does not use it:
`(void)ctx;`.

**`const char *const *`: a list of strings nobody changes.** A string in
C is a `char *`, a pointer to its first character. An array of strings is
then a pointer to `char *`s. `tk_pick` takes one
(`const char *const *items`): the first `const` says the characters are
not changed, the second that the pointers in the list are not changed
either. HELLO's manual is such a list:
`static const char *const manual[] = { "HELLO's manual", "", ... NULL };`.

**`static`, two meanings.** At the top of a file, `static int taken;`
(`TKMAIN.C`) makes a variable only that file can see: no other file can
change whether TK has the screen. Inside a function, `static` keeps a
variable from one call to the next: `static int at_exit;` in `tk_init`
is 0 the first time, and stays 1 after TK has registered `tk_done` with
`atexit`, so it is registered only once.

**`volatile sig_atomic_t`: a variable a signal handler may set.** The
crash handler (`crashed` in `TKMAIN.C`) begins:

```c
    static volatile sig_atomic_t busy;
```

A signal can arrive between any two instructions. `sig_atomic_t` is a
type the machine reads and writes in one step, so the handler never
sees half a value; `volatile` tells the compiler to read it from memory
each time, not from a copy it kept. `busy` stops the handler from
running twice if putting the screen back crashes too.

**Bits in a key.** `TK_ALT | 'X'` is Alt+X: `|` sets the bits of
`TK_ALT` (0x4000) in the number of the letter X. `TK_KBASE(k)`, which is
`((k) & 0x0FFF)`, keeps only the low bits: the key without Shift, Ctrl
and Alt.

---

## 1. The platform split, and why

**The problem.** A DOS program talks to DOS, the BIOS, the VGA card and
a mouse driver. None of these exist on Linux, where the tests run. If DOS
calls were spread through the code, nothing could be tested without a
real DOS machine.

**How.** All of TK's talk with the machine goes through a short list of
calls, all named `tk_plat_...`, declared at the end of `TK.H`: take and
give back the screen, show the cells, read a key, the clock, the colours,
character shapes, the lines, read a folder, open a file, run a program.
Each has a comment saying what it promises. Two files keep the promises:

```
                  TK.H  (the promises)
                 /                    \
          TKDOS.C                      host/TKHOST.C
   INT 10h, 16h, 21h, 33h              keys from a script
   VGA ports, DJGPP's library          a screen kept in memory
   real DOS folders                    drives = folders under a test root
```

`make` compiles `TKDOS.C` into `HELLO.EXE`. The tests compile
`host/TKHOST.C` instead. Every other file of TK, and every program built
on TK, is the same in both.

**Why this way.** It is the oldest way to make a program testable: put
the outside world behind a small interface, and give the tests a stand-in
for it. The cost is discipline. Anything that knows DOS goes into
`TKDOS.C`, even a small thing. For example, opening a file: on DOS a TK
path such as `D:\PROJ\MAIN.C` is the file's real name, so
`tk_plat_fopen` in `TKDOS.C` is C's `fopen`. On Linux there is no drive
D:, so `host/TKHOST.C` maps `D:\PROJ\MAIN.C` to a folder under the
test's scratch folder. DS did that mapping inside its `FS.C`, under
`#ifdef DS_TEST`; TK moves it into the platform, so `TKFILES.C` and
`TKINI.C` have no test code at all.

`TKDOS.C` cannot run on Linux as it is, but it is tested twice there.
`tests/run.sh` type-checks it against stand-ins for DJGPP's headers
(`tests/stubs/`), and `tests/DOSMOCK.C` runs it against a pretend DOS
(chapter 9).

## 2. Cells and colour roles

**The problem.** Drawing must be cheap, easy to reason about, and the
same on DOS and in the tests.

**How: cells.** In text mode the PC's video memory is already an array:
one 16-bit **cell** per character position, the character in the low
byte, its colour (its **attribute**) in the high byte. TK keeps its own
array of the same shape, `tk_cells`, `tk_rows` by `tk_cols`, and draws
only into that (`TKSCREEN.C`). The cell for row `r`, column `c` is
`tk_cells[r * tk_cols + c]`.

An attribute is a foreground colour plus 16 times a background colour:

```
 attribute 0x1E  =  0001 1110
                    bg 1 fg 14    yellow on blue: text in Borland blue
 cell = 'A' | 0x1E << 8 = 0x1E41
```

Every drawing call ends in `tk_put`, which writes one cell and does
nothing outside the screen. `tk_text`, `tk_hot`, `tk_fill`, `tk_box`,
`tk_border`, `tk_shadow` and `tk_window` are built on it. Then
`tk_show` hands the whole array to the platform, and `tk_plat_show`
(`TKDOS.C`) writes only the rows that changed since the last time. So
the drawing code can be simple (draw everything, every time) and the
screen is still fast.

**How: roles.** A program never writes a colour number. It writes a
role: `tk_attr[TK_A_MENU]`, `tk_attr[TK_A_DIALOG]`. Three roles,
`TK_A_MARK1` to `TK_A_MARK3`, are for a program's own marks in a window
(the kinds of value a file inspector shows, say): a test checks that in
every theme each is at least 3:1 on the window's background and plainly
unlike text and the others. The roles are DE's and
DS's, in their order, with `TK_` in front, so the same names mean the
same parts in all three. `tk_theme_set` fills `tk_attr` from one of three
rows of a table in `TKSCREEN.C`: Borland blue, a dark palette, a light
palette.

Inside DOSDev, the variable `DOSDEV_PALETTE` holds 96 hex digits, the
red, green and blue of each of the 16 colours. Theme 0, "Follow DOSDev",
gives the VGA those colours (`tk_plat_palette`) and picks the dark or the
light row by how bright colour 1, the window background, is. With no
`DOSDEV_PALETTE`, or one that is not exactly 96 hex digits, or one that
is the PC's own colours, theme 0 is Borland blue, and TK changes no
colours at all.

**Character shapes.** On a VGA a program can redraw up to 32 characters
with `tk_shapes`, for small pictures such as icons. TK keeps a copy, so
it can give them again after anything that puts the VGA's own shapes
back (50 lines, another program). There is a catch, which DS found: a
file's name may hold one of those characters, and would then look like a
picture. So while shapes are on, `tk_text` draws those characters as `.`
(`tk_safe`), and so does every dialog. Only `tk_put` draws them as they
are, which is what a program uses to draw its pictures.

## 3. The event loop

**The problem.** A program waits for a key or the mouse, acts on it, and
shows the result, until it is told to stop.

**How.** `tk_run` (`TKMAIN.C`) is that loop:

```c
int tk_run(void)
{
    running = 1;
    tk_paint();
    tk_show(0, 0, 0);
    while (tk_running()) {
        tk_handle(tk_key());
        if (tk_running() && !tk_pending()) {
            tk_paint();
            tk_show(0, 0, 0);
        }
    }
    return 0;
}
```

- `tk_key` waits for the next key or mouse event. Keys are plain `int`s:
  a character, a code such as `TK_F1`, and `TK_SHIFT`, `TK_CTRL` or
  `TK_ALT` added as bits (`TK_ALT | 'X'` is Alt+X). A mouse event is
  `TK_MOUSE`, with the details in `tk_mouse`.
- `tk_handle` gives the key to the menus first; then, if it is an F key
  or has Ctrl or Alt, to the menu item with that key; then to the
  program's `key` function; then, for any other key, to the menu item
  with it (chapter 4 says why).
- `tk_paint` draws everything into the cells from nothing: the bar, the
  desktop, the program (its `draw` function), the status row, the key
  row.

Two small rules matter.

**Draw only when no key is waiting.** If you hold Down, keys come faster
than a whole screen can be drawn. `tk_run` takes them all first and draws
once, so the light never runs on after you let go.

**Keys change data; drawing reads it.** HELLO's `key` changes
`list.cur`, a number, and draws nothing. The next `tk_paint` calls
`draw`, which reads `list.cur`. Because of this split, TK can draw the
program at any moment, under any menu or dialog, without the dialog
knowing anything about the program.

**The mouse.** The platform reports changes of the button: `TK_PRESS`,
`TK_RELEASE`, `TK_DRAG`, `TK_WHEEL`, and `TK_DOUBLE`. Both platforms send
every press through one function, `tk_mouse_press`, so the rule for a
double press is in one place: a second press on the same cell within 400
ms. Then it forgets the first, so a third press is single again.

**The key row.** `tk_key` turns a single press on an item of the key row
into that item's key. A press on "F1 Help" is F1. Only a single press:
the first press of a double one may just have closed a menu, and the
second is not meant as a key (chapter 5).

**Writing your own loop.** A program does not have to use `tk_run`.
These lines are exactly what `tk_run` does, so they do the same, and
they end when the program calls `tk_quit`:

```c
tk_paint();
tk_show(0, 0, 0);
while (tk_running()) {
    tk_handle(tk_key());
    if (tk_running() && !tk_pending()) {
        tk_paint();
        tk_show(0, 0, 0);
    }
}
```

A program can put its own work in the loop, before or after
`tk_handle`. The host tests run this loop by hand (`test_own_loop`) and
check that it gives every key and stops on Alt+X.

## 4. How the menu table becomes a menu

**The problem.** Every program needs a menu bar, and they all behave the
same: F10, Alt and a letter, the arrows, Enter, the mouse. Only the items
differ.

**How.** The program gives tables (`TK_Menu`, `TK_Item` in `TK.H`) and
`TKMENU.C` does the rest:

- `tk_menu_bar` draws row 0: each title with a space either side, and
  keeps where each one starts (`bar_x`) and how wide it is (`bar_w`), for
  the mouse.
- `build` makes the list of items as they are now: it leaves out an item
  whose `shown` hook says 0, and a line between items that would then be
  first, last, or next to another line.
- `menu_run` is one open menu. It works out the box's width from the
  longest label and key, draws the program (`tk_paint`), the bar with
  this title lit, the box, each item (a tick first if its `ticked` hook
  says 1), and waits for a key. Up and Down skip the lines; Left and
  Right open the next menu; Enter or an item's letter returns its
  command.
- `bar_run` is F10: the bar alone, the first title lit, until Enter,
  Down or a letter opens a menu.
- `tk_menu_key` is the door from the main loop. For F10, Alt and a
  title's letter, or a press on a title, it runs the menus and returns
  the command chosen, or 0 if none. For any other key it returns -1 and
  does nothing, so `tk_handle` knows to pass the key on.

The item's `key` field ties the menu to the keyboard. `tk_handle` looks
through every item that is shown; if its key is the one pressed, the
program's `command` gets that item's command. So a menu item and its key
always run the same code, and the key shown at the item's right is the
key that works.

When it looks matters. An F key, or a key with Ctrl or Alt (an
*accelerator*), is looked for among the items before the program's `key`
function sees it; any other key after. This was learnt from DX, the
first program on TK: its fields panel answered 1 for every key while it
had the keys, and so switched off F2 and Alt+X. Now no key function can
do that. Enter, Del and letters still go to the program first, so a list
can take Enter even when File > Open shows Enter as its key. A program
that wants an F key for itself in some state hides that item then, with
its `shown` hook.

**Menus made as they open (0.3).** A menu whose items change, such as
DS's Go menu (one item a drive) or its View menu ("On" or "Off" at an
item's right), gives a `build` function in place of a table. Each time
the menu opens, `build` in `TKMENU.C` asks `tk_menu_items` for the items,
and that calls the menu's own `build` when it has one:

```c
int tk_menu_items(const TK_Menu *menu, TK_Item *out)
```

A key never makes a menu: `item_key` (`TKMAIN.C`) looks keys up only
in the menus' `items` tables, so a built menu whose items have keys lists those items
in `items` too (DS's View has Ctrl+R there). The review of 0.3 found
that building DS's Go menu for every key cost 52 DOS calls a key press.
`build`'s labels must stay valid until it is called again, so a
program keeps them in static buffers. A system menu (DS's, its title the
character F0h) is left of File; `TK_App`'s `first_menu` says which menu
F10 lights first, so F10 still lights File.

**The mouse in a menu.** A press on a title opens that menu. Inside it,
pressing and letting go on an item chooses it, so you can also press on
the title, drag down, and let go. A press outside the menu closes it. A
press on the open menu's own title closes it too, but only a single
press: if the second press of a double one closed the menu again, a
double click on "File" would open and close it, and look as if nothing
happened.

## 5. A dialog is a small loop inside the big one

**The problem.** A program asks a question in the middle of its work and
wants the answer as a return value, like any other function.

**How.** Each dialog in `TKDIALOG.C` runs its own loop until it has an
answer. `box_run`, behind `tk_message` and `tk_ask`, is the pattern:

```
 work out the box's size once
 for (;;) {
     tk_paint();            draw the program, as the main loop would
     tk_frame(...);         draw the box over it
     ...the text and the buttons...
     tk_show(0, 0, 0);
     k = tk_plat_key();     wait
     Enter: return the lit button;  Esc: return -1
     Left, Right, Tab: move the light;  a hot letter or a press: return that button
 }
```

Because each dialog calls `tk_paint` first, it needs to know nothing
about what is under it. And because it is a function that returns, the
program's code reads in order:

```c
if (tk_ask("Delete", "Delete MAIN.C?", "~D~elete|Cancel", 1) == 0)
    ...delete it...
```

The last argument, 1, lights Cancel first, so Enter alone deletes
nothing. DS lights the button that does nothing wherever something would
be replaced or removed, and a program on TK should do the same.

Dialogs read keys with `tk_plat_key`, not `tk_key`, so a press on the
key row under a dialog is not turned into a key. If it were, a press on
HELLO's "Enter Size" under a message would answer the message.

**Single presses only.** Every dialog acts on `TK_PRESS` and does
nothing with `TK_DOUBLE`. This is a lesson from DS's final review. At
first DS's dialogs took both. A double click on Replace then did this:
the first press answered "ONE.TXT is already there", the box closed, the
next box ("TWO.TXT is already there") opened in the same place, and the
second press answered that one too, a question the user never read. The
mouse driver knows nothing about dialogs; only the program can tell that
the two presses belong to different questions. TK's test
`test_dialog_double` checks exactly this case.

A list goes one step further. `tk_list_key` opens a row on a double press
only if the press before was the list's own. `tk_mouse_presses` counts
every press anywhere, and the list keeps the count at its own last single
press (`own_press`). If that is one less than now, the first press was on
this list. If not, it was on something else, perhaps the button of a box
that has just closed over the list.

**Building your own.** The dialogs are made of public parts: `tk_frame`
(the box), `tk_button`, and `TK_Field` with `tk_field_draw` and
`tk_field_key` (a line to type). `tk_input` is a frame, a label, one
field and two buttons. Exercise 2 builds a dialog with two fields.

## 6. The file picker

`tk_pick_file` (`TKFILES.C`) is a dialog like the others, with one more
piece of state: the folder it shows. It is a box with three parts: the
folder's path, a `TK_List` of its entries, and Open and Cancel.

The list's first item is always `..`. Then come the folders, each with a
`\` after its name, then the files, in the order `tk_dir_read` gives:
folders first, then names compared without regard to capitals. When the
picker shows a folder, the first entry after `..` is lit.

What Enter (or a double press, or Open) does depends on the item:

- `..` goes up a folder (`pick_up`), and lights the folder it came from,
  so you can go back in with Enter.
- At a drive's root, `..` goes to the list of drives (`C:`, `D:` ...);
  a drive goes to its root.
- A folder goes in. If it can't be read, a message says so and the
  picker stays where it was (`pick_go` changes nothing until the new
  folder has been read).
- A file is the answer: its whole path goes in `out` and the picker
  returns 0. A path longer than TK takes (259 characters) is not
  returned: `tk_join` says it does not fit, and a message says so.

Hidden files are left out unless the last argument, `flags`, is
`TK_DIR_HIDDEN`; HELLO passes 0. Backspace is a shortcut for `..`, and
a letter lights the next item starting with it. If the start folder can't be read, the picker shows
its drive's root, and if that can't be read either, the drives.

On DOS, reading a drive with no disk in it would normally stop
everything with "Abort, Retry, Fail?". TK's critical-error handler
(chapter 7) makes the read just fail, so the picker can say "A:\ can't be
read." and carry on.

## 7. A safe exit, on every way out

**The problem.** TK changes the PC's state: the colours, the character
shapes, the number of lines, the mouse pointer, the cursor, the handler
DOS calls for a drive that isn't ready. Whatever way the program ends, or
when it runs another program, all of it must be put back. A program that
crashes and leaves the screen in blue with odd characters is not just
ugly: the user cannot read what DOS says next.

**How.** One function puts it all back, `restore_screen` in `TKMAIN.C`:

```c
static void restore_screen(void)
{
    tk_screen_done();
    tk_plat_done();
}
```

`tk_screen_done` puts back the shapes, then the colours TK found;
`tk_plat_done` DOS's own screen size, the cursor, DOS's text, the
critical-error handler and Ctrl+C.

| Way out | Where | What runs |
| --- | --- | --- |
| `tk_done` | `TKMAIN.C` | `restore_screen`, and the signal handlers as they were |
| Out of memory | `out_of_memory` | `restore_screen` once, "Out of memory.", `exit(3)` |
| A crash: SIGSEGV, SIGFPE, SIGABRT, SIGILL | `crashed` | `restore_screen` once, then the signal again |
| Running a program | `tk_exec`, `tk_plat_run` | the shapes, then `leave_screen`; `come_back` and `tk_screen_again` after |
| Ctrl+C | `tk_init`, `tk_plat_init` | nothing: it is a key, not a way out |
| Ctrl+Break | `tk_init`, `tk_plat_init` | nothing at all: not a way out, and not a key |
| `exit()`, or a return from `main`, without `tk_done` | `atexit` | `tk_done` |

The crash handler:

```c
static void crashed(int sig)
{
    static volatile sig_atomic_t busy;
    signal(sig, SIG_DFL);
    if (!busy && taken) {
        busy = 1;
        restore_screen();
    }
    raise(sig);
}
```

It sets the signal back to what it does by default, puts the screen back
(once: if putting it back crashes too, `busy` stops a loop), and raises
the same signal again. So DJGPP still prints its usual report of what
happened, now on a normal screen.

`tk_plat_done` frees nothing, because it also runs after a crash, when
the heap may be damaged. (DS's `plat_done` freed its copy of the screen;
its own tour listed that as a rough edge.)

**Ctrl+C is a key; Ctrl+Break does nothing.** In C on DOS, Ctrl+C
normally raises SIGINT, which ends the program. DS uses Ctrl+C as Copy,
and a TK program may too. So `tk_plat_init` tells DJGPP not to turn
Ctrl+C into a signal (`__djgpp_set_ctrl_c(0)`), and Ctrl+C reaches the
program as `TK_CTRL | 'C'`.

Ctrl+Break is not covered by that call. DJGPP's `<sys/exceptn.h>` keeps
it apart: in `__djgpp_hwint_flags`, the flag 1 turns off Ctrl+C's
signal, and the flag 2 makes Ctrl+Break only counted. `__djgpp_set_ctrl_c`
sets only the flag 1 (its code in DJGPP's library does no more), so DJGPP still
raises SIGINT for Ctrl+Break. That is why `tk_init` ignores SIGINT as
well. The BIOS also puts a key word of 0000h in its buffer for
Ctrl+Break, which `translate` in `TKDOS.C` turns into `TK_NONE`, and
`tk_plat_key` passes over it. So Ctrl+Break neither stops the program
nor reaches it as a key. The pretend DOS checks the 0000h part; the
SIGINT part comes from DJGPP's header and library, and has not been
tried on a real DOS. Both settings are put back by `tk_done`.

**Ending without `tk_done`.** If a program calls `exit()`, or returns
from `main`, while TK has the screen, `tk_done` still runs: `tk_init`
registers it with `atexit`, the C library's list of functions to call
when the program ends. `tk_done` does nothing if the screen was given
back already, so a program that calls it itself is not hurt.

**The critical-error handler.** When a drive isn't ready, DOS calls
interrupt 24h, whose usual handler asks "Abort, Retry, Fail?" over the
program's screen. While TK has the screen, a handler of its own answers
"Fail", so the call that met the error just fails. It is 16 bytes of
real-mode code, copied into DOS memory by `crit_install` (`TKDOS.C`),
because DOS calls it in real mode. It is taken out while another program
runs, so that program sees DOS's usual question, and put back after.

**Two ways out (0.4).** DOSDev starts a program from its menu with
`DOSDEV_BACK=1`, and after it ends, `IF ERRORLEVEL 100 IF NOT ERRORLEVEL
101 EXIT` closes the DOS session when the exit code is exactly 100. So a program needs two exits
then: back to DOSDev, or to the DOS prompt. TK makes it hard to get half
right. `TK_EXIT_ITEMS(cmd)` is three menu items at once: "Exit to DOSDev"
on Alt+X and "Exit to DOS", each shown only when `tk_host_back()` is 1,
and the plain "Exit" on Alt+X, shown only when it is 0. All three carry
the program's own command; the "Exit to DOS" one has a bit added,
`TK_EXIT_DOS`, which `tk_item_cmd` notes and takes off before the
program's `command` sees it. So the program has one place that leaves
(saving what it must, then `tk_quit`), and `tk_exit_code` turns the
choice into 100 or 0 for `main` to return. With 0 after an Exit to DOS,
it also writes, once, "This is a DOS prompt: type EXIT to go back to
DOSDev." (`tk_plat_say`: `printf` on DOS; the stand-in keeps the line in
`t_said` for the tests). `give_command` forgets an
"Exit to DOS" the program declined (it is still running after the
command). And `tk_exec` empties `DOSDEV_BACK` while it runs another
program, and puts it back after: DS starts DX, and DX was not started by
DOSDev's menu, so DX shows the one Exit.

**Running another program.** `tk_exec` puts the VGA's own shapes back,
then `tk_plat_run` gives the screen to DOS (`leave_screen`: DOS's
handler, DOS's own screen size, colours, cursor and screen), runs the
program with `system`, and takes the screen back (`come_back`: DOS's size
again if the program left another mode or size, then `take_screen`: the
program's own size, its colours, the mouse and the handler). Then
`tk_screen_again` makes the cells again at the screen's size and gives
the program's shapes again. Chapter 8 says more about sizes.

## 8. Screen sizes, and TK's own mouse pointer

**Sizes.** A text screen's size is counted in characters. A VGA shows 80
columns in 400 scan lines: with its 8 by 16 font that is 25 rows, with
the 8 by 8 font 50 (43 in 350 lines). A card with a VESA BIOS may have
text modes of its own: 108h is 80 by 60, and 109h to 10Ch are 132
columns by 25, 43, 50 and 60. `tk_sizes` lists what this display has (on
DOSBox-X's S3, which DOSDev uses, all eight), and `tk_set_size(cols,
rows)` changes to one. A program can also offer the choice in two lines,
as HELLO does:

```c
static const TK_Item view_menu[] = { { "Screen ~s~ize...", "", 0, CMD_SIZE }, TK_MENU_END };
```

and, in its `command`, `tk_pick_size();`, a ready-made list of the sizes
with the one now marked.

The code that changes the size is DE 0.8.1's, in `TKDOS.C`: `find_sizes`
asks the VGA and the VESA BIOS; `size_own` sets the program's size;
`size_back` puts DOS's back. Every way out calls `size_back` (through
`give_screen`), and so does `leave_screen` before another program;
`take_screen` calls `size_own` after it. A size change can fail: the card
may refuse a mode it listed. Then `size_back` leaves DOS's own size, and
`tk_set_size` makes TK's cells again at whatever size the screen has
now, failed or not:

```c
    r = tk_plat_set_size(cols, rows);
    tk_screen_again();
```

DE 0.8's review found the bug this prevents: after a failed change, DE's
cells stayed at the size it had asked for, and it drew a screen of the
wrong size. Everything TK draws is laid out from `tk_rows` and
`tk_cols`, and the tests draw every dialog at 80x25, 80x60, 132x43 and
132x60 and check each is whole and centred (`test_layout`).

**The size DOSDev chose (0.3).** DOSDev 0.19 lets the user choose a
default size for its DOS sessions, and says so in an environment
variable, `DOSDEV_SCREEN=132x50`. `tk_size_default` reads it. It is
strict: digits, an `x`, digits, nothing else, at most four digits each,
and the size must be one `tk_sizes` lists. Anything else is ignored
without a word, because a program cannot tell a user what is wrong with
a setting they did not type. A program follows one rule at its start:
its own saved size wins; else DOSDev's; else DOS's own. `tk_pick_size`
puts that default first in its list; choosing it calls
`tk_set_size(0, 0)` (DOS's own) or DOSDev's size, and returns
`TK_SIZE_DEFAULT`, so the program can forget the size it saved and
follow DOSDev again.

**The pointer.** The mouse driver draws its own text pointer only in the
BIOS's text modes. In a VESA text mode it draws nothing, so at 80x60 or
132 columns the pointer vanishes, though presses still land. So TK draws
its own, in every size, and the driver's stays hidden. It looks as the
driver's does, the cell's colours swapped (`TKSCREEN.C`):

```c
static unsigned short pointer_look(unsigned short cell)
{
    return (unsigned short)((cell & 0x77FF) ^ 0x7700);
}
```

`& 0x77FF` keeps the character and clears the two "bright" bits of the
colours; `^ 0x7700` then flips the colours' other bits, so light grey on
black becomes black on light grey, and blue becomes brown.

The pointer is never in `tk_cells`. `tk_show` puts it on the copy that
goes to the screen and takes it off again; so the program's drawing is
never spoiled by it. When the mouse moves and no key is pressed, nothing
needs drawing again: `mouse_poll` (`TKDOS.C`, called by `tk_plat_key`
and by `tk_plat_peek`) sees the move and calls `tk_pointer`, which writes just two cells straight to the screen
(`tk_plat_cell`), the one it leaves as the program drew it, and the one
it reaches:

```c
    if (*row != prow || *col != pcol) {
        prow = *row;                   /* it moved: TK's pointer follows, two cells written */
        pcol = *col;
        tk_pointer(*row, *col);
    }
```

When the screen is made again (a new size, after a program),
`tk_pointer_lost` forgets where it was, and no pointer is drawn until the
mouse says where it is. On the way out, DOS's screen goes back over it.

**Giving the display to the program.** A program that shows a picture
in a graphics mode (DX's picture view does) needs the display for a
while, and TK must not draw on it meanwhile. `tk_screen_give` leaves the
display as `tk_exec` leaves it for another program, DOS's own text mode;
the program then sets any mode it likes. Until `tk_screen_take`, TK's
`tk_show` shows nothing and no pointer is drawn, but `tk_key` still
gives keys, so the program can wait for one. `tk_screen_take` takes the
display back from whatever mode it is in, as after another program, and
draws everything. If the program crashes in between, `give_screen` in
`TKDOS.C` sees that the screen is not in DOS's mode and sets it again:

```c
    if (_farpeekb(_dos_ds, BIOS_MODE) != mode || ScreenRows() != dos_rows || ScreenCols() != dos_cols)
        changed = 1;
```

## 9. How to test a TK program

**The stand-in platform.** `host/TKHOST.C` keeps every promise of the
`tk_plat_` calls, Linux's way:

- **Keys** come from a queue the test fills with `t_keys`. When the queue
  runs out, it answers Esc, to close whatever is open; after 2,000 of
  those it stops the run, so a dialog that never closes cannot hang the
  tests.
- **The screen** is kept: `tk_plat_show` copies the cells into
  `t_screen`, which the test reads.
- **The clock** moves on 50 ms each time it is read, and `t_wait` moves
  it further, so a test can make two presses a double press or not.
- **Drives are folders**: with `t_root` set to a scratch folder,
  `D:\PROJ` is `<root>/D/PROJ`.
- **The mouse moves** with `t_move(row, col)`: no event for the program,
  but TK's pointer follows, and the cells it writes are counted
  (`t_cell_writes`).
- **Sizes**: the stand-in offers the eight sizes of DOSBox-X's S3;
  `t_size_fail` makes the next change fail, leaving DOS's 80 x 25, as on
  DOS.
- **Programs don't run**: `tk_plat_run` records the command, its flags,
  and whether the shapes were still on.
- **What was put back** can be reported through a pipe, a letter each:
  S for the shapes, P for the colours, D for the screen. That is how a
  test sees what a crashed child process did.

**A script.** Characters are typed as they are, `\n` is Enter, `<Name>`
is a key by name (`<Down>`, `<F10>`, `<Alt-X>`), `<<` is `<`. `<Snap>`
keeps the screen as it is at that moment, so a test can look at a dialog
before the next key closes it. `t_mouse(TK_PRESS, row, col)` queues a
press.

**Reading the screen.** `t_row(r)` is row `r` as text; `t_has`,
`t_find` and `t_col` search it; `t_char` and `t_attr` read one cell's
character and colour; `t_snap_has` searches the snapped screen.

A test of HELLO, from `tests/HELLOT.C`:

```c
    t_reset();
    hello_in("D/PROJ", "<Down>\n<Snap>\n<Alt-X>");
    CHECK(t_snap_has(" Size ") && t_snap_has("MAIN.C is 9,214 bytes."), "Down, Enter: MAIN.C's size, in a message");
```

Down, Enter (the message opens), Snap, Enter (it closes), Alt+X. Then the
check reads the snapped screen. `hello_in` changes to a folder of the
test tree and calls HELLO's `main`, which the test build renames
`hello_main` with `-Dmain=hello_main`, so HELLO's own file needs no test
code.

**The pretend DOS.** `tests/DOSMOCK.C` links the real `TKDOS.C` with
stand-ins for DJGPP's library and the BIOS. Each stand-in that changes
the machine writes a word in a log: `crit+` and `crit-` for the
critical-error handler, `shape`, `dac` (a colour register), `mode`,
`mouse-`, `run`. A test then checks the order, for example that `crit-`
comes before `run` and `crit+` after it. This cannot show that a real
BIOS does what `TKDOS.C` expects; it does show that `TKDOS.C` asks for
the right things in the right order.

**In real DOS.** `make dos-test` (`tests/dos/dostest.sh`) runs HELLO in
DOSBox-X itself, on a virtual display. The keys come from DOSBox-X's
`AUTOTYPE`, typed while HELLO runs. Each of the three runs is a
DOSBox-X of its own, whose batch file starts HELLO and then writes the
exit code (`IF ERRORLEVEL 100 ...`) and the screen's size (a small
program, `SCRSIZE`) into a file the script then checks. A run that never
ends (DOSBox-X stopped part way) is tried again, up to five
times. It is slow (about four minutes) and needs DOSBox-X, so it is not
part of `make test`.

**Adding a test.** Write the check first, run `make test`, and see it
fail for the right reason; then change the code. Use `t_reset` (TK's
tests use `fresh`, which calls it) before each run, so counts and hooks
from the last test don't leak in. Check what the screen says, and its
colours where colour is the point.

## 10. Exercises

Each one changes `examples/HELLO.C`. Run `make test` after each; HELLO's
tests should still pass, and you can add a test for what you added.

### 10.1 Add a menu item

Add File > Read again, on Ctrl+R, which reads the folder again.

1. Add a command: `enum { CMD_OPEN = 1, CMD_EXIT, CMD_SIZE, CMD_MANUAL, CMD_ABOUT, CMD_READ };`
2. Add the item to `file_menu`, before the line:
   `{ "~R~ead again", "Ctrl+R", TK_CTRL | 'R', CMD_READ },`
3. In `command`: `if (cmd == CMD_READ) read_folder();`

That is all. The item is in the menu, R chooses it there, and Ctrl+R
works anywhere, because the item says so. `read_folder` already lets the
old list go before reading a new one. A test:

```c
    t_reset();
    hello_in("D/PROJ", "<Alt-F><Snap><Esc><Alt-X>");
    CHECK(t_snap_has("Read again") && t_snap_has("Ctrl+R"), "File has Read again, Ctrl+R");
```

### 10.2 Add a dialog with two lines to type

A dialog TK does not have: a name and a size, with Tab to move between
them. It is built from `tk_frame`, `TK_Field` and `tk_button`, in the
same loop as every dialog:

```c
/* A box with two lines to type, a name and a size. Tab moves between
 * them. Returns 0 for Enter, -1 for Esc. */
static int ask_two(char *name, int nmax, char *size, int smax)
{
    TK_Field f[2] = { { name, nmax }, { size, smax } };
    int h = 10, w = 50, r = (tk_rows - h) / 2, c = (tk_cols - w) / 2, at = 0, k, x0, x1;
    for (;;) {
        tk_paint();                              /* the program beneath */
        tk_frame(r, c, h, w, "New file");
        tk_text(r + 2, c + 3, "Name:", tk_attr[TK_A_DIALOG], -1);
        tk_text(r + 4, c + 3, "Size:", tk_attr[TK_A_DIALOG], -1);
        x0 = tk_field_draw(&f[0], r + 2, c + 10, w - 13);
        x1 = tk_field_draw(&f[1], r + 4, c + 10, w - 13);
        tk_button(r + 7, c + w / 2 - 4, "  OK  ", 1);
        tk_show(at ? r + 4 : r + 2, at ? x1 : x0, 1);   /* the cursor in the field in use */
        k = tk_plat_key();
        if (k == TK_ENTER)
            return 0;
        if (k == TK_ESC)
            return -1;
        if (k == TK_TAB || k == (TK_SHIFT | TK_TAB))
            at = !at;
        else if (k == TK_MOUSE) {                /* a press on a field: that one */
            if (tk_field_key(&f[0], k))
                at = 0;
            else if (tk_field_key(&f[1], k))
                at = 1;
        } else
            tk_field_key(&f[at], k);
    }
}
```

`TK_Field f = { buf, max }` leaves the rest of the fields 0, which is how
a field starts: what it holds is lit, and the first character typed
replaces it. `tk_field_draw` returns the column of the field's cursor,
which `tk_show` puts on the screen. `tk_field_key` returns 0 for a key it
does not use, such as a press somewhere else, which is how the mouse
picks a field here.

To try it, add a File item that calls it, and show what was typed with
`tk_message`. Then add an OK button that answers a press: compare
`tk_mouse.row` and `tk_mouse.col` with where `tk_button` drew it, as
`tk_input` does in `TKDIALOG.C`.

### 10.3 Add a second window

Show two windows side by side: the files on the left, and on the right,
say, the same list again (later: a folder's subfolders). Tab moves the
focus between them.

1. A second list and a focus: `static TK_List right; static int focus;`
   (0 the left window, 1 the right).
2. In `draw`, two windows half as wide. `tk_window`'s and
   `tk_list_draw`'s last argument says which has the focus: a double
   frame, and the brighter light.

   ```c
   int w = tk_cols / 2;
   tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, w, folder, focus == 0);
   tk_list_draw(&list, TK_DESK_TOP + 1, 1, TK_DESK_ROWS - 2, w - 2, file_name, NULL, focus == 0);
   tk_window(TK_DESK_TOP, w, TK_DESK_ROWS, tk_cols - w, "Again", focus == 1);
   tk_list_draw(&right, TK_DESK_TOP + 1, w + 1, TK_DESK_ROWS - 2, tk_cols - w - 2, file_name, NULL, focus == 1);
   ```

3. In `key`: Tab changes the focus. A mouse event gives the focus to the
   window it falls in. Then the key goes to the list with the focus:

   ```c
   static int key(int k)
   {
       TK_List *l;
       int used;
       if (k == TK_TAB) {
           focus = !focus;
           return 1;
       }
       if (k == TK_MOUSE)
           focus = tk_mouse.col >= tk_cols / 2;
       l = focus ? &right : &list;
       used = tk_list_key(l, k);
       if (used == TK_CHOSEN)
           show_size(files[l->cur].name, files[l->cur].size);
       return used != 0;
   }
   ```

4. Set `right.n = list.n` after `read_folder`.

Which list's file does Enter show? The one with the focus. Write a test
that presses Tab, Down and Enter, and checks the message.

## 11. Glossary

**Accelerator.** A menu item's key that is an F key or has Ctrl or Alt.
TK looks for it before the program's key function sees the key.

**atexit.** A C library call that adds a function to the list called
when the program ends by `exit` or by returning from `main`. `tk_init`
adds `tk_done`.

**Attribute.** The colour byte of a text cell: foreground + 16 ×
background.

**BIOS.** The PC's built-in software. Programs call it through
interrupts: 10h for the screen, 16h for the keyboard.

**Callback.** A function given to another function, to be called later.
`tk_list_draw` calls the label function once for each row; `tk_plat_dir`
calls its `each` function once for each entry.

**Cell.** One character position of the text screen: a character and its
attribute, in 16 bits.

**Code page 437.** The PC's own set of 256 characters, with box lines and
blocks at B0h-DFh. TK draws its frames with it.

**Command.** A number a program gives each menu item. TK calls the
program's `command` function with it.

**const.** Says a value is not changed through this name. In
`const char *const *items`, neither the characters nor the pointers to
them are.

**Critical error.** DOS's name for a device error, such as a drive with
no disk. DOS calls interrupt 24h to ask what to do.

**DAC.** The VGA's colour registers: the red, green and blue that each of
the 16 text colours shows.

**DJGPP.** GCC and a C library for DOS. Its programs are 32-bit and run
in protected mode.

**Double press.** A second press of the mouse button on the same cell
within 400 ms of the first.

**enum.** A list of named integer constants: `enum { TK_USED = 1,
TK_CHOSEN = 2 };`.

**Focus.** The part of the screen that gets the keys. A window with the
focus has a double frame.

**Font height.** How many rows of dots each character has: 16 at 25
rows on a VGA, 8 at 43, 50 and 60 rows.

**Function pointer.** A variable holding the address of a function,
which can be called through it: `TK_App`'s `draw`, `command` and `key`.

**Hot letter.** The letter of a label that chooses it, written between
`~` signs: `"~O~pen"`.

**Interrupt.** A numbered entry into the BIOS or DOS (INT 10h, INT 21h),
called with registers set up.

**Platform.** The part of TK that talks to the machine: `TKDOS.C` on DOS,
`host/TKHOST.C` in the tests.

**Pointer.** A variable holding the address of another. `TK_List *l`
points at a list; `l->cur` is that list's `cur`; `&list` is the address
of `list`.

**Real mode, protected mode.** Two modes of the 386. DOS and the BIOS run
in real mode; DJGPP programs run in protected mode and visit real mode
for each BIOS call.

**Role.** A named use of a colour, such as `TK_A_MENU`. A theme says
which attribute each role has.

**Sanitizer.** A compiler option that adds checks to a program, so it
stops at the first memory error or undefined behaviour and says where.

**sig_atomic_t, volatile.** A type a signal handler can set safely, and
a word telling the compiler to read the variable from memory each time.
`crashed` keeps `busy` so.

**Signal.** A message to a running C program, such as SIGSEGV (a bad
memory access) or SIGINT (Ctrl+C). A handler function can catch it.

**Stand-in.** Code that keeps the same promises as the real thing, in
another way, for tests: `host/TKHOST.C` stands in for `TKDOS.C`.

**static.** On a variable or function at the top of a file: only that
file sees it. On a variable inside a function: it keeps its value from
one call to the next.

**struct, typedef.** `struct` puts several values together; `typedef`
gives a type a name: `typedef struct { ... } TK_List;`.

**Text mode.** A display mode where the screen is a grid of cells, drawn
by the video card from a font. Mode 3 is 80 × 25 in colour.

**Theme.** A set of colours for the roles: Borland blue, Midnight,
Paper, Solar, or "Follow DOSDev".

**VESA.** A standard for the BIOS of a video card beyond the VGA. Its
text modes 108h to 10Ch give 80 x 60 and 132 columns.

**void \*.** A pointer to anything. It is passed along untouched and
turned back into its own type where it is used, as `pick_label` does
with its `ctx`.
