# TK 0.3: report

TK 0.3 is on branch `claude/charming-turing-ul7ctz`, on top of 0.2
(`4617066`). The design is `docs/DESIGN-0.3.md`. DS 0.3, the DOSDev
Shell, is built on it (DS's `tk/` holds TK at `7ec509a`).

## What was built

- **What DS needed** (`MIGRATE.md`'s list, checked against DS 0.2.1's
  source): the file work's platform calls, menus made as they open, the
  menu F10 lights first, the progress line, a clock. Each is DS 0.2.1's
  code, moved into TK with TK's names. Nothing only DS knows went into
  TK: the panels, file work, preview, kinds, icons and open rules stay
  in DS, on TK's public calls. Del as a second key for Delete stayed in
  DS's key function.
- **DOSDev's screen size**: `tk_size_default`, the first entry of
  `tk_pick_size`, `TK_SIZE_DEFAULT`, `tk_set_size(0, 0)`. HELLO follows
  the rule (it saves no size, so it takes DOSDev's, else DOS's).
- `MIGRATE.md`: the DS gaps struck through and marked done, and how.
  README, TOUR (menus built as they open; the size DOSDev chose),
  CHANGELOG 0.3, SHARED. `TK_VERSION` "0.3".

## Public signatures, added or changed

| Kind | Signature |
| --- | --- |
| changed | `typedef struct { const char *title; const TK_Item *items; int (*build)(TK_Item *out, int max); } TK_Menu;` (field added last) |
| added | `#define TK_MENU_MAX 40` |
| changed | `TK_App` gains a last field `int first_menu;` |
| added | `#define TK_SIZE_DEFAULT 1` (a return of `tk_pick_size`) |
| added | `int tk_size_default(int *cols, int *rows);` |
| changed | `int tk_set_size(int cols, int rows);`: (0, 0) is DOS's own size |
| added | `int tk_progress(const char *text, const char *ask);` |
| added | `int tk_mkdir(const char *path);`, `int tk_rmdir(const char *path);`, `int tk_set_time(const char *path, long mtime);` |
| added | `int tk_set_attr(const char *path, int attr);`, `long long tk_free(const char *path);`, `int tk_long_names(const char *path);` |
| added | `int tk_true_name(const char *path, char *out);`, `void tk_drive_dir(int letter, char *out);`, `int tk_which(const char *program, char *out);` |
| added | `long tk_ms(void);` |
| added (platform) | `tk_plat_mkdir`, `tk_plat_rmdir`, `tk_plat_set_time`, `tk_plat_set_attr`, `tk_plat_free`, `tk_plat_long_names`, `tk_plat_true_name`, `tk_plat_drive_dir`, `tk_plat_which` |
| added (tests) | `t_free`, `t_lfn`, `t_true_name_off`, `t_path`, `t_dir_reads`, `t_file_opens`, `t_chdirs` |

A 0.2 table (`{ title, items }`, `{ menus, keys, draw, command, key }`)
still compiles: the new fields are last and 0.

## Tests

`make test`: TKDOS.C 75, TK 362, HELLO 25, all passing. New: the file
calls (host and DOSMOCK, with mocks of `_chmod`, `_use_lfn`,
`_truename_sfn`, `statfs`), built menus and their keys, `first_menu`,
`tk_progress`, `tk_size_default` with well-formed, ill-formed and
not-offered values, the first entry of `tk_pick_size` in and outside
DOSDev, HELLO started with `DOSDEV_SCREEN=132x43` and with an ill-formed
value. One 0.2 test of `tk_pick_size` now starts its keys with `<Home>`,
as the list has one more entry.

Both GNU Make 4.3 and 4.2.1 ran `all`, `test` and `clean`. The cross
build (`i586-pc-msdosdjgpp-gcc`) has no warnings; it had one
(`_use_lfn` undeclared), fixed by including `<fcntl.h>` in `TKDOS.C`.

## In DOS

TK 0.3's `TKDOS.C` ran inside DS 0.3 in DOSBox-X (S3, the VESA text
modes) at 80x25, 80x50, 132x43 and 132x60: the size list, sizes set from
DS.INI and from `DOSDEV_SCREEN=132x43` (its list's first entry read
"DOSDev's setting (132 x 43)"), the pointer drawn by TK to the last row
and column, menus by mouse, the wheel, the drives list, read-only
attributes read and kept across a move, free space before a copy, and
DOS's own screen and size back after Alt+X. DS's report
(`docs/superpowers/records/ds-0.3-report.md` in DS's repository) has
the screenshots' list. HELLO itself was not run in DOS for 0.3.

## Not verified

- `tk_true_name` on a SUBST drive or a short name, and `tk_free` on a
  drive larger than 2 GB, in real DOS.
- `tk_which` in DOS (DE was not on the PATH in the runs).
- `tk_progress` in DOS with a copy long enough to press Esc.
