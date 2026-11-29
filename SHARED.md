# Where TK's files came from

TK 0.1 was made from DS 0.2.1, the DOSDev Shell, at commit `03ec212` on
its branch `claude/charming-turing-ul7ctz` (the code is as of `1ef0a66`,
DS 0.2.1; the commits after it change only DS's records). DS's own
`SHARED.md` says which of its files came from DE, the DOSDev Editor.

TK 0.2 took two things from DE 0.8.1, the DOSDev Editor, at commit
`72ab039` (on its branch `claude/charming-turing-ul7ctz`): the screen
sizes (DE's `src/DOS.C`: `find_sizes`, `vga_text`, `vesa_set`,
`vesa_now`, `size_back`, `size_own`, `plat_sizes`, `plat_set_size`) and
the mouse pointer drawn by the program (DE's `src/SCREEN.C`:
`pointer_look`, `scr_pointer`, `scr_pointer_lost`, and its `show`; DE's
`plat_cell`). They are in `TKDOS.C` and `TKSCREEN.C` with TK's names;
the table says what changed.

TK 0.3 took back the parts of DS 0.2.1's `src/DOS.C` that 0.1 had left
out, as only DS's file work needed them (`plat_set_attr`, `plat_free`,
`plat_long_names`, `plat_true_name`, `plat_which`, `plat_drive_dir`):
they are in `TKDOS.C` as `tk_plat_set_attr` and the rest, unchanged but
for names. `tk_progress` is DS's `ui_progress` (`src/UI.C`), with the
question given by the program; menus built as they open are DS's
`build` in `UI.C`, made a field of `TK_Menu`.

Every TK file is a fork: TK changes it freely, and does not follow DS's
later versions, nor DS TK's. Common to all of them: DS's names became
TK's (`MIGRATE.md` has the table), and everything that only DS needs was
taken out.

