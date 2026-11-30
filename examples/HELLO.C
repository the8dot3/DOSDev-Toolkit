/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE. */
/* HELLO - a first program on the DOSDev Toolkit (TK). It lists the files
 * in the folder it starts in. Enter tells the size of the file lit,
 * File > Open finds a file anywhere, F1 shows a manual, Alt+X leaves.
 * Read it with README.md beside you; TOUR.md says how TK does each part. */
#include <stdio.h>
#include <stdlib.h>
#include "TK.H"

/* The commands: what the menus' items do. Any numbers above 0. */
enum { CMD_OPEN = 1, CMD_EXIT, CMD_SIZE, CMD_MANUAL, CMD_ABOUT };

/* The menu bar, as data: each item's label (~ marks its letter), the key
 * shown at its right, that key, and its command. */
static const TK_Item file_menu[] = {
    { "~O~pen...", "F3", TK_F3, CMD_OPEN },
    TK_MENU_LINE,
    TK_EXIT_ITEMS(CMD_EXIT),           /* Exit, or Exit to DOSDev and to DOS */
    TK_MENU_END
};
static const TK_Item view_menu[] = { { "Screen ~s~ize...", "", 0, CMD_SIZE }, TK_MENU_END };
static const TK_Item help_menu[] = {
    { "~M~anual", "F1", TK_F1, CMD_MANUAL },
    { "~A~bout", "", 0, CMD_ABOUT },
    TK_MENU_END
};
static const TK_Menu menus[] = { { "~F~ile", file_menu }, { "~V~iew", view_menu }, { "~H~elp", help_menu }, { NULL } };

/* The key row at the bottom: each key, and what it does. */
static const TK_KeyItem key_row[] = {
    { "F1 Help", TK_F1 }, { "Enter Size", TK_ENTER }, { "F3 Open", TK_F3 },
    { "F10 Menu", TK_F10 }, { "Alt+X Exit", TK_ALT | 'X' }, { NULL }
};

/* The manual: a line underlined with dashes starts a topic. */
static const char *const manual[] = {
    "HELLO's manual", "",
    "HELLO lists the files in the folder it was started in.", "",
    "Moving", "------",
    "Up and Down light a file; so does a press of the mouse.", "",
    "Sizes", "-----",
    "Enter, or a double press, tells the size of the file lit.",
    "File > Open (F3) finds a file in any folder, and tells its size.",
    NULL
};

static char folder[TK_PATH];           /* where HELLO started */
static TK_Entry *files;                /* its files, list.n of them */
static TK_List list;                   /* the list in the window: list.cur is the one lit */

/* The folder's files into the list (the old list let go), the first lit. */
static void read_folder(void)
{
    free(files);
    tk_dir_read(folder, &files, &list.n, TK_DIR_FILES);   /* none, if it can't be read */
    list.cur = list.top = 0;
}

static const char *file_name(int i, void *ctx)
{
    (void)ctx;
    return files[i].name;
}

static void show_size(const char *name, long size)
{
    char text[TK_PATH + 64], n[32];
    tk_commas(size, n);
    snprintf(text, sizeof text, "%s is %s bytes.", name, n);
    tk_message("Size", text);
}

/* TK calls this whenever it draws: a window, its list, the status row. */
static void draw(void)
{
    char count[32];
    tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, tk_cols, folder, 1);
    tk_list_draw(&list, TK_DESK_TOP + 1, 1, TK_DESK_ROWS - 2, tk_cols - 2, file_name, NULL, 1);
    snprintf(count, sizeof count, "%d files", list.n);
    tk_status(list.n ? files[list.cur].name : "No files here.", count);
}

/* A command, from a menu or from its key. */
static void command(int cmd)
{
    char path[TK_PATH];
    TK_Entry e;
    if (cmd == CMD_OPEN && tk_pick_file("Open a file", folder, path, 0) == 0 && tk_stat(path, &e) == 0)
        show_size(path, e.size);
    if (cmd == CMD_EXIT)
        tk_quit();
    if (cmd == CMD_SIZE)
        tk_pick_size();                /* the sizes this display has: TK does the rest */
    if (cmd == CMD_MANUAL)
        tk_manual(manual, NULL);
    if (cmd == CMD_ABOUT)
        tk_message("About HELLO", "HELLO 0.4, the first example of the DOSDev Toolkit.");
}

/* Any other key: the list's, and Enter (or a double press) on a file. */
static int key(int k)
{
    int used = tk_list_key(&list, k);
    if (used == TK_CHOSEN)
        show_size(files[list.cur].name, files[list.cur].size);
    return used != 0;
}

int main(int argc, char **argv)
{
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
}
