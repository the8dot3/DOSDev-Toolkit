# TKG: the Toolkit for graphics screens

TKG gives a DOS program in a graphics mode what TK gives one in text
mode: a menu bar, a key row, dialogs (a message, a question, a line to
type, a list, a file picker), the mouse with its pointer, and DOSDev's
colour themes. It is for programs that work on pictures: a paint
program, a map editor, a viewer, the tools of a game.

It is new in TK 0.5. `TKG.H` says what every call does. This file is
the guide: how to use it, then how it works inside.

## Contents

1. What a program needs
2. Building
3. The example, walked through
4. The frame buffer: draw, then show
5. Two screens
6. Colours by role
7. Text
8. The mouse
9. Menus, keys and the key row
10. Dialogs
11. Inside: the DOS side
12. Testing on Linux
13. What has been tried, and what has not
14. Exercises

## 1. What a program needs

| File | Holds |
| --- | --- |
| `TKG.H` | Everything a program needs, with a comment on every call |
| `TKG.C` | All that is the same on every machine: drawing, the pointer, menus, dialogs, the main loop |
| `TKGDOS.C` | The only file that knows DOS: the video card, the keyboard, the mouse driver, the BIOS's character shapes |
| `TK.H` (one folder up) | The key codes and the menu tables, which TKG shares with TK |

Copy those four into a program's folder and compile the two `.C` files
in with the program's own. There is no library to link, and none of
TK's own `.C` files is needed. In this repository they are in a folder
of their own, `tkg/`, so that `TK*.C` still means the text toolkit.

Two more are for testing on Linux (section 12): `host/TKGHOST.C` and
`host/TKGHOST.H`.

## 2. Building

On Linux, from the repository's top folder, with DJGPP's cross compiler
on the `PATH`:

```
make            # build/HELLO.EXE and build/HELLOG.EXE
make test       # all the tests, TKG's among them
```

In DOS with DJGPP, `BUILD` does the same. For a program of your own,
with the four files beside it:

```
gcc -Wall -O2 -g -o PROG.EXE -x c PROG.C TKG.C TKGDOS.C
```

`-x c` is there because GCC takes a file ending in `.C` for C++.

In a DOSDev project made from the "Graphics" template, copy the four
files in and take `GFX.C` and `GFX.H` out if the program doesn't use
them: the project's Makefile compiles every `.C` file it finds.

## 3. The example, walked through

`examples/HELLOG.C` is a picture of 32 by 24 big squares that you draw
on with the mouse, with one of each kind of dialog. It is about 160
lines. Its parts are the parts of every TKG program.

**The tables.** Menus and the key row are tables, exactly as in TK:

```c
static const TK_Item view_items[] = {
    { "~I~nk...", "I", 'I', CMD_INK, NULL, NULL },
    { "~G~rid", "G", 'G', CMD_GRID, grid_ticked, NULL },
    { "~S~creen size", "M", 'M', CMD_SIZE, NULL, NULL },
    TK_MENU_END
};
```

Each item is its label (the letter between `~` marks is the hot
letter), the text shown for its key, the key itself, the command
number the program gets, a function that says whether it is ticked,
and one that says whether it is shown at all.

**draw.** TKG calls it whenever the screen must be drawn. It asks where
its own area is and draws there:

```c
static void draw(void)
{
    int x, y, cell, r, c;
    place(&x, &y, &cell);
    tkg_panel(x - 4, y - 4, cell * COLS + 8, cell * ROWS + 8, NULL, 1);
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            tkg_fill(x + c * cell, y + r * cell, cell - grid,
                     cell - grid, tkg_theme(picture[r][c]));
    ...
}
```

`draw` must not change anything and must work at any time: while a
dialog is open, TKG calls it again and again to draw what is under the
dialog (section 10).

**command.** One `switch` on the command number. Dialogs are plain
calls that return an answer:

```c
case CMD_NEW:
    if (tkg_ask("New", "Clear the picture?", "~C~lear|Cancel", 1) == 0)
        memset(picture, 0, sizeof picture);
    break;
```

**key.** Every key that is not a menu's comes here, and so does the
mouse, as the key `TK_MOUSE`:

```c
if (k != TK_MOUSE || (tkg_mouse.event != TK_PRESS
                      && tkg_mouse.event != TK_DRAG))
    return 0;
```

