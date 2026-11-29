# Moving DS and DE onto TK

TK is built so that DS and DE could be built on it. This document says
what each move would take: which of their files TK replaces, which names
change, what TK lacks for each, the risks, and an order to do it in. It
was written for TK 0.1 against DS 0.2.1 (`03ec212`) and DE 0.7
(`c328330`), and brought up to date for TK 0.2 against DE 0.8.1
(`10edb2a`).

**DS is moved: DS 0.3 is built on TK 0.3.** The DS part below is kept
as it was written, with each gap struck through and marked done, and
how. DS's own report (`docs/superpowers/records/ds-0.3-report.md` in
DS's repository) says what moved where. DE is not moved.

## Done in TK 0.3

- **The file work's platform calls**: `tk_set_attr`, `tk_free`,
  `tk_long_names`, `tk_true_name`, `tk_drive_dir`, `tk_which`, and
  `tk_mkdir`, `tk_rmdir`, `tk_set_time`, all through `TKDOS.C` and the
  host's stand-in. `tk_ms`, the clock.
- **Menus made as they open** (`TK_Menu`'s `build`), which also gives
  "On" and "Off" at an item's right.
- **F10 and a system menu** (`TK_App`'s `first_menu`).
- **The progress line** (`tk_progress`).
- **DOSDev's default screen size** (`tk_size_default`, and
  `TK_SIZE_DEFAULT` from `tk_pick_size`).

## Done in TK 0.2

- **Screen sizes**, as DE 0.8.1 has them (80 x 25, 43, 50 and the VESA
  text modes): `tk_sizes`, `tk_set_size`, `tk_pick_size`. `TKDOS.C`'s
  code for them is DE 0.8.1's, with TK's names. DE's `plat_sizes` and
  `plat_set_size(rows, cols)` become `tk_sizes` and
  `tk_set_size(cols, rows)`: note the order. DS's View > 50 lines
  becomes `tk_lines` (still there), or the size list.
- **The mouse pointer drawn by the program**, as DE 0.8.1 does it:
  `scr_pointer`, `scr_pointer_lost` and `plat_cell` become `tk_pointer`,
  `tk_pointer_lost` and `tk_plat_cell`.
- **The key order.** In 0.2, an item's F key or Ctrl or Alt key is
  looked for before the program's key function. DS's columns take only
  F2 and plain keys before its shortcuts, and F2 is no item's key, so DS
  would behave the same (its `panel_key` uses no Ctrl or Alt key). DE
  needs checking: its editor takes many Ctrl keys, and any that is also
  an item's key would now reach the item first.

DS comes first, because TK is DS's own code: most of the move is a
change of names. DE's code is older and goes further from TK.

## The names that change

These hold for both programs. Most are a change of prefix, and can be
made with a search and replace, one name at a time, building and
running the tests after each.

| DS and DE | TK |
| --- | --- |
| `DK_UP`, `DK_F1`, `DK_MOUSE` ... | `TK_UP`, `TK_F1`, `TK_MOUSE` ... |
| `KM_SHIFT`, `KM_CTRL`, `KM_ALT`, `KM_ALL`, `KBASE` | `TK_SHIFT`, `TK_CTRL`, `TK_ALT`, `TK_MODS`, `TK_KBASE` |
| `Mouse mouse`, `M_PRESS`, `M_RELEASE`, `M_DRAG` | `TK_Mouse tk_mouse`, `TK_PRESS`, `TK_RELEASE`, `TK_DRAG` |
| `M_WHEEL`, `M_DOUBLE`, `DOUBLE_MS`, `mouse_press`, `mouse_presses` (DS) | `TK_WHEEL`, `TK_DOUBLE`, `TK_DOUBLE_MS`, `tk_mouse_press`, `tk_mouse_presses` |
| `A_TEXT` ... `A_MARKWARN`, `A_COUNT`, `attr[]` | `TK_A_TEXT` ... `TK_A_MARKWARN`, `TK_A_COUNT`, `tk_attr[]` |
| `theme`, `theme_name`, `theme_id`, `NTHEMES`, `theme_set` | `tk_theme`, `tk_theme_name`, `tk_theme_id`, `TK_NTHEMES`, `tk_theme_set` |
| `theme_done` | none: `tk_done` puts the colours back |
| `SR`, `SC`, `scr`, `scr_init` | `tk_rows`, `tk_cols`, `tk_cells`, `tk_screen_again` |
| `put`, `text`, `hot`, `hotlen`, `hotkey`, `fill`, `box`, `border`, `shadow`, `show` | `tk_put`, `tk_text`, `tk_hot`, `tk_hotlen`, `tk_hotkey`, `tk_fill`, `tk_box`, `tk_border`, `tk_shadow`, `tk_show` |
| `CH_H` ... `CH_RT` | `TK_CH_H` ... `TK_CH_RT` |
| `plat_...` | `tk_plat_...` |
| `xrealloc`, `xstrdup`, `eq_nocase` | `tk_alloc`, `tk_strdup`, `tk_eq_nocase` |
| `base_name`, `commas` (DS), `in_dosdev` (DS) | `tk_base_name`, `tk_commas`, `tk_in_dosdev` |

Two changes are more than a name:

- **`text` draws through `tk_safe`.** In DS, `text` draws a string as it
  is and `text_safe` draws a picture's code as `.`. In TK, `tk_text` is
  always the safe one, and `tk_put` is the only call that draws a code as
  it is. DS draws its icons with `put` (`icon_put`), so this is safe for
  DS. For DE, which has no shapes, it changes nothing.
- **The status row and the key row** are drawn by TK. A program calls
  `tk_status` from its `draw` function, and gives its key row as a table.

## DS onto TK

### Which of DS's files TK replaces

| DS's file | Under TK |
| --- | --- |
| `src/SCREEN.C` | `TKSCREEN.C`. DS's file is DE's, kept identical (`test/shared.sh` checks). Moving DS breaks that check: DS would no longer have a `SCREEN.C` at all. |
| `src/DOS.C` | `TKDOS.C`, for everything but the file work's calls (below), which DS would have to keep in a file of its own. |
| `src/UI.C` | `TKMENU.C` (the menus), `TKDIALOG.C` (the dialogs, the manual), `TKMAIN.C` (the status and key rows). DS's menu tables become `TK_Menu` tables in DS's own code. `ui_progress` stays in DS (TK has none). |
| `src/MAIN.C` | Partly `TKMAIN.C`: `restore_screen`, `crashed`, `out_of_memory`, `mouse_press`, the helpers, and the loop (`ds_step` becomes `tk_run`). `do_command` and DS's key tables stay. |
| `src/FS.C` | Partly `TKFILES.C`: paths and `fs_read` (`tk_dir_read`). `fs_load`, `fs_ready`, `ini_value` and the file work's calls stay in DS, or go to `tk_ini_get` for `ini_value`. |
| `src/CONFIG.C` | Its line keeping becomes `TK_Ini`: `config_load` is `tk_ini_load` and three `tk_ini_get`, `config_save` three `tk_ini_set` and `tk_ini_save`. DS's file would shrink to those calls. |
| `src/ICONS.C` | Keeps its pictures. `icons_set` calls `tk_shapes` with both heights at once, and no longer needs to be called after a change of lines or a program: TK gives the shapes again itself. `icon_safe` and `text_safe` go (`tk_safe`, `tk_text`). |
| `test/HOSTPLAT.C` | `host/TKHOST.C`, for everything but the file work's calls and their fault hooks. |
| `test/DSTEST.C` | Its harness becomes `host/TKTEST.H`: `keys` is `t_keys`, `row_text` `t_row`, `screen_has` `t_has`, `screen_find` `t_find`, `col_of` `t_col`, `char_at` `t_char`, `attr_at` `t_attr`, `snap_has` `t_snap_has`, `use_snap` `t_use_snap`, `mouse_ev` `t_mouse`, `wheel_ev` `t_wheel`, `wait_ms` `t_wait`, `fs_test_root` `t_root`. Its 719 checks would each need their names changed. |

### What TK lacks for DS

- ~~**The file work's platform calls.**~~ Done in 0.3: `tk_set_attr`,
  `tk_free`, `tk_long_names`, `tk_true_name`, `tk_which`,
  `tk_drive_dir`, in `TKDOS.C`. DS's `OPS.C` needed
  `plat_set_attr`, `plat_free`, `plat_long_names` and `plat_true_name`,
  `OPEN.C` needs `plat_which`, and `PANEL.C` needs `plat_drive_dir`. TK 0.1 has none
  of them, and only `TKDOS.C` may know DOS. Either TK gains them (they
  are DS's code, and could come over unchanged), or DS keeps a small
  `DOS` file of its own beside `TKDOS.C`, which breaks the rule that one
  file knows DOS. The first is better; it is TK 0.2's work.
- ~~**The fault hooks.**~~ Done in 0.3: the host has `t_free`, `t_lfn`,
  `t_true_name_off`, `t_path`, `t_dir_reads`, `t_file_opens`; DS keeps
  its own fault hooks in its `FS.C` (they are DS's tests' own).
  As written for 0.1: the fault hooks in DS's `FS.C`
  (`fs_test_rename_fail_at` and the others) and the counts in
  `HOSTPLAT.C` (`t_file_reads`, `t_dir_reads`, `t_free`, `t_lfn`,
  `t_true_name_off`, `t_path`) are not in TK's host platform. DS's
  file-work tests need them.
- ~~**Menu items made when the menu opens.**~~ Done in 0.3: `TK_Menu`'s
  `build`. DS's Go menu adds one item
  for each drive, and "Your projects" inside DOSDev (`build` in
  `UI.C`). A `TK_Item` table is fixed; the `shown` hook can hide an item,
  not make one. TK would need a hook that builds a menu's items, as
  DS's `build` does, or DS would list all 26 drives with a `shown` hook
  each. The first is better.
- ~~**On and Off at an item's right.**~~ Done in 0.3: a built item's
  key text says it. DS's View menu shows "On" or "Off"
  where the key goes. TK draws a tick before the label instead. Either
  DS takes the tick (a change users would see, and its manual and tests
  would follow), or TK's item gains a hook for the text at its right.
- ~~**F10 and the system menu.**~~ Done in 0.3: `TK_App`'s
  `first_menu`. DS's first menu is the system menu (its
  title is `\xF0`), and F10 lights the second title, File. TK's F10
  lights the first. TK would need to know which title F10 lights, or DS
  would put File first.
- ~~**`tk_pick_file`'s flags.**~~ Not needed: DS has no file picker. DS shows hidden files when View > Hidden
  files is on; it would pass `TK_DIR_HIDDEN` then.
- ~~**A second key for an item.**~~ Done in DS, as suggested: DS's
  `ds_key` takes Del. DS's `shortcuts` table gave Delete two
  keys, F8 (the one its item shows) and Del. In TK, an item has one key.
  DS would keep Del in its own `key` function.
- ~~**`ui_progress`.**~~ Done in 0.3: `tk_progress(text, ask)`. The status row as "Copying ..." with Esc to stop was
  DS's own.
- ~~**The messages around a program.**~~ Done in DS: DS 0.3 shows TK's, and its manual says so. DS's said "Press a key to go back
  to DS." and "Type EXIT to come back to DS."; TK's say "Press a key to
  go back." and "Type EXIT to come back.". DS's manual would change to
  match, or TK would take the program's name.
- ~~**The manual.**~~ Done in DS: `ds_manual(topic)` calls `tk_manual(MANUAL, topic)`.
  TK's contents page skips a line of `=` under the title; DS's skips the
  first three lines. `DS.TXT` would need checking against what TK shows.

### Risks for DS

- DS is in daily use and its tests are its safety. The move touches
  every file and every test. Done in one step, a failing test would be
  hard to trace.
- `test/shared.sh` ties DS's `SCREEN.C` to DE's. Once DS uses
  `TKSCREEN.C`, that check has nothing to compare; it should move to TK
  (TK's colour table against DE's), or be dropped on purpose.
- The F10 and On/Off points above change what users see, and DS's
  manual and tests with them.
- DS's `DS_TEST_CRASH` build adds a crash item to the system menu. Under
  TK that stays DS's own code, as TK has no crash key.

### A suggested order for DS

1. Give TK the calls DS's file work needs (`tk_plat_set_attr`,
   `tk_plat_free`, `tk_plat_long_names`, `tk_plat_true_name`,
   `tk_plat_which`, `tk_plat_drive_dir`) and a menu hook for items made
   when a menu opens, with tests. That is TK 0.2.
