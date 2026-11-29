# TK 0.3: design

Written 2026-11-29. TK 0.3 is what DS needs to move onto TK (MIGRATE.md,
checked against DS 0.2.1's source), and DOSDev's default screen size.
Nothing DS-specific goes into TK: DS's panels, file work, preview, kinds,
icons and open rules stay DS's, on top of TK's public calls.

## What DS needs, and how TK gives it

| DS 0.2.1 has | TK 0.3 |
| --- | --- |
| `plat_set_attr`, `plat_free`, `plat_long_names`, `plat_true_name` (OPS.C) | `tk_set_attr`, `tk_free`, `tk_long_names`, `tk_true_name` |
| `fs_mkdir`, `fs_rmdir`, `fs_set_time` (C's calls, mapped to the host's files under `DS_TEST`) | `tk_mkdir`, `tk_rmdir`, `tk_set_time`, through the platform like `tk_fopen` |
| `plat_which` (OPEN.C), `plat_drive_dir` (PANEL.C) | `tk_which`, `tk_drive_dir` |
| `plat_ms` (PANEL.C: typing to find, the double press) | `tk_ms` |
| `ui_progress` (WORK.C) | `tk_progress(text, ask)`: the status row at once; Esc asks `ask` (NULL: stops at once) |
| the Go menu's drives, View's On and Off (`build` in UI.C) | `TK_Menu`'s new third field `build`: the menu's items made when it opens (labels, keys at the right, all) |
| F10 lights File, past the system menu | `TK_App`'s new last field `first_menu`: the menu F10 lights |
| DS's 25/50 lines | `tk_pick_size` and the rule below |

The new fields go last in their structs, so `{ title, items }` and
`{ menus, keys, draw, command, key }` still compile, with 0 for them.

## DOSDev's screen size

DOSDev 0.19 sets `DOSDEV_SCREEN=COLSxROWS` (e.g. `132x50`) in its DOS
sessions when the user chose a default. The rule for every program:
its own saved size wins; else `DOSDEV_SCREEN`; else DOS's own size.

- `int tk_size_default(int *cols, int *rows)`: 0 and the size if
  `DOSDEV_SCREEN` is there, well formed and one of `tk_sizes`; else -1.
  Anything else in it is ignored without a word.
- `tk_set_size(0, 0)`: DOS's own size.
- `tk_pick_size` lists first "DOSDev's setting (132 x 50)" (or "DOSDev's
  setting (DOS's own size)", or outside DOSDev "No size of its own (DOS's)");
  choosing it sets that size and returns `TK_SIZE_DEFAULT` (1), which a
  program takes as "forget my own saved size". 0 still means a size was
  chosen (the program saves it); -1 nothing changed.

## Before and after

| Before (0.2) | After (0.3) |
| --- | --- |
| `typedef struct { const char *title; const TK_Item *items; } TK_Menu;` | `... const TK_Item *items; int (*build)(TK_Item *out, int max); } TK_Menu;` |
| `TK_App { menus, keys, draw, command, key }` | `... key; int first_menu; }` |
| `int tk_pick_size(void)`: 0 or -1 | also `TK_SIZE_DEFAULT` |
| `tk_set_size(cols, rows)` | also `(0, 0)`: DOS's own |
| (none) | `tk_size_default`, `tk_progress`, `tk_ms`, `tk_mkdir`, `tk_rmdir`, `tk_set_time`, `tk_set_attr`, `tk_free`, `tk_long_names`, `tk_true_name`, `tk_drive_dir`, `tk_which`, and their `tk_plat_` calls |
| `TK_VERSION "0.2"` | `"0.3"` |
