# TK 0.2: design

Written 2026-11-29. TK 0.1 is released; DX 0.1 was built on it, and its
report lists what TK made hard. DE 0.8.1 has since gained screen sizes
and a mouse pointer of its own. TK 0.2 brings both to every program, and
closes DX's gaps. Each change keeps 0.1 programs building, except where
noted.

## What, and why

1. **Peeking at a key.** DX's Find checks for Esc with `tk_pending() &&
   tk_key() == TK_ESC`, which takes any key typed during a search and
   loses it. New: `int tk_peek(void)`, the waiting key without taking it,
   or `TK_NONE`.
2. **A status row of parts.** DX builds its row from parts and drops the
   ones that don't fit itself (`add_part`, HEXVIEW.C). New:
   `void tk_status_parts(const char *const *parts, int n, const char *right)`:
   the parts from column 1, two spaces apart, most important first; the
   last ones are dropped whole until the rest fit beside `right`.
3. **A foot for a window.** DX writes the field's name over its window's
   bottom frame by hand. New: `void tk_window_foot(int r, int c, int h,
   int w, const char *text)`, the text centred in the bottom edge, as the
   title is in the top.
4. **The key order.** A program whose key function answers 1 for every
   key switched off F2 and Alt+X. Decision: a menu item's key that is an
   *accelerator* (an F key, or any key with Ctrl or Alt) is looked for
   before the program's key function; other item keys (Enter, Del, a
   character) after it, as before. So F3 always opens, and DS's Enter (an
   item's key and the list's) still goes to the list first. A program that
   wants an F key for itself in some state hides that item with its
   `shown` hook.
   Before: menus, program, item keys. After: menus, accelerator item keys,
   program, other item keys.
5. **List labels.** Kept as they are: `const char *label(int i, void
   *ctx)`. TK draws each label before it asks for the next, so one static
   buffer in the label function is right and enough; a second form would
   be a second way to do one thing. `TK.H` now says so.
6. **Roles for marking data.** DX borrows `TK_A_NUMBER` and
   `TK_A_STRING`. New: `TK_A_MARK1`, `TK_A_MARK2`, `TK_A_MARK3`, added
   after the 0.1 roles (so DE's and DS's roles keep their numbers), with a
   colour in each theme's row, and a test of their contrast on the four
   palettes, as DE's.
7. **t_reset** puts `t_rows` and `t_cols` back to 25 and 80.
8. **TK draws the mouse pointer.** The DOS mouse driver draws its text
   pointer only in the BIOS's own text modes; in a VESA text mode it
   draws nothing. As DE 0.8.1: the driver's pointer stays hidden; TK
   shows the cell under the mouse with its colours swapped (AND 77FFh,
   XOR 7700h); never in `tk_cells`; a move with no key writes just two
   cells; forgotten when the screen is made again. New platform calls:
   `tk_plat_cell` (one cell to the screen), and `tk_pointer(row, col)`,
   `tk_pointer_lost()` (the platform says where the mouse is).
9. **Screen sizes.** New: `TK_Size`, `int tk_sizes(TK_Size *out, int
   max)` (80x25, 80x43, 80x50 on a VGA; the VESA text modes 108h-10Ch the
   card lists), `int tk_set_size(int cols, int rows)`, and `int
   tk_pick_size(void)`, a ready-made dialog. `tk_lines(n)` stays, as
   `tk_set_size(tk_cols, n)` (decided in the review: it keeps the
   columns, which at 80 is 0.1's meaning). The platform's `tk_plat_lines` becomes
   `tk_plat_sizes` and `tk_plat_set_size`. DOS gets its own size back on
   every way out and around `tk_exec`; the program's size comes back after
   a child. After any change, failed or not, TK's cells follow the size
   the display now has (DE's review found that bug).
10. **Every size.** Everything TK draws is laid out from `tk_rows` and
    `tk_cols`, tested at 80x25, 80x60, 132x43 and 132x60.

## API changes, before and after

| Before (0.1) | After (0.2) |
| --- | --- |
| (none) | `int tk_peek(void);` |
| `tk_status(left, right)` only | also `void tk_status_parts(const char *const *parts, int n, const char *right);` |
| (none) | `void tk_window_foot(int r, int c, int h, int w, const char *text);` |
| `tk_handle`: menus, program, item keys | menus, accelerator item keys, program, other item keys |
| roles end at `TK_A_MARKWARN` | `TK_A_MARK1`, `TK_A_MARK2`, `TK_A_MARK3` after it |
| (none) | `typedef struct { int rows, cols; char how[40]; } TK_Size;` |
| (none) | `int tk_sizes(TK_Size *out, int max);`, `int tk_set_size(int cols, int rows);`, `int tk_pick_size(void);` |
| `int tk_lines(int lines);` | unchanged in use: `tk_set_size(tk_cols, lines)` |
| `int tk_plat_lines(int lines);` | `int tk_plat_sizes(TK_Size *out, int max);`, `int tk_plat_set_size(int cols, int rows);` |
| (none) | `void tk_plat_cell(int row, int col, unsigned short cell);`, `void tk_pointer(int row, int col);`, `void tk_pointer_lost(void);` |
| `TK_VERSION "0.1"` | `"0.2"` |

Programs that only use TK's own calls (HELLO, DX) need no change. A
platform of its own would need the new platform calls.