2. In DS, add a header that maps DS's old names to TK's
   (`#define put tk_put` ...) and build DS with TK's files in place of
   `SCREEN.C`, `DOS.C` and `HOSTPLAT.C`. Run DS's tests; fix what
   differs.
3. Move `UI.C` onto TK's menus and dialogs, one part at a time (the
   bar, then the boxes, then the manual), with DS's tests run after each.
4. Move `CONFIG.C` onto `TK_Ini`, and `ICONS.C` onto `tk_shapes`.
5. Rename DS's own code to TK's names and drop the mapping header.
6. A run in real DOS, with DS's `TESTING.md` checklist.

## DE onto TK

DE 0.7's screen, menu and dialog code is the older form of DS's. DE's
`SCREEN.C` was TK's `TKSCREEN.C` but for names and shapes. DE 0.8 has
since added four syntax roles (`A_FUNCTION`, `A_OPERATOR`, `A_CONSTANT`,
`A_ESCAPE`) in the middle of its list, after `A_SYMBOL`, and changed its
colour rows (plain text is light grey in Borland blue). TK 0.2 keeps DE
0.7's roles and rows, and adds its three mark roles at the end. Moving DE
means TK takes DE 0.8's rows and roles; programs that use `TK_A_` names
are not hurt by the numbers moving, but DS's look would change with
DE's. The rest differs more.

