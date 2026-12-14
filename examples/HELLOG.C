/* HELLOG.C - the smallest useful TKG program: a menu bar, a key row,
 * a picture you draw on with the mouse, and one of each dialog.
 *
 * Part of TK, the DOSDev Toolkit. Free for any use: see LICENSE.
 *
 * Build (see the Makefile):  gcc HELLOG.C TKG.C TKGDOS.C
 */
#include <stdio.h>
#include <string.h>
#include "TKG.H"

enum { CMD_NEW = 1, CMD_OPEN, CMD_SAVE, CMD_EXIT, CMD_INK, CMD_GRID, CMD_SIZE, CMD_ABOUT };

/* The picture: 32 x 24 big squares, each one of the theme's 16 colours. */
#define COLS 32
#define ROWS 24
static unsigned char picture[ROWS][COLS];
static int ink = 14, grid = 1, small;
static char name[TK_PATH] = "";

static int grid_ticked(int cmd) { (void)cmd; return grid; }

static const TK_Item file_items[] = {
    { "~N~ew", "", 0, CMD_NEW, NULL, NULL },
    { "~O~pen...", "F3", TK_F3, CMD_OPEN, NULL, NULL },
    { "~S~ave as...", "F2", TK_F2, CMD_SAVE, NULL, NULL },
    TK_MENU_LINE,
    TKG_EXIT_ITEMS(CMD_EXIT),
    TK_MENU_END
};
static const TK_Item view_items[] = {
    { "~I~nk...", "I", 'I', CMD_INK, NULL, NULL },
    { "~G~rid", "G", 'G', CMD_GRID, grid_ticked, NULL },
    { "~S~creen size", "M", 'M', CMD_SIZE, NULL, NULL },
    TK_MENU_END
};
static const TK_Item help_items[] = {
    { "~A~bout", "F1", TK_F1, CMD_ABOUT, NULL, NULL },
    TK_MENU_END
};
static const TK_Menu menus[] = {
    { "~F~ile", file_items, NULL }, { "~V~iew", view_items, NULL }, { "~H~elp", help_items, NULL }, { NULL }
};
static const TK_KeyItem keys[] = {
    { "F1 About", TK_F1, NULL }, { "F2 Save", TK_F2, NULL }, { "F3 Open", TK_F3, NULL },
    { "F10 Menu", TK_F10, NULL }, { NULL }
};

/* Where the picture is on the screen, and how big one square is: as
 * big as fits the program's area, whichever screen this is. */
static void place(int *x, int *y, int *cell)
{
    int cx, cy, cw, ch;
    tkg_client(&cx, &cy, &cw, &ch);
    *cell = (cw - 16) / COLS < (ch - 16) / ROWS ? (cw - 16) / COLS : (ch - 16) / ROWS;
    *x = cx + (cw - *cell * COLS) / 2;
    *y = cy + (ch - *cell * ROWS) / 2;
}

static void draw(void)
{
    int x, y, cell, r, c;
    char text[40];
    place(&x, &y, &cell);
    tkg_panel(x - 4, y - 4, cell * COLS + 8, cell * ROWS + 8, NULL, 1);
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            tkg_fill(x + c * cell, y + r * cell, cell - grid, cell - grid, tkg_theme(picture[r][c]));
    snprintf(text, sizeof text, "ink %d", ink);
    tkg_status(text);
}

static int load(const char *path)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f)
        return 0;
    ok = fread(picture, 1, sizeof picture, f) == sizeof picture;
    fclose(f);
    return ok;
}

static int save(const char *path)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (!f)
        return 0;
    ok = fwrite(picture, 1, sizeof picture, f) == sizeof picture;
    return fclose(f) == 0 && ok;
}

static void command(int cmd)
{
    static const char *const inks[16] = {
        "0 black", "1 blue", "2 green", "3 cyan", "4 red", "5 magenta", "6 brown", "7 light grey",
        "8 dark grey", "9 light blue", "10 light green", "11 light cyan", "12 light red",
        "13 light magenta", "14 yellow", "15 white"
    };
    int n;
    switch (cmd) {
    case CMD_NEW:
        if (tkg_ask("New", "Clear the picture?", "~C~lear|Cancel", 1) == 0)
            memset(picture, 0, sizeof picture);
        break;
    case CMD_OPEN:
        if (tkg_pick_file("Open", NULL, "HLO", name, 0) == 0 && !load(name))
            tkg_message("Open", "That file isn't a picture of this program's.");
        break;
    case CMD_SAVE:
        if (tkg_pick_file("Save as", NULL, "HLO", name, 1) == 0 && !save(name))
            tkg_message("Save as", "The file couldn't be written.");
        break;
    case CMD_INK:
        if ((n = tkg_pick("Ink", inks, 16, ink)) >= 0)
            ink = n;
        break;
    case CMD_GRID:
        grid = !grid;
        break;
    case CMD_SIZE:
        if (tkg_set_size(!small) == 0)
            small = !small;
        else
            tkg_message("Screen size", "This display hasn't got the other size.");
        break;
    case CMD_ABOUT:
        tkg_message("About", "HELLOG, an example for TKG " TKG_VERSION ".\n"
                    "Draw with the left button, rub out with the right.");
        break;
    case CMD_EXIT:
        tkg_quit();
        break;
    }
}

/* Every key that isn't a menu's: here, only the mouse on the picture. */
static int key(int k)
{
    int x, y, cell, c, r;
    if (k != TK_MOUSE || (tkg_mouse.event != TK_PRESS && tkg_mouse.event != TK_DRAG))
        return 0;
    place(&x, &y, &cell);
    if (!tkg_in(x, y, cell * COLS, cell * ROWS))
        return 0;
    c = (tkg_mouse.x - x) / cell;
    r = (tkg_mouse.y - y) / cell;
    picture[r][c] = (unsigned char)(tkg_mouse.button == 1 ? ink : 0);
    return 1;
}

int main(void)
{
    static const TKG_App app = { menus, keys, draw, command, key, NULL };
    if (tkg_init(&app, 0) != 0) {
        printf("HELLOG: %s\n", tkg_error());
        return 1;
    }
    small = tkg_w < 640;
    tkg_run();
    tkg_done();
    return tkg_exit_code();
}