| TK's file | Came from (DS's, at `03ec212`) | What changed |
| --- | --- | --- |
| `TK.H` | `src/DS.H` | The keys, mouse, colour roles, screen calls and platform calls are DS's, with `tk_` and `TK_` names. DS's own parts (kinds, panels, file work, syntax colours, commands, the layout of its columns) are gone. New: the tables for the menu bar (`TK_Item`, `TK_Menu`) and the key row (`TK_KeyItem`), `TK_App`, the main loop's calls, `TK_Field`, `TK_List`, the file picker, `TK_Ini`, and a comment on every call saying what it returns and how it fails. |
| `TKSCREEN.C` | `src/SCREEN.C` (DE's, identical in DS) | The cells, drawing calls, roles and themes are as they were, with TK's names. The palettes and the role table are unchanged. New: `tk_window`; character shapes kept by TK and given again after a change of lines or a program (`tk_shapes`, from what DS's `ICONS.C` did for its icons); `tk_text` and `tk_hot` draw through `tk_safe` (DS's `text_safe`) always. `tk_shadow` is written more simply, with the same cells as DE's. 0.2: three mark roles after DE's and DS's, with a colour in each row; `tk_window_foot`; the mouse pointer from DE 0.8.1's `SCREEN.C` (`pointer_look`, `tk_pointer` for `scr_pointer`, `tk_pointer_lost`, and the pointer put on the copy shown in `tk_show`), unchanged but for names; the shapes' height is 8 above 30 rows, not only at 50. |
| `TKMAIN.C` | `src/MAIN.C`, and the status and key rows of `src/UI.C` | `restore_screen`, the crash handler, out of memory, `mouse_press`, `xrealloc`, `xstrdup`, `eq_nocase` and `commas` are DS's. The main loop is DS's `ds_step` as `tk_run`, drawing once before the first key; `tk_handle` began as DS's `ds_key` (the menus, then the program, then the items' keys); since 0.2 an item's F key or Ctrl or Alt key comes before the program, and its other keys after. The key row is a table with `shown` hooks, like DS's `key_row` and its `when` field; a press on it is turned into its key by `tk_key`, a single press only, as in DS's `ds_mouse`. New: SIGINT is ignored here (DS did it in `DOS.C`), and put back by `tk_done`, with the crash handlers; `tk_done` is registered with `atexit`; `tk_running`; `tk_exec` is DS's `run_in` without the change of folder; `tk_lines`. Out of memory says "Out of memory." |
| `TKMENU.C` | the menus of `src/UI.C` | `menu_run`, `bar_run`, `menu_at`, `menu_for_key` and `ui_menu_key` (`tk_menu_key`) are DS's. The menus come from the program's table, not from DS's own, and show at most as many items as fit above the status row; `build` leaves out an item whose `shown` hook says 0 and a line that would then be first, last or doubled, and the Go menu's drives are gone. Items can be ticked (`TK_CH_TICK`). F10 lights the first title (DS's lit the second, past its system menu). |
| `TKDIALOG.C` | the dialogs and the manual of `src/UI.C` | `box_run`, `tk_message`, `tk_ask` (DS's `ui_ask_def`), `tk_pick` (`ui_list`), `tk_frame`, `tk_button` and `wrap` are DS's (now with the box widened for its title, and cut text marked "..."), and so are the rules: a single press only, the lit button marked. `tk_input` is DS's `ui_input`, its editing moved into `TK_Field` so a program can put more than one field in a box. `tk_manual` is DS's `ui_manual` for any array of lines, not DS's built-in manual; its contents start after the title and any blank lines or line of `=`. `tk_pick` centres when r or c is below 0. New: `TK_List`, a list in a window, with DS's middle column's rule for a double press (`own_press`, from `PANEL.C`). `ui_progress` is not in TK. |
| `TKFILES.C` | `src/FS.C` | The paths (`tk_is_root`, `tk_parent`, `tk_join`) and `fs_read` (`tk_dir_read`, with flags for hidden entries and for files only) are DS's; `base_name` is DS's `MAIN.C`'s. `tk_rename` never replaces a file, as DS's `fs_rename`. Files are opened through the platform (`tk_plat_fopen`), so this file has no test code; DS's `fs_load`, `fs_ready` and the file work's calls are not in TK. `tk_join` returns -1 for a path that does not fit (DS's cut it). New: the file picker, `tk_pick_file`, with flags for hidden entries. |
| `TKINI.C` | `src/CONFIG.C` and `ini_value` of `src/FS.C` | DS's rules: every line kept as it was, a key's every line rewritten, a file written under a temporary name and renamed once whole. Now for any keys in any sections, not DS's three settings; a key DS did not have is added at the end of its section. |
| `TKDOS.C` | `src/DOS.C` | The screen, keys, mouse (with the wheel and the double press), colours, character shapes, 50 lines, the critical-error handler, folders, drives and running a program are DS's. Taken out, as only DS's file work and opening needed them: `plat_set_attr`, `plat_free`, `plat_long_names`, `plat_true_name`, `plat_which`, `plat_drive_dir`. Changed: `tk_plat_init` returns -1 for a small screen, and keeps DJGPP's Ctrl+C setting, which `tk_plat_done` puts back; `tk_plat_done` frees nothing (it also runs on a crash); the shapes are put back with the mouse pointer off; the messages around a program say "Press a key to go back." and "Type EXIT to come back.". New: `tk_plat_fopen`, `tk_plat_remove`, `tk_plat_rename` (C's own calls). 0.2: DS's 25 or 50 lines (`set_lines`, `want_lines`, `tk_plat_lines`) are replaced by DE 0.8.1's screen sizes, with TK's names (`tk_plat_sizes`, `tk_plat_set_size(cols, rows)`); changed from DE's: the VGA's sizes are offered only in mode 3; a mode set also marks the shapes gone and the colours to put back (`mode_was_set`); a program that leaves another mode or size gets DOS's size set again before TK's comes back (`come_back`), as DS's lesson about lines after a program. The mouse driver's pointer is never shown, and TK's is drawn instead (`tk_plat_cell`, `tk_pointer` from `tk_plat_key`), as in DE 0.8.1. New: `tk_plat_peek`, `tk_plat_give` and `tk_plat_take` (0.2). After the review of 0.2: DOS's VESA text is kept too; a program's last screen at another size is shown as much as fits; the driver's pointer is hidden only by the reset; a refused VESA mode falls back to text mode 3; DOS's colours are learnt at the start. |
| `host/TKHOST.C` | `test/HOSTPLAT.C`, and the harness of `test/DSTEST.C` | The stand-in platform is DS's, for TK's calls: scripted keys and mouse, the kept screen, drives as folders, shapes, lines and programs counted, and the pipe for what is put back (now also P for the colours). DS's counts and hooks for its file work are not here. New: files opened, removed and renamed through `t_host`. The script parser (`t_keys`) and the screen readers (`t_row`, `t_find` ...) are DS's harness, moved here so any program's tests can use them. |
| `host/TKTEST.H` | (new) | Declares the helpers above and `CHECK`. |
| `tests/TKTESTS.C` | `test/DSTEST.C` | DS's tests of the screen, colours, the status and key rows, the message, the input box, double presses, the menus, the mouse on the menus and the key row, a double press on a dialog's button, shapes and names holding their codes, programs and shapes, a crash, 50 lines and settings, rewritten for TK and a small test program. New: the menu table's hooks, each dialog, `TK_List`, the file picker on real folders, `TK_Ini`, each of the four crash signals and out of memory. |
| `tests/DOSMOCK.C` | (new) | Runs `TKDOS.C` itself against a pretend DOS that logs each change. |
| `tests/HELLOT.C` | (new) | HELLO's tests. |
| `tests/run.sh` | `test/run.sh` | TK's files; four steps instead of two. |
| `tests/stubs/` | `test/stubs/` | DS's, without `io.h`, which TK's `TKDOS.C` no longer includes. |
| `Makefile`, `BUILD.BAT`, `.gitattributes` | the same names | Build HELLO from TK's files. No manual to make, no package. |
| `examples/HELLO.C` | (new) | The example. |
| `LICENSE` | `LICENSE` | Replaced in 0.3.1: TK is under the zlib licence (DS stays under the GNU General Public License, version 2). |