### Which of DE's files TK replaces

| DE's file | Under TK |
| --- | --- |
| `src/SCREEN.C` | `TKSCREEN.C` |
| `src/DOS.C` | `TKDOS.C`, for the screen, keys, mouse, colours, screen sizes and the pointer (DE 0.8.1's own code there). DE's `plat_exec` with a log, `plat_user_screen`, `plat_repeat`, `plat_shift`, `plat_mtime` and `plat_fullpath` have no TK form (below). |
| `src/DIALOG.C` | The menus become `TK_Menu` tables; `msg_box` becomes `tk_ask` (or `tk_message`), `input_box` `tk_input`. `open_box` could become `tk_pick_file`, with the differences below. `pick_run` and `busy_box` have no TK form. |
| `src/HELP.C` | `help_manual` becomes `tk_manual`. The reference list (`help_reference`, `help_entry`, `help_lookup`) is DE's own and stays. |
| `src/MAIN.C`, `src/BUFFER.C` | `xrealloc`, `xstrdup`, `eq_nocase` and the restore on out of memory become TK's. DE's `DE.CFG` reading could use `TK_Ini`. |
| `test/HOSTPLAT.C`, `test/DETEST.C` | `host/TKHOST.C` and `host/TKTEST.H`, as for DS. |

### What TK lacks for DE

DE's dialogs do several things DS's do not, and TK 0.1 has only DS's:

- **A question placed away from the text.** DE's `msg_box` takes a
  `place`: at the top, at the bottom, or in the middle. Replace puts its
  "Replace this one?" box at the top or the bottom so it never covers the
  match it asks about. `tk_ask` always centres its box. TK would need a
  place argument, or a `tk_ask` that takes a row.
- **A list to pick from with a filter.** DE's `pick_run` (the build's
  messages, Go to symbol, and the choice between definitions) takes a `Pick` of
  callbacks: how many items match a filter, each item's text and a tag
  in its own colour, and a line of information for the status row; it
  has a "Find" field that narrows the list as you type. `tk_pick` is a
  short fixed list. This is the largest gap.