It returns 1 when it used the key, 0 when not.

**main.** Always the same five lines:

```c
static const TKG_App app = { menus, keys, draw, command, key, NULL };
if (tkg_init(&app, 0) != 0) {
    printf("HELLOG: %s\n", tkg_error());
    return 1;
}
tkg_run();
tkg_done();
return tkg_exit_code();
```

`tkg_init` can fail (a display with no graphics at all). The screen is
then still text, and `tkg_error` gives a sentence to print.

## 4. The frame buffer: draw, then show

A TKG program never writes to the screen. It writes to `tkg_pixels`,
an array in its own memory with one number for each pixel:

```
tkg_pixels[y * tkg_w + x] = 0x00RRGGBB
```

Two hex digits each for red, green and blue: `0xFF0000` is red,
`0xFFFF00` yellow, `0x808080` a middle grey. `tkg_show` then copies
the array to the video card.

Why not draw on the screen itself? Three reasons.

- **No flicker.** The screen changes from one finished picture to the
  next. You never see a menu half drawn.
- **One format.** Video cards keep pixels in different ways (section
  11). The program sees only `0x00RRGGBB`; the copy does the
  converting, in one place.
- **Reading is cheap.** A paint program asks "what colour is here?"
  all the time (a flood fill does little else). Reading the program's
  own memory is fast. Reading a video card's memory is slow.

The cost is memory (640 x 480 x 4 bytes is 1.2 megabytes, nothing for
a 32-bit DOS program) and the copy, which a 486 can feel. `tkg_run`
copies only when something happened, not sixty times a second.

You may write into `tkg_pixels` yourself. TKG's own drawing calls
(`tkg_fill`, `tkg_pixel`, `tkg_text` ...) are safer because they cut at
the screen's edges: a rectangle half off the screen draws its visible
half and writes nothing outside the array (rule G1 in `TKG.C`).

## 5. Two screens

| | Big | Small |
| --- | --- | --- |
| Size | 640 x 480 | 320 x 200 |
| Colours | true colour (VESA) | 256 (plain VGA) |
| A character | 8 x 16 | 8 x 8 |
| `tkg_bar` | 24 | 12 |
| Columns of text | 80 | 40 |

`tkg_init(&app, 0)` asks for the big screen and takes the small one if
the display has no true colour. `tkg_init(&app, 1)` asks for the small
one. `tkg_set_size` changes between them while running.

A program should not have 640 or 480 written in it. It asks:
`tkg_client` gives the area between the menu bar and the key row, and
`tkg_cw`, `tkg_ch` and `tkg_bar` give the sizes of a character and a
bar. HELLOG's `place` works out its square size from those, and so
fits both screens with the same code.

On the small screen the 16 million possible colours are shown with
256: a cube of 6 x 6 x 6 colours plus 40 greys, each pixel as the
nearest of them. Theme colours come out close; a photograph would look
coarse. The picture in `tkg_pixels` is not changed by this. Only what
is shown is.

Pixels on the small screen are not square (a 320 x 200 picture fills a
4:3 monitor, so each pixel is a fifth taller than wide). TKG does not
correct for it. A program that draws circles there must.

## 6. Colours by role

A program asks for a colour by what it is for, not by its number:

```c
tkg_fill(x, y, w, h, tkg_colour(TKG_BOX));
tkg_text(x, y, "Name", tkg_colour(TKG_BOX_TEXT));
```

The roles are listed in `TKG.H`: the desk, the bars, a hot letter, the
lit item, a box, a frame, a field to type in, the focus edge, dimmed
text. Behind them are sixteen theme colours. Started from DOSDev, they
are the theme chosen there (DOSDev hands them over in the environment
variable `DOSDEV_PALETTE`); started any other way, they are the blue
theme. `tkg_theme(n)` gives one of the sixteen as it is, for a program
that wants the classic 16 colours themselves, as HELLOG does for its
ink.

`tkg_blend(a, b, weight)` gives a colour between two: weight 0 is `a`,
8 is `b`. TKG's shadows are the pixels underneath blended toward
black.

## 7. Text

The character shapes are the video BIOS's own, the ones DOS text mode
uses, so text in a TKG program looks like the rest of DOS, and the box
and line characters of code page 437 are all there. TKG copies them
out of the BIOS once, when the screen opens.

