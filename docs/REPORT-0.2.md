# TK 0.2: report

TK 0.2 is on branch `claude/charming-turing-ul7ctz`, on top of 0.1
(`7ff40a9`). The design is `docs/DESIGN-0.2.md`.

## What was built

- **What DX found** (each first checked in DX's code: `FIND.C:156` ate
  the keys typed during a search, `HEXVIEW.C`'s `add_part` dropped
  status parts itself, `MAIN.C`'s `field_foot` wrote over the frame,
  `PANEL.C:41` labels, `PANEL.C:34` borrowed syntax roles): `tk_peek`,
  `tk_status_parts`, `tk_window_foot`, the key order, `TK_A_MARK1`-`3`
  with a contrast test, `t_reset` back to 80 x 25.
- **Key order (1d):** menus; then an item's key that is an F key or has
  Ctrl or Alt; then the program's key function; then the items' other
  keys. The program can't switch off F2 or Alt+X; Enter and Del still go
  to the program first (DS's list takes Enter, which File > Open shows).
  A program takes an F key for itself by hiding that item.
- **List labels (1e):** kept as they are. TK draws each label before it
  asks for the next, so one static buffer in the label function is right;
  a second form would be a second way to do one thing. `TK.H` says so.
- **The mouse pointer**, drawn by TK in every size, as DE 0.8.1.
- **Screen sizes**: `tk_sizes`, `tk_set_size(cols, rows)`,
  `tk_pick_size`; `tk_lines` kept. DE 0.8.1's sizes code in `TKDOS.C`.
- **HELLO**: View > Screen size (120 lines now).
- Documents: README, TOUR (chapter 8: sizes and the pointer; every
  quoted line checked against the source), MIGRATE, SHARED, CHANGELOG.

## Public signatures, added or changed

| Kind | Signature |
| --- | --- |
| added | `int tk_peek(void);` |
| added | `void tk_status_parts(const char *const *parts, int n, const char *right);` |
| added | `void tk_window_foot(int r, int c, int h, int w, const char *text);` |
| added | `TK_A_MARK1`, `TK_A_MARK2`, `TK_A_MARK3` (after `TK_A_MARKWARN`; `TK_A_COUNT` is 3 more) |
| added | `typedef struct { int rows, cols; char how[40]; } TK_Size;`, `#define TK_MAX_SIZES 12` |
| added | `int tk_sizes(TK_Size *out, int max);` |
| added | `int tk_set_size(int cols, int rows);` |
| added | `int tk_pick_size(void);` |
| same, new body | `int tk_lines(int lines);` is `tk_set_size(tk_cols, lines)` |
| changed behaviour | `tk_handle`: accelerators before the program's key function |
| changed | `TK_VERSION` is `"0.2"` |
| platform, added | `int tk_plat_peek(void);`, `int tk_plat_sizes(TK_Size *out, int max);`, `int tk_plat_set_size(int cols, int rows);`, `void tk_plat_cell(int row, int col, unsigned short cell);`, `void tk_pointer(int row, int col);`, `void tk_pointer_lost(void);` |
| platform, removed | `int tk_plat_lines(int lines);` |
| tests, added | `void t_move(int row, int col);`, `int t_cell_writes;`, `int t_size_fail;` (`t_lines_calls` now counts size changes) |

## Tests

`make test`: 392 checks, all passing (0.1 after its review: 325):
`TKDOS.C` on the pretend DOS 56 (which now has VESA modes, a mouse that
moves and a driver pointer counted as the driver does), TK's own 313,
HELLO's 23. The tests were written before the code and seen to fail
(most by not building, the calls not yet there); undoing each main fix
(the cells following a failed change, the pointer on the copy shown, the
pointer forgotten on a new screen, the accelerators, DOS's size after a
child, `take_screen` after a change) made its tests fail. Every TK
dialog, the picker, the manual, a menu and the rows are drawn at 80x25,
80x60, 132x43 and 132x60 and checked whole and centred.

`make`, `make test` and `make clean` were run with GNU Make 4.3 and
4.2.1. The cross build has no warnings.

## Seen in DOS (DOSBox-X, svga_s3)

- View > Screen size lists all eight sizes, the current one marked.
- At 80x25, 80x60, 132x43 and 132x60: TK's pointer shown, following the
  mouse moved with XTest to the middle and to the last column and row; a
  click on View opens its menu; the file picker and the manual laid out
  right.
- Leaving from 132x60, then `dir`: DOS's 80x25 screen and its text back.

## Not verified

- A real VGA, and the VGA's own 43 and 50 lines on real hardware.
- A program run from TK at another size (HELLO runs none), the crash
  handlers and `atexit` in real DOS, character shapes at the new sizes.
- The mouse wheel (DOSBox-X's driver has none).
- Ctrl+Break doing nothing, in real DOS.

## Pushes

Every `git push` in this job was refused by the session's permission
system, so the commits are local only.