- **A box shown without waiting.** DE's `busy_box` ("Building ...")
  draws a box and returns at once, while the work goes on. TK has
  `tk_frame` and `tk_show`, from which a program can make one, but no
  call that does it.
- **The file box with a typed name.** DE's `open_box` has a Name field
  to type a path into, a list below it, and Tab between them. TK's
  `tk_pick_file` has the list, `..`, drives and type-a-letter, but no
  field to type a name. DE's "Save as" needs a typed name. TK would
  need a field in the picker, or DE would use `tk_input` and the picker
  side by side.
- **Menu labels that change.** DE's Options menu builds its labels as it
  opens: "[x] Line numbers", "Indent size: 4", "Colours: Midnight". TK's
  `ticked` hook covers the [x] items; the ones with a number or a name in
  the label need a hook for the label, which TK lacks. DE's Window menu
  lists the open files, which needs menu items made when the menu
  opens, as DS's Go menu does.
- **Running a build with its output kept.** DE's `plat_exec(cmd, log)`
  sends a program's output to a file and leaves the screen alone, for
  the build's messages; `plat_user_screen` shows the screen the last
  program left, until a key (Alt+F5). TK's `tk_exec` always gives the
  program the screen, and keeps no log.
- **Other platform calls.** `plat_repeat` (how fast a held key repeats),
  `plat_shift` (is Shift held now: Shift and a press of the mouse selects text),
  `plat_mtime` (a file's time, to see it changed on disk) and
  `plat_fullpath`.
- **Paths.** DE keeps paths as DJGPP gives them, `d:/proj/main.c`, with
  `/`. TK keeps DOS's, `D:\PROJ\MAIN.C`. Every path DE shows, saves in
  `DE.CFG` or compares would need checking.
- **Keys and the mouse.** DE's mouse has no double press, and its
  dialogs act on every press. Under TK, DE gains it, and its dialogs
  ignore a double press, as DS's do. That is a change users would
  notice, for the better, but DE's tests would need to follow. DE 0.8's
  wheel gives all its steps at once (`mouse.wheel` can be 3); TK gives
  one step an event.

### Risks for DE

- DE 0.8 has its own crash handlers and `atexit` (in `DOS.C`), which
  give its screen back; TK's do the same, with the shapes as well. Only
  one set must stay.
- DE is the larger program (about 10,000 lines of source) and its dialogs are used
  by many features; the `pick_run` gap alone touches three of them.
- DE's editor draws its own status and key rows in `EDITOR.C`, with the
  mouse on them; moving those onto TK's rows changes how they are drawn.

### A suggested order for DE

1. After DS has moved, and only then: TK would by then have the menu
   hooks DS needs.
2. Give TK what DE's dialogs need, with tests: a place for `tk_ask`, a
   filtered list like `pick_run`, a box shown without waiting, label
   hooks for menu items, `tk_exec` with a log, and the platform calls
   above.
3. Move `SCREEN.C` and `DOS.C` (the names only), with DE's tests run
   after.
4. Move the dialogs one at a time, `msg_box` first, `pick_run` last.
5. Decide about paths (`/` or `\`) on their own, as a separate step.
6. A run in real DOS.