`tkg_text` draws only the dots of each letter, not a background, so
text can go over anything. `tkg_text_fit` cuts a text that is too wide
and ends it with two dots. `tkg_text_w` says how wide a text will be,
for centring.

## 8. The mouse

DOS's mouse driver can draw a pointer in the old modes but not in
VESA's. TKG draws its own arrow in both, so it looks the same.

The arrow is not part of your picture. `tkg_show` draws it into the
frame buffer, copies those rows to the card, and takes it out again
(rule G2). A program that reads `tkg_pixels` never finds a piece of
arrow there. When only the pointer moved, only the rows it left and
the rows it entered are copied, which is why moving the mouse is
smooth even where a full copy is slow.

The mouse arrives as a key: `tkg_key` returns `TK_MOUSE`, and
`tkg_mouse` says what happened.

| `tkg_mouse.event` | Means |
| --- | --- |
| `TK_PRESS` | a button went down |
| `TK_DOUBLE` | it went down a second time, soon, at the same place |
| `TK_RELEASE` | it came up |
| `TK_DRAG` | the mouse moved with a button held |
| `TK_WHEEL` | the wheel turned (`tkg_mouse.wheel` is 1 or -1) |

`tkg_mouse.button` is 1 for the left button, 2 for the right.
`tkg_in(x, y, w, h)` asks whether the pointer is in a rectangle.

A quick click is not lost. On a slow machine a button can go down and
up between two of TKG's looks at the mouse; the driver counts presses,
and TKG asks for the count as well as the state (section 11).

Without a mouse driver, a TKG program works by keys alone and shows no
pointer.

## 9. Menus, keys and the key row

All three are TK's, table for table, so `TOUR.md` in the top folder
applies. In short:

- F10 or a press on the bar opens the menus; Alt and a title's hot
  letter opens that one; arrows move; Enter or the hot letter chooses;
  Esc closes.
- An item's own key (`F2`, `Alt+X`, a letter) works without opening a
  menu. A plain letter works in either case: an item whose key is
  `'G'` answers `g` too.
- The key row at the bottom shows the keys worth knowing, and each is
  a button for the mouse. `tkg_status` puts a short text at its right
  end.
- `TKG_EXIT_ITEMS(cmd)` at the end of the File menu gives "Exit" when
  the program was started from a DOS prompt, and "Exit to DOSDev" and
  "Exit to DOS" when it was started from DOSDev's menu. `main` returns
  `tkg_exit_code()`, which is what tells DOSDev which was chosen.

## 10. Dialogs

```c
tkg_message("About", "Two lines\nof text.");
n = tkg_ask("Close", "Save the picture first?",
            "~S~ave|~D~iscard|Cancel", 0);        /* 0, 1, 2 or -1 */
r = tkg_input("Size", "Width in pixels:", buf, sizeof buf);
n = tkg_pick("Ink", names, 16, current);          /* an item, or -1 */
r = tkg_pick_file("Open", NULL, "BMP;PCX", path, 0);
```

Each is a call that returns when the user has answered. Inside, each
is a small loop of its own: draw, wait for a key, act, until answered.

A dialog saves no background. Each time round its loop it has the
whole screen drawn again, the program's `draw` included, and then
draws itself on top (rule G3). That is less work to get right than
saving and restoring the pixels under the box, and it is why `draw`
must be able to run at any time.

**A dialog of your own** follows the same rule with `tkg_dialog`,
which does the first half for you: it draws the whole screen afresh,
then a box of the size you ask for in the middle, and tells you where
the box is.

```c
for (;;) {
    tkg_dialog(w, h, "Colour", &x, &y);
    /* draw what goes in the box, at x, y */
    tkg_show();
    k = tkg_key();
    if (k == TK_ESC) return -1;
    if (k == TK_ENTER) return 0;
    /* act on other keys, and on TK_MOUSE */
}
```

DOSDev Paint's colour dialog (`cmd_edit_ink` in its `MAIN.C`) is made
this way. Because the screen is redrawn each time round, the picture
behind it shows the new colour while the bars are still being moved.

The file picker lists a folder's folders in brackets, then its files
of the kinds asked for. Tab moves between the name and the list. In
the list, a letter jumps to the next name starting with it, and Enter
on a folder goes into it. When saving, a name typed without an ending
gets the first of the kinds.

## 11. Inside: the DOS side

`TKGDOS.C` is the only file with DOS in it. It is about 450 lines and
has a comment on each part. What it does:

**The big screen.** VESA is the standard by which a DOS program asks a
video card for modes beyond VGA's. The program asks for the list of
modes, then looks for one that is 640 x 480 in direct colour with a
*linear frame buffer*: the whole screen as one block of memory. It
takes 32 bits a pixel if the card has it, then 24, 16, 15. The card
says where in physical memory the block is; DPMI (the service that
lets a 32-bit program run under DOS) maps it to where the program can
reach it.

**Packing.** The card also says how it keeps a pixel: how many bits
for red, green and blue, and where in the pixel each starts. `pack`
turns `0x00RRGGBB` into that. When the card's way is the same as
TKG's, rows are copied as they are.

**The small screen.** Mode 13h, 320 x 200, a byte a pixel, at address
A0000h. The byte is a number into a palette of 256 colours, which
`small_palette` sets to the cube and the greys.

**Keys.** The BIOS (INT 16h) gives a key as a scan code (which key)
and a character. `translate` turns the pair into TK's key codes, the
same table as `TKDOS.C`.

**The mouse.** The driver (INT 33h) is asked where the mouse is and
which buttons are down (function 3), and how often each button was
pressed since last asked (function 5). It is told the screen's size,
because it does not know VESA modes. Its own pointer is never turned
on.

**A safe way out.** If the program crashes, a handler puts the screen
back to text before DJGPP prints what went wrong, so the message can
be read. Ctrl+C and Ctrl+Break do not end the program.

## 12. Testing on Linux

`host/TKGHOST.C` is a pretend machine: it takes the place of
`TKGDOS.C`, has no screen and no keyboard, and plays a script.

```c
tkg_host_reset();
tkg_host_mouse(100, 80, 1);        /* the left button down at 100, 80 */
tkg_host_mouse(100, 80, 0);        /* and up */
tkg_host_key(TK_F2);
tkg_host_keys("test");
tkg_host_key(TK_ENTER);
tkg_host_key(TK_ALT | 'X');
rc = hello_main();                 /* the program's main, renamed */
```

The program runs from start to end on the script, and the test then
checks what it left: files, the exit code, `tkg_host_screen()`.
`tkg_host_shot("name.ppm")` in a script saves the screen at that point
as a picture, which is how to *see* what a test did.

If the script runs out while the program still waits for a key, the
test stops with exit code 3 and saves `stuck.ppm`, a picture of where
it was waiting. `tests/TKGTESTS.C` is HELLOG tested this way; `make
test` runs it under the compiler's memory checkers.

The pretend machine has its own small font, so pictures from it don't
look like DOS. They show where things are, not how the letters look.

## 13. What has been tried, and what has not

Tried in DOSBox-X, looking at the screen: HELLOG on both screens;
menus by key and by mouse; drawing with the left button; each dialog;
saving a file and opening it again; changing the screen size while
running; leaving with Alt+X.

Not tried: a real PC or a real video card (DOSBox-X's VESA BIOS gives
32 bits a pixel, so the 24, 16 and 15 bit packing has run only in
thought); a mouse with a wheel; DOSDev's other themes; a machine with
no VESA at all, except by the Linux test that pretends to be one.

## 14. Exercises

1. **A second ink key.** Give HELLOG a key that steps to the next ink
   without opening the list. (One item in a table, one `case`.)
2. **A status that follows the mouse.** Show the square under the
   pointer ("col 12 row 5") at the right of the key row. `key` hears
   of the mouse only on a press or a drag; `idle` runs all the time,
   and `tkg_mouse.x` and `y` are always up to date.
3. **A line tool.** Remember where the button went down; on release,
   paint every square on the straight line from there to here. (This
   is Bresenham's line, the same idea as in the 3D lessons.)
4. **Ask before losing work.** Keep a flag that is set by every change
   and cleared by Save. On Exit with the flag set, ask "Save the
   picture first?" with three buttons.
5. **Your own dialog.** Write a function in the style of `tkg_ask`
   that shows the sixteen theme colours as squares and returns the one
   pressed. Use `tkg_dialog` each time round (section 10), then draw
   your squares, then `tkg_show`, then `tkg_key`.
