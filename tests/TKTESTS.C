/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE. */
/* TK's own tests: each part of the library, driven by scripted keys and
 * mouse on the stand-in screen (host/TKHOST.C), checking real cells and
 * colours. One function a section, called in order from main at the end.
 *   tktests WORKDIR       (tests/run.sh gives it a scratch folder) */
#include <signal.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "TKTEST.H"

/* ---- a small program for the tests ------------------------------------------- */
/* A menu bar of three menus, a key row, and handlers that note what they
 * were given. View's Wrap item is ticked when wrap_on is set; its Secret
 * item is shown only when secret_on is set. */
enum { C_OPEN = 1, C_SAVE, C_EXIT, C_WRAP, C_SECRET, C_MANUAL, C_ABOUT, C_DELETE };
static int wrap_on, secret_on, f5_on, grab_all, draws;
static int cmds[64], ncmds, seen[256], nseen;

static int is_wrap(int cmd) { (void)cmd; return wrap_on; }
static int is_secret(int cmd) { (void)cmd; return secret_on; }
static int is_f5(void) { return f5_on; }

static const TK_Item m_file[] = {
    { "~O~pen...", "F3", TK_F3, C_OPEN, NULL, NULL }, { "~S~ave", "F2", TK_F2, C_SAVE, NULL, NULL }, TK_MENU_LINE,
    { "E~x~it", "Alt+X", TK_ALT | 'X', C_EXIT, NULL, NULL }, TK_MENU_END
};
static const TK_Item m_view[] = {
    { "~W~rap lines", "", 0, C_WRAP, is_wrap, NULL }, { "S~e~cret", "F7", TK_F7, C_SECRET, NULL, is_secret },
    { "~D~elete", "Del", TK_DEL, C_DELETE, NULL, NULL }, TK_MENU_END
};
static const TK_Item m_help[] = {
    { "~M~anual", "F1", TK_F1, C_MANUAL, NULL, NULL }, { "~A~bout", "", 0, C_ABOUT, NULL, NULL }, TK_MENU_END
};
static const TK_Menu menus[] = { { "~F~ile", m_file }, { "~V~iew", m_view }, { "~H~elp", m_help }, { NULL, NULL } };
static const TK_KeyItem keyrow[] = {
    { "F1 Help", TK_F1, NULL }, { "F3 Open", TK_F3, NULL }, { "F5 Five", TK_F5, is_f5 },
    { "Alt+X Exit", TK_ALT | 'X', NULL }, { NULL, 0, NULL }
};

static void app_draw(void)
{
    draws++;
    tk_text(5, 10, "the program", tk_attr[TK_A_TEXT], -1);
    tk_status("left side", "right side");
}

static void app_command(int cmd)
{
    if (ncmds < 64)
        cmds[ncmds++] = cmd;
    if (cmd == C_EXIT)
        tk_quit();
    if (cmd == C_WRAP)
        wrap_on = !wrap_on;
}

static int app_key(int k)
{
    if (nseen < 256)
        seen[nseen++] = k;
    if (k == 'q') {
        tk_quit();
        return 1;
    }
    return grab_all;                   /* 1: a part that answers 1 for every key, as DX's panel did */
}

static const TK_App app = { menus, keyrow, app_draw, app_command, app_key };

/* Everything as at the start, and the program run on the script (which
 * should end with Alt+X, or q). Returns tk_init's answer. */
static void fresh(void)
{
    t_reset();
    wrap_on = secret_on = f5_on = grab_all = draws = ncmds = nseen = 0;
    t_rows = 25;
    t_cols = 80;
}

static int run_app(const char *script)
{
    t_keys(script);
    if (tk_init(&app))
        return -1;
    tk_run();
    tk_done();
    return 0;                          /* t_extra: keys asked for after the script ended */
}

/* The command a script leads to: the first one the program was given. */
static int command_of(const char *script)
{
    char s[200];
    fresh();
    snprintf(s, sizeof s, "%s<Esc><Alt-X>", script);
    run_app(s);
    return ncmds > 0 ? cmds[0] : -1;
}

/* For the dialogs tested on their own: the screen and theme, with the
 * test program beneath. */
static void open_screen(void)
{
    fresh();
    tk_init(&app);
}

static void close_screen(void)
{
    tk_done();
    t_nkeys = t_kpos = t_extra = 0;
}

/* ---- the screen ---------------------------------------------------------------- */

static void test_drawing(void)
{
    int n;
    puts("Drawing into the cells");
    open_screen();
    tk_fill(0, 0, tk_rows, tk_cols, ' ', 0x07);
    n = tk_text(3, 5, "Hello", 0x1E, -1);
    tk_show(0, 0, 0);
    CHECK(n == 5 && t_col(3, "Hello") == 5 && t_attr(3, 5) == 0x1E && t_attr(3, 9) == 0x1E,
          "tk_text writes the string, in its colour, and returns how many it drew");
    CHECK(tk_text(4, 0, "abcdef", 0x07, 3) == 3 && t_char(4, 3) == ' ', "...at most w characters");
    tk_show(0, 0, 0);
    CHECK(tk_text(5, 77, "clipped", 0x07, -1) == 7, "(a string past the edge)");
    tk_show(0, 0, 0);
    CHECK(t_col(5, "cli") == 77 && t_char(6, 0) == ' ', "...is cut at the right edge, not carried to the next row");
    tk_put(-1, 3, 'X', 0x07);
    tk_put(0, 80, 'X', 0x07);
    tk_put(25, 0, 'X', 0x07);
    tk_fill(-3, -3, 5, 5, '#', 0x4F);
    tk_show(0, 0, 0);
    CHECK(t_char(0, 0) == '#' && t_char(1, 1) == '#' && t_char(2, 0) == ' ' && t_attr(0, 0) == 0x4F,
          "drawing off the screen is clipped, and harmless");
    n = tk_hot(7, 2, "~O~pen", 0x70, 0x74);
    tk_show(0, 0, 0);
    CHECK(n == 4 && t_col(7, "Open") == 2 && t_attr(7, 2) == 0x74 && t_attr(7, 3) == 0x70,
          "tk_hot draws the label without ~, its hot letter in the second colour");
    CHECK(tk_hotlen("~O~pen") == 4 && tk_hotkey("E~x~it") == 'X' && tk_hotkey("plain") == 0,
          "tk_hotlen counts without the ~; tk_hotkey gives the hot letter as a capital");
    tk_box(10, 10, 4, 8, 0x1F, 0);
    tk_box(10, 30, 4, 8, 0x1F, 1);
    tk_show(0, 0, 0);
    CHECK(t_char(10, 10) == TK_CH_TL && t_char(13, 17) == TK_CH_BR && t_char(10, 11) == TK_CH_H
          && t_char(11, 10) == TK_CH_V && t_char(11, 11) == ' ', "tk_box: a frame of single lines, filled");
    CHECK(t_char(10, 30) == TK_CH_TLL && t_char(13, 37) == TK_CH_BRR && t_char(10, 31) == TK_CH_HH,
          "...or of double lines");
    tk_fill(15, 0, 6, 30, 'z', 0x1E);
    tk_shadow(15, 0, 3, 10);
    tk_show(0, 0, 0);
    CHECK(t_attr(16, 10) == 0x08 && t_attr(16, 11) == 0x08 && t_attr(18, 2) == 0x08 && t_char(18, 2) == 'z'
          && t_attr(15, 10) == 0x1E && t_attr(18, 1) == 0x1E && t_attr(16, 12) == 0x1E,
          "tk_shadow dims the two columns right of a box and the row below it, keeping the characters");
    tk_window(1, 40, 6, 20, "Files", 1);
    tk_window(8, 40, 6, 20, "Other", 0);
    tk_show(0, 0, 0);
    CHECK(t_char(1, 40) == TK_CH_TLL && t_attr(1, 40) == tk_attr[TK_A_FRAME] && t_char(8, 40) == TK_CH_TL,
          "tk_window: a double frame when it has the focus, a single one when not");
    n = t_col(1, " Files ");
    CHECK(n > 40 && n < 60 && t_attr(1, n + 1) == tk_attr[TK_A_TITLE] && t_attr(2, 41) == tk_attr[TK_A_TEXT],
          "...its title in the top edge, the inside in the text colour");
    close_screen();
}

#define PAL_MIDNIGHT "1013182e34408fb5737f9fc09a35408e6f8fa0704a98a3b64c566a5e81aca3be8c88c0d0d08770b48eadf3d58feceff4"
#define PAL_BORLAND  "0000000000aa00aa0000aaaaaa0000aa00aaaa5500aaaaaa5555555555ff55ff5555ffffff5555ff55ffffff55ffffff"
#define PAL_PAPER    "1a1a1af4f1e87fb069a9c3dcc0392b7a3e9dc98a2bb3b0a65f5c55b8c2cc2e7d321f6f8bb03a2e6a3d9a2020201f3b70"

static int hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static int pal_is(const char *hex)
{
    int i;
    for (i = 0; i < 48; i++)
        if (t_pal[i] != hexval(hex[2 * i]) * 16 + hexval(hex[2 * i + 1]))
            return 0;
    return 1;
}

static void test_themes(void)
{
    char bad[97];
    puts("Colour roles and themes");
    unsetenv("DOSDEV_PALETTE");
    unsetenv("DOSDEV_THEME");
    fresh();
    run_app("<Alt-X>");
    CHECK(t_pal_calls == 0 && tk_theme == 0, "outside DOSDev: theme 0, and the colours are never changed");
    CHECK(tk_attr[TK_A_TEXT] == 0x1E && tk_attr[TK_A_MENU] == 0x70 && tk_attr[TK_A_MENUHOT] == 0x74
          && tk_attr[TK_A_DIALOGHOT] == 0x7E && tk_attr[TK_A_LISTSEL] == 0x2F,
          "...Borland blue: DE's and DS's colours for each role");
    CHECK(!tk_in_dosdev(), "tk_in_dosdev: not inside DOSDev");
    fresh();
    setenv("DOSDEV_PALETTE", PAL_MIDNIGHT, 1);
    run_app("<Alt-X>");
    CHECK(tk_in_dosdev() && t_pal_calls == 2 && t_pal_restores == 1 && !t_pal_set && pal_is(PAL_MIDNIGHT),
          "DOSDev's palette: set once at the start, put back once at the end");
    CHECK(tk_attr[TK_A_DIALOGHOT] == 0x74 && tk_attr[TK_A_MARKWARN] == 0x60, "...a dark palette takes the dark row's roles");
    fresh();
    setenv("DOSDEV_PALETTE", PAL_PAPER, 1);
    run_app("<Alt-X>");
    CHECK(tk_attr[TK_A_COMMENT] == 0x18 && tk_attr[TK_A_ERROR] == 0x41, "...a light one (Paper) the light row's");
    fresh();
    setenv("DOSDEV_PALETTE", PAL_BORLAND, 1);
    run_app("<Alt-X>");
    CHECK(t_pal_calls == 0, "DOSDev in Borland blue: the PC's own colours are left alone");
    fresh();
    setenv("DOSDEV_PALETTE", "12345", 1);
    run_app("<Alt-X>");
    CHECK(t_pal_calls == 0, "a DOSDEV_PALETTE too short is not used");
    fresh();
    setenv("DOSDEV_PALETTE", PAL_MIDNIGHT "0", 1);
    run_app("<Alt-X>");
    CHECK(t_pal_calls == 0, "...nor one too long");
    fresh();
    strcpy(bad, PAL_MIDNIGHT);
    bad[40] = 'g';
    setenv("DOSDEV_PALETTE", bad, 1);
    run_app("<Alt-X>");
    CHECK(t_pal_calls == 0 && tk_attr[TK_A_TEXT] == 0x1E, "...nor one with a character that isn't a hex digit: Borland blue");
    unsetenv("DOSDEV_PALETTE");

    open_screen();
    tk_theme_set(2);
    CHECK(tk_theme == 2 && t_pal_set && pal_is(PAL_MIDNIGHT) && !strcmp(tk_theme_name[2], "Midnight")
          && !strcmp(tk_theme_id[2], "midnight"), "tk_theme_set(2): Midnight's colours");
    tk_theme_set(1);
    CHECK(tk_theme == 1 && !t_pal_set && t_pal_restores == 1, "...Borland blue puts back the colours TK found");
    tk_theme_set(99);
    CHECK(tk_theme == 0, "...a number out of range is theme 0");
    close_screen();
    setenv("DOSDEV_THEME", "midnight", 1);
    CHECK(tk_in_dosdev(), "DOSDEV_THEME alone also says DOSDev");
    unsetenv("DOSDEV_THEME");
}

/* Two characters: C6h and B5h, a picture each, of 16 and 8 rows. */
static const unsigned char codes2[2] = { 0xC6, 0xB5 };
static unsigned char dots16[32], dots8[16];

static void test_shapes(void)
{
    char name[20];
    int i;
    puts("Character shapes, and names that hold their codes");
    for (i = 0; i < 32; i++)
        dots16[i] = (unsigned char)i;
    for (i = 0; i < 16; i++)
        dots8[i] = (unsigned char)(100 + i);
    open_screen();
    CHECK(tk_shapes(codes2, 2, dots16, dots8) == -1 && !tk_shapes_on() && tk_safe(0xC6) == 0xC6,
          "a display that can't take shapes: -1, and every character drawn as it is");
    close_screen();

    open_screen();
    t_shapes_ok = 1;
    CHECK(tk_shapes(codes2, 2, dots16, dots8) == 0 && tk_shapes_on() && t_shape_n == 2 && t_shape_height == 16
          && t_shape_dots[17] == 17, "a VGA: the 16-row shapes, at 25 lines");
    CHECK(tk_safe(0xC6) == '.' && tk_safe(0xB5) == '.' && tk_safe('A') == 'A', "...tk_safe draws the two codes as '.'");
    strcpy(name, "\xC6" "F.TXT");
    tk_fill(0, 0, tk_rows, tk_cols, ' ', 0x07);
    tk_text(3, 0, name, 0x07, -1);
    tk_hot(4, 0, "~\xB5~X", 0x07, 0x0F);
    tk_put(5, 0, 0xC6, 0x07);
    tk_show(0, 0, 0);
    CHECK(t_char(3, 0) == '.' && t_char(4, 0) == '.' && t_char(5, 0) == 0xC6,
          "...tk_text and tk_hot draw them as '.'; tk_put, for the pictures, as they are");
    tk_lines(50);
    CHECK(tk_rows == 50 && t_shapes_live && t_shape_height == 8 && t_shape_dots[1] == 101 && t_shape_calls == 2,
          "50 lines: the shapes are given again, 8 rows high");
    tk_lines(25);
    CHECK(tk_rows == 25 && t_shape_height == 16 && t_shape_calls == 3, "...and back at 25, 16 rows high");
    tk_shapes_off();
    CHECK(!tk_shapes_on() && !t_shapes_live && tk_safe(0xC6) == 0xC6, "tk_shapes_off: the display's own shapes back");
    close_screen();

    open_screen();
    t_shapes_ok = 1;
    CHECK(tk_shapes(codes2, 0, dots16, dots8) == -1 && tk_shapes(codes2, 33, dots16, dots8) == -1 && !tk_shapes_on(),
          "no characters, or more than 32: -1");
    close_screen();
}

/* ---- starting, the main loop, the rows ---------------------------------------------- */

static void test_start(void)
{
    void (*h)(int), (*h0)(int);
    int r, c, ok;
    puts("Starting, the main loop, leaving");
    fresh();
    CHECK(run_app("<Alt-X>") == 0 && t_inits == 1 && t_dones == 1, "the screen is taken once and given back once");
    CHECK(tk_rows == 25 && tk_cols == 80 && t_shows >= 1 && draws >= 1, "...80 x 25, drawn before the first key");
    CHECK(t_has(0, " File  View  Help ") && t_attr(0, 1) == tk_attr[TK_A_MENUHOT] && t_attr(0, 2) == tk_attr[TK_A_MENU],
          "row 0 is the menu bar, each title's letter in the hot colour");
    CHECK(t_col(5, "the program") == 10, "the program's own drawing is there");
    CHECK(t_col(23, "left side") == 1 && t_col(23, "right side") == 79 - 10 && t_attr(23, 0) == tk_attr[TK_A_STATUS],
          "the status row, above the last");
    c = t_col(24, "F1 Help");
    CHECK(c == 1 && t_attr(24, c) == tk_attr[TK_A_STATUSKEY] && t_attr(24, c + 2) == tk_attr[TK_A_STATUS]
          && t_has(24, "Alt+X Exit"), "the key row: each key in the key colour, what it does in the row's");
    ok = 1;
    for (r = 1; r < 23; r++)
        for (c = 0; c < 80; c++)
            if (t_attr(r, c) != tk_attr[TK_A_TEXT])
                ok = 0;
    CHECK(ok, "between them, the desktop, in the text colour");
    CHECK(ncmds == 1 && cmds[0] == C_EXIT, "Alt+X, the key beside File > Exit, gives its command");

    fresh();
    tk_done();
    CHECK(t_dones == 0, "tk_done before tk_init does nothing");
    fresh();
    run_app("abc<Down><F12><Alt-X>");
    CHECK(t_extra == 0 && nseen == 5 && seen[0] == 'a' && seen[3] == TK_DOWN && seen[4] == TK_F12,
          "the program gets the keys that are not the menus' (Alt+X is File > Exit's, so not given to it)");
    fresh();
    t_init_fail = 1;
    h0 = signal(SIGSEGV, SIG_DFL);
    signal(SIGSEGV, h0);
    CHECK(run_app("") == -1 && t_shows == 0 && t_pal_calls == 0 && t_dones == 0,
          "a screen too small: tk_init answers -1, with nothing drawn or changed");
    h = signal(SIGSEGV, h0);
    CHECK(h == h0, "...and no crash handler set");
    fresh();
    tk_init(&app);
    h = signal(SIGINT, SIG_DFL);
    signal(SIGINT, h);
    CHECK(h == SIG_IGN, "while TK has the screen, SIGINT is ignored: Ctrl+C is a key, not a way to stop");
    tk_done();
    {
        /* in a child, so a SIGINT that is not ignored ends the child, not the tests */
        int st = 0;
        pid_t pid;
        fflush(stdout);
        pid = fork();
        if (pid == 0) {
            fresh();
            tk_init(&app);
            raise(SIGINT);
            tk_done();
            _exit(0);
        }
        waitpid(pid, &st, 0);
        CHECK(WIFEXITED(st) && WEXITSTATUS(st) == 0, "...raising it in a program that has TK's screen does nothing");
    }
    fresh();
    tk_init(&app);
    tk_done();
    h = signal(SIGINT, SIG_DFL);
    CHECK(h == SIG_DFL && t_dones == 1, "tk_done puts SIGINT back as it was, and is safe to call twice");
    h = signal(SIGSEGV, h0);
    CHECK(h == h0, "...and the crash handlers");

    fresh();
    t_batch = 1;
    run_app("abcdefgh<Alt-X>");
    CHECK(t_shows == 1, "keys typed ahead are all taken before the screen is drawn again");
}

static void test_rows(void)
{
    int c;
    char wide[100];
    puts("The status row and the key row");
    open_screen();
    tk_paint();
    tk_status("MAIN.C", "3 folders, 12 files");
    tk_show(0, 0, 0);
    c = t_col(23, "3 folders, 12 files");
    CHECK(t_col(23, "MAIN.C") == 1 && c + (int)strlen("3 folders, 12 files") == 79,
          "the status row: left text from column 1, right text ending one column from the edge");
    tk_status("a left text far too long to fit beside the right text on one row of eighty columns", "right side");
    tk_show(0, 0, 0);
    CHECK(t_has(23, "right side") && t_char(23, 79) == ' ', "...a long left text never covers the right one");
    memset(wide, 'R', 90);
    wide[90] = 0;
    tk_status("LEFT", wide);
    tk_show(0, 0, 0);
    CHECK(!t_has(23, "LEFT") && t_char(23, 1) == 'R' && t_char(23, 78) == 'R' && t_char(23, 79) == ' ',
          "...a right text longer than the row is cut, and the left one gives way");
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(!t_has(24, "F5 Five"), "a key row item whose shown hook says 0 is left out");
    f5_on = 1;
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(t_col(24, "F5 Five") > t_col(24, "F3 Open") && t_col(24, "Alt+X Exit") > t_col(24, "F5 Five"),
          "...and shown, in its place, when it says 1");
    close_screen();
    {
        static const TK_KeyItem many[] = {
            { "F1 Help", TK_F1, NULL }, { "F2 Two", TK_F2, NULL }, { "F3 Three", TK_F3, NULL }, { "F4 Four", TK_F4, NULL },
            { "F5 Five", TK_F5, NULL }, { "F6 Six", TK_F6, NULL }, { "F7 Seven", TK_F7, NULL }, { "F8 Eight", TK_F8, NULL },
            { "F9 Nine", TK_F9, NULL }, { "F10 Menu", TK_F10, NULL }, { "Alt+X Exit", TK_ALT | 'X', NULL }, { NULL, 0, NULL }
        };
        static const TK_App crowded = { menus, many, NULL, app_command, NULL };
        fresh();
        t_keys("<Alt-X>");
        tk_init(&crowded);
        tk_run();
        tk_done();
        CHECK(t_has(24, "F8 Eight") && !t_has(24, "F9") && !t_has(24, "Alt+X") && t_char(24, 79) == ' ',
              "key row items that don't fit are left out whole, not cut");
    }
}

static void test_key_and_mouse(void)
{
    int a, b, c, d, e, col;
    puts("Keys, the mouse, and the key row");
    fresh();
    a = tk_mouse_press(5, 5);
    b = tk_mouse_press(5, 5);
    c = tk_mouse_press(5, 5);
    t_ms += 500;
    d = tk_mouse_press(5, 5);
    e = tk_mouse_press(5, 6);
    CHECK(a == TK_PRESS && b == TK_DOUBLE, "a second press on the same cell soon after is a double press");
    CHECK(c == TK_PRESS && d == TK_PRESS && e == TK_PRESS,
          "...a third is single again, and so is one 400 ms later, or on another cell");

    fresh();
    run_app("<Alt-X>");
    col = t_col(24, "F3 Open");
    fresh();
    t_mouse(TK_PRESS, 24, col + 1);
    t_mouse(TK_RELEASE, 24, col + 1);
    run_app("<Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_OPEN && nseen == 1 && seen[0] == TK_MOUSE, "a press on F3 Open in the key row is F3, so File > Open");
    fresh();
    t_mouse(TK_PRESS, 24, col + 1);
    t_mouse(TK_PRESS, 24, col + 1);
    run_app("<Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_OPEN, "...a double press on it is one press, not two");
    fresh();
    t_mouse(TK_PRESS, 24, 79);
    run_app("<Alt-X>");
    CHECK(ncmds == 1 && seen[0] == TK_MOUSE, "a press on the key row past its items is a plain mouse event");
    fresh();
    grab_all = 1;
    run_app("<F3><Del><Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_OPEN && cmds[1] == C_EXIT && nseen == 1 && seen[0] == TK_DEL,
          "an item's F key and Alt key come before the program's key function, which can't switch them off; its Del goes to the program first");
    fresh();
    run_app("<Del><Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_DELETE && seen[0] == TK_DEL, "...and to the item when the program does not use them");
    fresh();
    run_app("<F7><Alt-X>");
    CHECK(ncmds == 1 && seen[0] == TK_F7, "an item that isn't shown: its key does nothing");
    fresh();
    secret_on = 1;
    run_app("<F7><Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_SECRET, "...shown, its key gives its command");
}

static void test_lines(void)
{
    puts("25 and 50 lines");
    open_screen();
    CHECK(tk_lines(50) == 50 && tk_rows == 50, "tk_lines(50): the screen has 50");
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(t_has(49, "F1 Help") && t_col(48, "left side") == 1 && t_has(0, "File"),
          "...the key row on row 49, the status row on 48, the bar on 0");
    CHECK(tk_lines(25) == 25 && tk_rows == 25, "...and back to 25");
    close_screen();
    open_screen();
    t_lines_ok = 0;
    CHECK(tk_lines(50) == 25 && tk_rows == 25, "a screen that can't: tk_lines says 25, and it stays so");
    close_screen();
    fresh();
    t_rows = 50;
    run_app("<Alt-X>");
    CHECK(t_has(49, "F1 Help") && t_lines_calls == 0, "TK started at 50 lines keeps them, changes nothing, and draws for them");
}

/* While a program runs: the screen gets 50 lines, as a program may leave. */
static void hook_50(const char *cmd)
{
    (void)cmd;
    t_rows = 50;
}

static void test_exec(void)
{
    char longcmd[200];
    puts("Running another program");
    open_screen();
    t_shapes_ok = 1;
    tk_shapes(codes2, 2, dots16, dots8);
    t_run_status = 7;
    CHECK(tk_exec("TOOL.EXE A B", TK_EXEC_PAUSE) == 7 && t_nruns == 1 && !strcmp(t_runs[0].cmd, "TOOL.EXE A B")
          && t_runs[0].flags == TK_EXEC_PAUSE, "tk_exec runs the command, with its flags, and returns its status");
    CHECK(!t_runs[0].shapes_live, "...with the display's own shapes");
    CHECK(t_shapes_live && t_shape_calls == 2, "...and gives the program's shapes again after");
    t_run_hook = hook_50;
    tk_exec("ODD.EXE", 0);
    CHECK(tk_rows == 25 && t_rows == 25, "...a program that leaves 50 lines: TK's 25 come back, and its cells");
    t_run_hook = NULL;
    memset(longcmd, 'x', 130);
    longcmd[130] = 0;
    CHECK(tk_exec(longcmd, 0) == -1 && t_nruns == 2, "a command longer than DOS takes: -1, and nothing run");
    close_screen();
}

/* ---- the ways out: a crash, and running out of memory -------------------------------- */
/* In a child process: TK takes the screen with DOSDev's colours and shapes
 * of its own, then the child dies as asked. The parent reads, through a
 * pipe, what was put back, and checks how the child ended. */
static int child_ending(int how, char *got, int size, int *status)
{
    int fd[2], n;
    pid_t pid;
    if (pipe(fd))
        return -1;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        struct rlimit no = { 0, 0 };
        setrlimit(RLIMIT_CORE, &no);
        close(fd[0]);
        if (!freopen("/dev/null", "w", stderr))
            _exit(9);
        fresh();
        setenv("DOSDEV_PALETTE", PAL_MIDNIGHT, 1);
        tk_init(&app);
        t_shapes_ok = 1;
        tk_shapes(codes2, 2, dots16, dots8);
        t_report_fd = fd[1];
        if (how == 0)
            tk_alloc(NULL, (size_t)-1 / 2);
        else
            raise(how);
        _exit(8);
    }
    close(fd[1]);
    n = 0;                             /* to the end: the child may write in pieces */
    for (;;) {
        int k = (int)read(fd[0], got + n, size - 1 - n);
        if (k <= 0)
            break;
        n += k;
    }
    close(fd[0]);
    got[n > 0 ? n : 0] = 0;
    waitpid(pid, status, 0);
    return n;
}

static void test_ways_out(void)
{
    static const int sigs[] = { SIGSEGV, SIGFPE, SIGABRT, SIGILL };
    static const char *const names[] = { "SIGSEGV", "SIGFPE", "SIGABRT", "SIGILL" };
    char got[64], what[120];
    int i, st = 0;
    puts("Every way out puts the screen back");
    fresh();
    t_shapes_ok = 1;
    setenv("DOSDEV_PALETTE", PAL_MIDNIGHT, 1);
    {
        int fd[2];
        long n;
        if (pipe(fd) == 0) {
            t_keys("<Alt-X>");
            tk_init(&app);
            tk_shapes(codes2, 2, dots16, dots8);
            t_report_fd = fd[1];
            tk_run();
            tk_done();
            t_report_fd = -1;
            close(fd[1]);
            n = read(fd[0], got, sizeof got - 1);
            close(fd[0]);
            got[n > 0 ? n : 0] = 0;
            CHECK(!strcmp(got, "SPD"), "leaving: the shapes, then the colours, then the screen, each once");
        }
    }
    unsetenv("DOSDEV_PALETTE");
    for (i = 0; i < 4; i++) {
        child_ending(sigs[i], got, sizeof got, &st);
        snprintf(what, sizeof what, "%s: the shapes, the colours and the screen put back, then the program ends by it",
                 names[i]);
        CHECK(!strcmp(got, "SPD") && WIFSIGNALED(st) && WTERMSIG(st) == sigs[i], what);
    }
    child_ending(0, got, sizeof got, &st);
    CHECK(!strcmp(got, "SPD") && WIFEXITED(st) && WEXITSTATUS(st) == 3,
          "out of memory: all put back, then the program ends with status 3");
    unsetenv("DOSDEV_PALETTE");
}

/* ---- the menu bar, from its table ---------------------------------------------------- */

static void test_menus(void)
{
    static const struct { const char *keys; int cmd; } v[] = {
        { "<Alt-F>o", C_OPEN }, { "<Alt-F>s", C_SAVE }, { "<Alt-F>x", C_EXIT }, { "<Alt-V>w", C_WRAP },
        { "<Alt-H>m", C_MANUAL }, { "<Alt-H>a", C_ABOUT }, { "<Alt-f>o", C_OPEN },
        { "<F10>\n\n", C_OPEN }, { "<F10><Down><Down>\n", C_SAVE }, { "<F10><Right><Right>\n<Down>\n", C_ABOUT },
        { "<F10><Left>\n\n", C_MANUAL }, { "<F10>h\n", C_MANUAL },
        { "<Alt-F><End>\n", C_EXIT }, { "<Alt-F><Down><End><Home>\n", C_OPEN },
        { "<Alt-F><Up>\n", C_EXIT }, { "<Alt-F><End><Down>\n", C_OPEN }, { "<Alt-F><Down><Down>\n", C_EXIT },
        { "<Alt-F><Right>\n", C_WRAP }, { "<Alt-F><Left>\n", C_MANUAL }, { "<Alt-F><Alt-H>\n", C_MANUAL },
        { "<F3>", C_OPEN }, { "<F2>", C_SAVE }, { "<F1>", C_MANUAL },
    };
    char what[200];
    int i, got, r, c;
    puts("The menu bar, from its table");
    for (i = 0; i < (int)(sizeof v / sizeof v[0]); i++) {
        got = command_of(v[i].keys);
        snprintf(what, sizeof what, "%s gives command %d (got %d)", v[i].keys, v[i].cmd, got);
        CHECK(got == v[i].cmd, what);
    }
    CHECK(command_of("<Alt-F><Esc>") == C_EXIT && command_of("<F10><Esc>") == C_EXIT && command_of("<Alt-F><F10>") == C_EXIT,
          "Esc or F10 closes the bar or a menu, choosing nothing");
    CHECK(command_of("<Alt-Q>") == C_EXIT && seen[0] == (TK_ALT | 'Q'), "Alt and a letter no title has goes to the program");

    fresh();
    run_app("<Alt-F><Snap><Esc><Alt-X>");
    t_use_snap();
    r = t_find("Open...");
    c = r > 0 ? t_col(r, "Open...") : -1;
    CHECK(r == 2 && c == 2 && t_has(r, "F3") && t_col(r, "F3") > c + 10, "Alt+F opens File under its title, F3 at Open's right");
    CHECK(t_attr(r, c) == tk_attr[TK_A_MENUSELHOT] && t_attr(r, c + 1) == tk_attr[TK_A_MENUSEL],
          "...its first item lit, its hot letter in the lit hot colour");
    CHECK(t_char(r + 2, 0) == TK_CH_LT && t_char(r + 2, 1) == TK_CH_H && t_has(r + 3, "Exit") && t_has(r + 3, "Alt+X"),
          "...a line between items, then Exit with Alt+X");
    CHECK(t_attr(r + 1, c) == tk_attr[TK_A_MENUHOT] && t_attr(0, 2) == tk_attr[TK_A_MENUSEL],
          "...the other items in the menu's colours, and File lit on the bar");
    CHECK(t_col(23, "left side") == 1, "...the program drawn beneath");
    fresh();
    run_app("<F10><Snap><Esc><Alt-X>");
    t_use_snap();
    CHECK(t_attr(0, 1) == tk_attr[TK_A_MENUSELHOT] && t_find("Open...") < 0, "F10 lights File on the bar, and opens no menu");

    fresh();
    run_app("<Alt-V><Snap><Esc><Alt-X>");
    t_use_snap();
    CHECK(t_find("Wrap lines") > 0 && t_find("Secret") < 0, "an item whose shown hook says 0 is left out");
    r = t_find("Wrap lines");
    CHECK(r > 0 && t_char(r, t_col(r, "Wrap") - 1) != TK_CH_TICK, "...an item not ticked has no tick");
    fresh();
    wrap_on = 1;
    secret_on = 1;
    run_app("<Alt-V><Snap><Esc><Alt-X>");
    t_use_snap();
    r = t_find("Wrap lines");
    CHECK(r > 0 && t_char(r, t_col(r, "Wrap") - 1) == TK_CH_TICK && t_find("Secret") > r && t_has(t_find("Secret"), "F7"),
          "...a ticked one has a tick before its label; a shown one is there, with its key");
}

static void test_menu_mouse(void)
{
    int f, v, col;
    puts("The menu bar and the mouse");
    fresh();
    run_app("<Alt-X>");
    f = t_col(0, "File");
    v = t_col(0, "View");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    t_keys("<Snap>");
    t_mouse(TK_PRESS, 3, f + 2);
    t_mouse(TK_RELEASE, 3, f + 2);
    run_app("<Alt-X>");
    CHECK(t_snap_has("Open...") && ncmds == 2 && cmds[0] == C_SAVE, "a press on File opens it; a press and release on Save chooses it");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_DRAG, 2, f + 2);
    t_mouse(TK_DRAG, 3, f + 2);
    t_mouse(TK_RELEASE, 3, f + 2);
    run_app("<Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_SAVE, "...pressing on File and letting go on Save chooses it too");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    run_app("<Snap><Esc><Alt-X>");
    CHECK(t_snap_has("Open...") && ncmds == 1, "a double press on File opens it once: the second press doesn't close it");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    t_wait(1000);
    t_mouse(TK_PRESS, 0, f);
    run_app("<Snap><Alt-X>");
    CHECK(!t_snap_has("Open...") && ncmds == 1, "...two single presses on it open it and close it");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    t_mouse(TK_PRESS, 0, v);
    t_keys("<Snap>");
    run_app("<Esc><Alt-X>");
    CHECK(t_snap_has("Wrap lines"), "with File open, a press on View opens View");
    fresh();
    t_mouse(TK_PRESS, 0, f);
    t_mouse(TK_RELEASE, 0, f);
    t_mouse(TK_PRESS, 15, 50);
    run_app("<Snap><Alt-X>");
    CHECK(!t_snap_has("Open...") && ncmds == 1, "a press outside an open menu closes it, choosing nothing");
    fresh();
    run_app("<Alt-X>");
    col = t_col(24, "F1 Help");
    fresh();
    t_keys("<Alt-F>");
    t_mouse(TK_PRESS, 24, col + 1);
    t_mouse(TK_PRESS, 24, col + 1);
    run_app("<Alt-X>");
    CHECK(ncmds == 1 && cmds[0] == C_EXIT, "with a menu open, a double click on F1 Help closes the menu and runs nothing");
    fresh();
    t_mouse(TK_PRESS, 24, col + 1);
    run_app("<Alt-X>");
    CHECK(ncmds == 2 && cmds[0] == C_MANUAL, "...while a single press on it gives F1");
}

/* ---- dialogs ---------------------------------------------------------------------------- */

static void test_message(void)
{
    int r, n, c;
    puts("A message, and a question");
    open_screen();
    t_keys("<Enter>");
    n = tk_message("About", "Hello 0.1");
    r = t_find("Hello 0.1");
    CHECK(n == 0 && r > 0 && r < 23, "Enter closes a message, answering 0; its text is in the middle");
    CHECK(t_has(r - 2, " About ") && t_find(" OK ") > r && t_has(0, "File") && t_has(23, "left side"),
          "...its title on the frame, OK below, the program beneath");
    c = t_col(r - 2, " About ");
    CHECK(t_attr(r - 2, c + 1) == tk_attr[TK_A_DIALOGFRAME] && t_attr(r, t_col(r, "Hello")) == tk_attr[TK_A_DIALOG],
          "...in the dialog's colours");
    t_keys("<Esc>");
    CHECK(tk_message("Note", "Esc") == -1, "Esc closes it, answering -1");
    t_mouse(TK_PRESS, 1, 1);
    t_keys("x<Down><Enter>");
    CHECK(tk_message("Note", "Other keys and presses outside do nothing") == 0 && t_kpos == t_nkeys,
          "other keys, and presses outside it, leave it open");
    t_keys("");
    tk_message("Long", "This message is long enough that it has to be wrapped onto more than one line of the box, at the spaces between its words.\nAnd a second paragraph.");
    t_use_snap();
    r = t_find("This message is long enough");
    CHECK(r > 0 && t_find("between its words.") > r && !t_has(r, "words.") && t_find("And a second") > r + 1,
          "a long text is wrapped at the spaces; a \\n starts a line");
    t_nkeys = t_kpos = t_extra = 0;

    t_keys("\n");
    CHECK(tk_ask("Replace", "ONE.TXT is already there.", "~R~eplace|~S~kip|Cancel", 2) == 2,
          "a question: Enter takes the button lit first");
    t_keys("<Snap>\n");
    tk_ask("Replace", "ONE.TXT is already there.", "~R~eplace|~S~kip|Cancel", 1);
    t_use_snap();
    r = t_find("Replace");
    r = t_find("Skip");
    c = t_col(r, "Skip");
    CHECK(r > 0 && t_attr(r, c) == tk_attr[TK_A_BUTTONSEL] && t_char(r, c - 2) == 0x10
          && t_attr(r, t_col(r, "Cancel")) == tk_attr[TK_A_LIST], "...the lit one has a mark at each end and its own colour");
    t_keys("<Right>\n");
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == 1, "...Right moves along the buttons");
    t_keys("<Left>\n");
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == 2, "...Left from the first goes round to the last");
    t_keys("<Tab><Tab><Shift-Tab>\n");
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == 1, "...and Tab and Shift+Tab do the same");
    t_keys("s");
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == 1, "...a button's hot letter chooses it");
    t_keys("<Esc>");
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == -1, "...Esc is -1");
    t_keys("<Snap><Esc>");
    tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0);
    t_use_snap();
    r = t_find("Cancel");
    c = t_col(r, "Cancel");
    t_mouse(TK_PRESS, r, c);
    CHECK(tk_ask("Q", "?", "~R~eplace|~S~kip|Cancel", 0) == 2, "...a press on a button chooses it");
    CHECK(tk_ask("Q", "?", "", 0) == -1, "...a question with no buttons is -1 at once");
    t_keys("<Snap>\n");
    tk_ask("Q", "?", "~1~|~2~|~3~|~4~|~5~|~6~|~7~|~8~|~9~|~A~", 0);
    CHECK(t_snap_has(" 8 ") && !t_snap_has(" 9 "), "...at most 8 buttons");
    close_screen();
}

/* The lesson of DS's final review: a double press must answer one box,
 * not two. */
static void test_dialog_double(void)
{
    int r, c, a, b;
    puts("Dialogs and a double press");
    open_screen();
    t_keys("<Snap><Esc>");
    tk_ask("Replace", "ONE.TXT is already there.", "~R~eplace|~S~kip", 1);
    t_use_snap();
    r = t_find("Replace ");
    r = t_find("Skip");
    c = t_col(r, "Replace");
    t_mouse(TK_PRESS, r, c);
    t_mouse(TK_RELEASE, r, c);
    t_mouse(TK_PRESS, r, c);
    t_mouse(TK_RELEASE, r, c);
    t_keys("<Snap>");
    a = tk_ask("Replace", "ONE.TXT is already there.", "~R~eplace|~S~kip", 1);
    b = tk_ask("Replace", "TWO.TXT is already there.", "~R~eplace|~S~kip", 1);
    CHECK(a == 0 && b == -1 && t_snap_has("TWO.TXT is already there."),
          "a double press on Replace answers the first question; the second waits for its own answer");
    t_keys("<Snap><Esc>");
    tk_message("One", "First");
    t_use_snap();
    r = t_find(" OK ");
    c = t_col(r, " OK ");
    t_mouse(TK_PRESS, r, c + 2);
    t_mouse(TK_PRESS, r, c + 2);
    a = tk_message("One", "First");
    b = tk_message("Two", "Second");
    CHECK(a == 0 && b == -1, "...and a double press on OK closes one message, not the next");
    close_screen();
}

static void test_input(void)
{
    char b[20];
    int r;
    puts("A line to type");
    open_screen();
    strcpy(b, "D:\\OLD");
    t_keys("new\n");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && !strcmp(b, "new"),
          "the first character typed replaces what was shown; Enter: 0");
    strcpy(b, "D:\\OLD");
    t_keys("<End>X<Left><Left><Bksp>\n");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && !strcmp(b, "D:\\ODX"), "...after a key that moves, typing edits it");
    strcpy(b, "abc");
    t_keys("<Home><Del>\n");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && !strcmp(b, "bc"), "...Home, then Del");
    strcpy(b, "abc");
    t_keys("<Bksp>z\n");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && !strcmp(b, "z"), "...Backspace first clears it all");
    strcpy(b, "abc");
    t_keys("<Esc>");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == -1, "Esc: -1");
    strcpy(b, "");
    t_keys("0123456789012345678901234\n");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && strlen(b) == sizeof b - 1, "it holds no more than max - 1 characters");
    strcpy(b, "here");
    t_keys("");
    tk_input("Go to", "Type a folder:", b, sizeof b);
    r = t_find("Type a folder:");
    CHECK(r > 0 && t_has(r + 1, "here") && t_has(r - 2, " Go to "), "the title on the frame, the label, then the line");
    CHECK(t_cursor == 1 && t_crow == r + 1 && t_attr(r + 1, t_col(r + 1, "here")) == tk_attr[TK_A_SELECT],
          "...the cursor on the line, and what is shown first lit");
    t_nkeys = t_kpos = t_extra = 0;
    strcpy(b, "");
    t_keys("<Snap><Esc>");
    tk_input("Go", "Folder:", b, sizeof b);
    t_use_snap();
    r = t_find("Cancel");
    t_mouse(TK_PRESS, r, t_col(r, "Cancel"));
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == -1, "a press on Cancel: -1");
    t_mouse(TK_PRESS, r, t_col(r, "OK"));
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0, "...on OK: 0");
    t_mouse(TK_PRESS, r, t_col(r, "OK"));
    t_mouse(TK_PRESS, r, t_col(r, "OK"));
    strcpy(b, "x");
    t_keys("<Esc>");
    CHECK(tk_input("Go", "Folder:", b, sizeof b) == 0 && tk_input("Go", "Folder:", b, sizeof b) == -1,
          "...and a double press on OK answers one box only");
    {
        /* two fields in one dialog, as TOUR.md's exercise builds one */
        char one[10] = "ab", two[10] = "";
        TK_Field f1 = { one, sizeof one, 0, 0, 0, 0, 0, 0 }, f2 = { two, sizeof two, 0, 0, 0, 0, 0, 0 };
        int x1, x2;
        tk_paint();
        x1 = tk_field_draw(&f1, 5, 10, 8);
        x2 = tk_field_draw(&f2, 7, 10, 8);
        tk_show(0, 0, 0);
        CHECK(x1 == 12 && x2 == 10 && t_col(5, "ab") == 10 && t_attr(5, 10) == tk_attr[TK_A_SELECT]
              && t_attr(7, 10) == tk_attr[TK_A_INPUT], "tk_field_draw: a field, its cursor after what it holds");
        tk_field_key(&f1, 'x');
        tk_field_key(&f1, 'y');
        tk_field_key(&f1, TK_LEFT);
        tk_field_key(&f1, 'z');
        CHECK(!strcmp(one, "xzy") && !tk_field_key(&f1, TK_ENTER) && !tk_field_key(&f1, TK_TAB),
              "tk_field_key edits it, and leaves Enter and Tab to the dialog");
        for (r = 0; r < 12; r++)
            tk_field_key(&f2, 'a' + r);
        tk_paint();
        x2 = tk_field_draw(&f2, 7, 10, 8);
        tk_show(0, 0, 0);
        CHECK(strlen(two) == 9 && x2 == 17 && t_char(7, 17) == ' ' && t_char(7, 16) == 'i',
              "...it holds max - 1, and scrolls so the cursor stays in it");
        tk_mouse.event = TK_PRESS;
        tk_mouse.row = 5;
        tk_mouse.col = 11;
        CHECK(tk_field_key(&f1, TK_MOUSE) && f1.pos == 1, "...a press on it puts the cursor there");
    }
    close_screen();
}

static const char *const fruit[] = { "Apple", "Banana", "Cherry", "Damson", "Elder" };

static void test_pick(void)
{
    int r;
    puts("A list to pick from");
    open_screen();
    t_keys("<Down><Down>\n");
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == 2, "Down, Down, Enter: the third");
    t_keys("\n");
    CHECK(tk_pick("Fruit", fruit, 5, 3, 3, 10) == 3, "...item sel lit first");
    t_keys("<End><Up>\n");
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == 3, "...End, Up");
    t_keys("d");
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == 3, "...a letter takes the item starting with it");
    t_keys("<Esc>");
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == -1 && tk_pick("Fruit", fruit, 0, 0, 3, 10) == -1, "...Esc, or no items: -1");
    t_keys("<Snap><Esc>");
    tk_pick("Fruit", fruit, 5, 1, 3, 10);
    t_use_snap();
    r = t_find("Cherry");
    CHECK(r == 6 && t_col(3, " Fruit ") > 10 && t_attr(5, 12) == tk_attr[TK_A_LISTSEL] && t_attr(r, 12) == tk_attr[TK_A_DIALOG],
          "...a box at the row and column given, the lit item in the list's colour");
    t_mouse(TK_PRESS, r, 13);
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == 2, "a press on an item takes it");
    t_mouse(TK_PRESS, 20, 70);
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == -1, "...a press outside the box is -1");
    t_mouse(TK_PRESS, r, 13);
    t_mouse(TK_PRESS, r, 13);
    t_keys("<Esc>");
    CHECK(tk_pick("Fruit", fruit, 5, 0, 3, 10) == 2 && tk_pick("Fruit", fruit, 5, 0, 3, 10) == -1,
          "...a double press on an item answers one list, not the next");
    t_keys("<Snap><Esc>");
    tk_pick("Fruit", fruit, 5, 0, -1, -1);
    t_use_snap();
    CHECK(t_find("Apple") > 5 && t_col(t_find("Apple"), "Apple") > 30, "r and c below 0: centred");
    close_screen();
}

static const char *const book[] = {
    "The Test Manual",
    "",
    "This manual has two topics.",
    "It is for the tests.",
    "",
    "Moving",
    "------",
    "",
    "Up and Down move.",
    "",
    "Leaving",
    "-------",
    "Alt+X leaves.",
    "",
    NULL
};

static void test_manual(void)
{
    puts("A manual");
    open_screen();
    t_keys("<Snap><Esc>");
    tk_manual(book, NULL);
    CHECK(t_snap_has(" The Test Manual ") && t_snap_has("This manual has two topics.") && t_snap_has("It is for the tests."),
          "the contents: the title, then the first paragraph");
    CHECK(t_snap_has(" 1  Moving ") && t_snap_has(" 2  Leaving "), "...then the topics, numbered");
    t_keys("\n<Snap><Esc><Esc>");
    tk_manual(book, NULL);
    CHECK(t_snap_has("Moving  (1 of 2)") && t_snap_has("Up and Down move.") && !t_snap_has("Alt+X leaves."),
          "Enter shows the first topic, and only it");
    t_keys("<Down>\n<Snap><Esc><Esc>");
    tk_manual(book, NULL);
    CHECK(t_snap_has("Leaving  (2 of 2)") && t_snap_has("Alt+X leaves."), "...Down, Enter the second");
    t_keys("\n<Right><Snap><Left><Esc><Snap><Esc>");
    tk_manual(book, NULL);
    CHECK(t_snap_has(" 1  Moving ") && t_find("Leaving  (2") < 0, "...Right goes to the next topic; Esc back to the contents");
    t_keys("<Snap><Esc><Esc>");
    tk_manual(book, "Leaving");
    CHECK(t_snap_has("Leaving  (2 of 2)"), "a topic asked for by its title opens at once");
    t_keys("");
    tk_manual(book, NULL);
    CHECK(t_extra == 1, "Esc closes it");
    close_screen();
}

/* The list in a window: labels for it. */
static char list_names[60][16];
static const char *list_label(int i, void *ctx)
{
    (void)ctx;
    return list_names[i];
}

static void test_list(void)
{
    TK_List l;
    int i, r;
    puts("A list in a window");
    for (i = 0; i < 60; i++)
        snprintf(list_names[i], sizeof list_names[i], "ITEM%02d", i);
    open_screen();
    memset(&l, 0, sizeof l);
    l.n = 60;
    tk_paint();
    tk_list_draw(&l, 2, 1, 10, 20, list_label, NULL, 1);
    tk_show(0, 0, 0);
    CHECK(t_col(2, "ITEM00") == 2 && t_has(11, "ITEM09") && !t_has(12, "ITEM10") && t_attr(2, 1) == tk_attr[TK_A_LISTSEL]
          && t_attr(3, 1) == tk_attr[TK_A_TEXT], "tk_list_draw: h rows of items, a space before each, the selection lit");
    CHECK(tk_list_key(&l, TK_DOWN) == TK_USED && l.cur == 1 && tk_list_key(&l, TK_END) == TK_USED && l.cur == 59,
          "Down and End move the selection");
    tk_list_draw(&l, 2, 1, 10, 20, list_label, NULL, 0);
    tk_show(0, 0, 0);
    CHECK(l.top == 50 && t_has(11, "ITEM59") && t_attr(11, 1) == tk_attr[TK_A_SELECT],
          "...the list scrolls to keep it in view; without the focus it is lit more quietly");
    tk_list_key(&l, TK_PGUP);
    CHECK(l.cur == 50, "PgUp goes up a page");
    tk_list_key(&l, TK_HOME);
    CHECK(l.cur == 0 && tk_list_key(&l, TK_UP) == TK_USED && l.cur == 0, "Home, and Up at the top stays");
    CHECK(tk_list_key(&l, TK_ENTER) == TK_CHOSEN && tk_list_key(&l, 'x') == 0, "Enter is TK_CHOSEN; other keys are not the list's");
    tk_list_draw(&l, 2, 1, 10, 20, list_label, NULL, 1);
    tk_mouse.event = TK_WHEEL;
    tk_mouse.row = 5;
    tk_mouse.col = 5;
    tk_mouse.wheel = 1;
    CHECK(tk_list_key(&l, TK_MOUSE) == TK_USED && l.top == 3 && l.cur == 3, "the wheel scrolls by 3, keeping the selection in view");
    tk_mouse.event = TK_PRESS;
    tk_mouse.row = 6;
    tk_mouse.col = 5;
    tk_mouse_presses++;
    CHECK(tk_list_key(&l, TK_MOUSE) == TK_USED && l.cur == l.top + 4, "a press on a row selects it");
    tk_mouse.event = TK_DOUBLE;
    tk_mouse_presses++;
    CHECK(tk_list_key(&l, TK_MOUSE) == TK_CHOSEN, "...a double press on it, whose first press was the list's, chooses it");
    tk_mouse_presses += 2;             /* a press elsewhere (a dialog's), then the second of a double one */
    CHECK(tk_list_key(&l, TK_MOUSE) == TK_USED, "...one whose first press was not the list's only selects");
    tk_mouse.event = TK_PRESS;
    tk_mouse.row = 20;
    CHECK(tk_list_key(&l, TK_MOUSE) == 0, "a press outside the list is not the list's");
    memset(&l, 0, sizeof l);
    CHECK(tk_list_key(&l, TK_DOWN) == TK_USED && l.cur == 0 && tk_list_key(&l, TK_ENTER) == 0,
          "an empty list: moving does nothing, and Enter chooses nothing");
    close_screen();
    (void)r;
}

/* While the program's shapes are on, a character that is one of their
 * codes is never drawn as itself by TK: the shapes would make a name that
 * holds one look like a picture. */
static int stray_codes(void)
{
    int r, c, n = 0;
    for (r = 0; r < t_rows; r++)
        for (c = 0; c < t_cols; c++)
            if ((t_snap[r * t_cols + c] & 0xFF) == 0xC6 || (t_snap[r * t_cols + c] & 0xFF) == 0xB5)
                n++;
    return n;
}

static void test_safe(void)
{
    static const char *const odd[] = { "\xC6" "F.TXT", "B\xB5" };
    static const char *const odd_book[] = { "Odd \xC6", "", "\xB5 in a line.", "", "T\xC6pic", "-----", "x\xB5y", NULL };
    char b[20];
    int bad = 0, i;
    TK_List l;
    puts("Names holding a picture's code");
    open_screen();
    t_shapes_ok = 1;
    tk_shapes(codes2, 2, dots16, dots8);
    for (i = 0; i < 7; i++) {
        t_snapped = 0;
        switch (i) {
        case 0: t_keys("<Snap><Esc>"); tk_message("\xC6", "Delete \xC6" "F.TXT?"); break;
        case 1: t_keys("<Snap><Esc>"); tk_ask("\xB5", "\xC6?", "~\xC6~|\xB5", 0); break;
        case 2: strcpy(b, "\xC6" "F"); t_keys("<Snap><Esc>"); tk_input("\xC6", "\xB5:", b, sizeof b); break;
        case 3: strcpy(b, "\xC6" "F"); t_keys("<Right><Snap><Esc>"); tk_input("\xC6", "\xB5:", b, sizeof b); break;
        case 4: t_keys("<Snap><Esc>"); tk_pick("\xC6", odd, 2, 0, 3, 3); break;
        case 5: t_keys("<Snap>\n<Snap><Esc><Esc>"); tk_manual(odd_book, NULL); break;
        case 6:
            memset(&l, 0, sizeof l);
            l.n = 2;
            tk_paint();
            tk_window(2, 2, 6, 30, "\xC6", 1);
            tk_list_draw(&l, 3, 3, 4, 28, list_label, NULL, 1);
            strcpy(list_names[0], odd[0]);
            tk_list_draw(&l, 3, 3, 4, 28, list_label, NULL, 1);
            tk_status("\xC6", "\xB5");
            tk_show(0, 0, 0);
            t_use_snap();
            memcpy(t_snap, t_screen, sizeof t_snap);
            t_snapped = 1;
            break;
        }
        if (!t_snapped || stray_codes()) {
            printf("  (in case %d)\n", i);
            bad = 1;
        }
    }
    CHECK(!bad, "with shapes on, the codes are drawn as '.' in messages, questions, inputs, lists, the manual, the rows");
    close_screen();
}

/* ---- files and folders ------------------------------------------------------------------- */
/* The tree, under the work folder, each top folder a drive:
 *   C/AUTOEXEC.BAT
 *   D/PROJ/  LIBS/UTIL.C, SUB/, GFX.C (212 bytes), lower.c, MAIN.C (9,214),
 *            README.TXT, .hidden
 *   E/       (empty) */
static char work[200];

static char *at(const char *rel)
{
    static char p[2][400];
    static int which;
    which = !which;
    snprintf(p[which], sizeof p[which], "%s/%s", work, rel);
    return p[which];
}

static void make_file(const char *rel, long size)
{
    FILE *f = fopen(at(rel), "wb");
    long i;
    for (i = 0; f && i < size; i++)
        fputc('x', f);
    if (f)
        fclose(f);
}

static char *read_file(const char *rel)
{
    static char s[4000];
    FILE *f = fopen(at(rel), "rb");
    size_t n = 0;
    if (f) {
        n = fread(s, 1, sizeof s - 1, f);
        fclose(f);
    }
    s[n] = 0;
    return s;
}

static void make_tree(void)
{
    static const char *const dirs[] = { "C", "D", "E", "D/PROJ", "D/PROJ/LIBS", "D/PROJ/SUB" };
    int i;
    for (i = 0; i < 6; i++)
        mkdir(at(dirs[i]), 0755);
    make_file("C/AUTOEXEC.BAT", 10);
    make_file("D/PROJ/LIBS/UTIL.C", 5);
    make_file("D/PROJ/GFX.C", 212);
    make_file("D/PROJ/lower.c", 1);
    make_file("D/PROJ/MAIN.C", 9214);
    make_file("D/PROJ/README.TXT", 30);
    make_file("D/PROJ/.hidden", 2);
}

static void test_files(void)
{
    TK_Entry *e, one;
    char p[TK_PATH], letters[27];
    int n, ok;
    puts("Files and folders");
    CHECK(tk_dir_read("D:\\PROJ", &e, &n, 0) == 0 && n == 6, "tk_dir_read: the entries, hidden ones left out");
    ok = n == 6 && !strcmp(e[0].name, "LIBS") && !strcmp(e[1].name, "SUB") && !strcmp(e[2].name, "GFX.C")
         && !strcmp(e[3].name, "lower.c") && !strcmp(e[4].name, "MAIN.C") && !strcmp(e[5].name, "README.TXT");
    CHECK(ok && (e[0].attr & TK_FA_DIR) && e[4].size == 9214, "...folders first, then names in any capitals, with sizes");
    free(e);
    CHECK(tk_dir_read("D:\\PROJ", &e, &n, TK_DIR_HIDDEN) == 0 && n == 7 && !strcmp(e[2].name, ".hidden")
          && (e[2].attr & TK_FA_HIDDEN), "...TK_DIR_HIDDEN: hidden ones too");
    free(e);
    CHECK(tk_dir_read("D:\\PROJ", &e, &n, TK_DIR_FILES) == 0 && n == 4 && !strcmp(e[0].name, "GFX.C"),
          "...TK_DIR_FILES: files only");
    free(e);
    CHECK(tk_dir_read("D:\\NOPE", &e, &n, 0) == -1 && e == NULL && n == 0, "...a folder that can't be read: -1, nothing");
    CHECK(tk_dir_read("E:\\", &e, &n, 0) == 0 && n == 0, "...an empty one: 0, and no entries");
    free(e);
    CHECK(tk_stat("D:\\PROJ\\GFX.C", &one) == 0 && one.size == 212 && !strcmp(one.name, "GFX.C")
          && tk_stat("D:\\PROJ\\NONE.C", &one) == -1, "tk_stat: one entry, or -1");
    CHECK(tk_drives(letters) == 3 && !strcmp(letters, "CDE"), "tk_drives: the drives there are");
    tk_parent("D:\\A\\B", p);
    CHECK(!strcmp(p, "D:\\A"), "tk_parent: D:\\A\\B is in D:\\A");
    tk_parent("D:\\A", p);
    CHECK(!strcmp(p, "D:\\"), "...D:\\A in D:\\");
    tk_parent("D:\\", p);
    CHECK(!strcmp(p, "D:\\") && tk_is_root("D:\\") && !tk_is_root("D:\\A"), "...a root gives itself");
    tk_join("D:\\A", "X.C", p);
    CHECK(!strcmp(p, "D:\\A\\X.C"), "tk_join puts a \\ between");
    tk_join("D:\\", "X.C", p);
    CHECK(!strcmp(p, "D:\\X.C") && !strcmp(tk_base_name("D:\\A\\X.C"), "X.C") && !strcmp(tk_base_name("D:X.C"), "X.C"),
          "...but not after a root's; tk_base_name is the last part");
    if (chdir(at("D/PROJ")) == 0) {
        tk_cwd(p);
        CHECK(!strcmp(p, "D:\\PROJ"), "tk_cwd: the current folder as a path");
    }
    make_file("D/PROJ/A.TMP", 3);
    make_file("D/PROJ/B.TMP", 4);
    CHECK(tk_rename("D:\\PROJ\\A.TMP", "D:\\PROJ\\B.TMP") == -1 && !strcmp(read_file("D/PROJ/B.TMP"), "xxxx"),
          "tk_rename never replaces a file that is there");
    CHECK(tk_remove("D:\\PROJ\\B.TMP") == 0 && tk_rename("D:\\PROJ\\A.TMP", "D:\\PROJ\\B.TMP") == 0
          && !strcmp(read_file("D/PROJ/B.TMP"), "xxx"), "...and renames when the name is free");
    tk_remove("D:\\PROJ\\B.TMP");
    {
        FILE *f = tk_fopen("D:\\PROJ\\MAIN.C", "rb");
        CHECK(f != NULL && tk_fopen("Q:\\NO.TXT", "rb") == NULL, "tk_fopen opens a file by its TK path");
        if (f)
            fclose(f);
    }
}

static void test_picker(void)
{
    char out[TK_PATH];
    int r, st;
    puts("The file picker");
    open_screen();
    strcpy(out, "unchanged");
    t_keys("<Snap><Down><Down>\n");
    st = tk_pick_file("Open a file", "D:\\PROJ", out, 0);
    CHECK(t_snap_has(" Open a file ") && t_snap_has("D:\\PROJ") && t_snap_has(" ..") && t_snap_has(" LIBS\\")
          && t_snap_has(" MAIN.C") && !t_snap_has(".hidden"), "it shows the folder: .., its folders with a \\, its files");
    CHECK(st == 0 && !strcmp(out, "D:\\PROJ\\GFX.C"), "the first entry after .. lit; Down twice and Enter: GFX.C, with its whole path");
    t_keys("m\n");
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, 0) == 0 && !strcmp(out, "D:\\PROJ\\MAIN.C"), "a letter goes to the next name with it");
    t_keys("\n<Snap>\n");
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, 0) == 0 && !strcmp(out, "D:\\PROJ\\LIBS\\UTIL.C") && t_snap_has("D:\\PROJ\\LIBS"),
          "Enter on a folder goes in");
    t_keys("<Up>\n<Down><Down>\n");
    CHECK(tk_pick_file("Open", "D:\\PROJ\\LIBS", out, 0) == 0 && !strcmp(out, "D:\\PROJ\\GFX.C"),
          "...Enter on .. goes up, with the folder it came from lit");
    strcpy(out, "same");
    t_keys("<Bksp><Snap><Esc>");
    st = tk_pick_file("Open", "D:\\PROJ\\LIBS", out, 0);
    CHECK(st == -1 && !strcmp(out, "same") && t_snap_has(" LIBS\\") && !t_snap_has("D:\\PROJ\\LIBS"),
          "Backspace goes up too; Esc is -1, and out is left as it was");
    close_screen();

    open_screen();
    t_keys("<Up>\n<Snap>c\n\n");
    st = tk_pick_file("Open", "D:\\", out, 0);
    CHECK(t_snap_has(" C:") && t_snap_has(" D:") && t_snap_has(" E:"), "at a root, .. is the list of drives");
    CHECK(st == 0 && !strcmp(out, "C:\\AUTOEXEC.BAT"), "...a drive goes to its root");
    strcpy(t_dir_fail, "D:\\PROJ\\SUB");
    t_keys("<Down>\n<Snap>\n<Esc>");
    st = tk_pick_file("Open", "D:\\PROJ", out, 0);
    CHECK(st == -1 && t_snap_has("D:\\PROJ\\SUB can't be read."), "a folder that can't be read: a message, and the picker stays");
    t_dir_fail[0] = 0;
    t_keys("<Snap><Esc>");
    tk_pick_file("Open", "D:\\NOPE", out, 0);
    CHECK(t_snap_has("D:\\ ") && t_snap_has(" PROJ\\"), "a start folder that can't be read: its drive's root");
    close_screen();

    open_screen();
    t_keys("<Snap><Esc>");
    tk_pick_file("Open", "D:\\PROJ", out, 0);
    t_use_snap();
    r = t_find(" GFX.C");
    t_mouse(TK_PRESS, r, 20);
    t_mouse(TK_PRESS, r, 20);
    CHECK(r > 0 && tk_pick_file("Open", "D:\\PROJ", out, 0) == 0 && !strcmp(out, "D:\\PROJ\\GFX.C"),
          "a double press on a file chooses it");
    tk_mouse_press(r, 20);             /* a press that was not the picker's, as one closing a menu */
    t_mouse(TK_PRESS, r, 20);
    t_keys("<Esc>");
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, 0) == -1, "...but not when its first press was not the picker's");
    t_wait(1000);
    t_mouse(TK_PRESS, r, 20);
    r = t_find("Cancel");
    t_mouse(TK_PRESS, r, t_col(r, "Open") + 1);
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, 0) == 0 && !strcmp(out, "D:\\PROJ\\GFX.C"), "a press, then Open: that file");
    t_mouse(TK_PRESS, r, t_col(r, "Cancel") + 1);
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, 0) == -1, "...Cancel: -1");
    close_screen();
}

static void write_text(const char *rel, const char *text)
{
    FILE *f = fopen(at(rel), "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

static void test_ini(void)
{
    TK_Ini ini = { 0 };
    const char *s;
    puts("Settings files");
    mkdir(at("C/CFG"), 0755);
    write_text("C/CFG/T.INI", "# my settings\r\nicons = yes\r\n\r\n[Colours]\r\nTheme = midnight\r\nodd line\r\n"
               "theme =  paper  \r\n\r\n[other]\r\nx=1\r\n");
    CHECK(tk_ini_load(&ini, "C:\\CFG\\T.INI") == 0 && ini.n == 10, "tk_ini_load keeps every line");
    s = tk_ini_get(&ini, NULL, "ICONS");
    CHECK(s && !strcmp(s, "yes"), "tk_ini_get: a key in any capitals");
    s = tk_ini_get(&ini, "colours", "theme");
    CHECK(s && !strcmp(s, "paper"), "...in a section, the last line for it, without the spaces around");
    CHECK(!tk_ini_get(&ini, "other", "theme") && !tk_ini_get(&ini, NULL, "none") && !tk_ini_get(&ini, "nowhere", "x"),
          "...NULL when there is none");
    tk_ini_set(&ini, "COLOURS", "theme", "solar");
    tk_ini_set(&ini, "other", "y", "2");
    tk_ini_set(&ini, "new", "a", "1");
    tk_ini_set(&ini, NULL, "lines", "50");
    tk_ini_set(&ini, NULL, "icons", "no");
    CHECK(tk_ini_save(&ini, "C:\\CFG\\T.INI") == 0, "tk_ini_save: 0");
    s = read_file("C/CFG/T.INI");
    CHECK(!strcmp(s, "# my settings\r\nicons = no\r\nlines = 50\r\n\r\n[Colours]\r\nTheme = solar\r\nodd line\r\n"
                  "theme = solar\r\n\r\n[other]\r\nx=1\r\ny = 2\r\n[new]\r\na = 1\r\n"),
          "...every line of a key changed, new keys at the end of their section, a new section at the end, the rest as it was");
    CHECK(access(at("C/CFG/TK$INI.TMP"), F_OK) != 0, "...and no temporary file left");
    tk_ini_free(&ini);
    CHECK(ini.n == 0 && ini.line == NULL, "tk_ini_free empties it");
    CHECK(tk_ini_load(&ini, "C:\\CFG\\T.INI") == 0 && !strcmp(tk_ini_get(&ini, "new", "a"), "1"), "the file reads back");
    CHECK(tk_ini_save(&ini, "C:\\NOPE\\T.INI") == -1, "a file that can't be written: -1");
    tk_ini_free(&ini);
    CHECK(tk_ini_load(&ini, "C:\\CFG\\NONE.INI") == -1 && ini.n == 0, "a file that isn't there: -1, and empty");
    tk_ini_set(&ini, NULL, "k", "v");
    CHECK(tk_ini_save(&ini, "C:\\CFG\\NONE.INI") == 0 && !strcmp(read_file("C/CFG/NONE.INI"), "k = v\r\n"),
          "...which can be filled and written");
    tk_ini_free(&ini);
    write_text("C/CFG/LF.INI", "a = 1\nb = 2");
    CHECK(tk_ini_load(&ini, "C:\\CFG\\LF.INI") == 0 && ini.n == 2 && !strcmp(tk_ini_get(&ini, NULL, "b"), "2"),
          "lines ending in LF alone, and a last line with no end, are read too");
    tk_ini_free(&ini);
}


/* ---- the review of 0.1: each finding, tested ------------------------------------------ */

static void test_long_paths(void)
{
    char d[300], rel[600], tk[400], out[TK_PATH], p[TK_PATH];
    int st;
    puts("Paths too long for TK");
    CHECK(tk_join("D:\\A", "B.C", p) == 0 && !strcmp(p, "D:\\A\\B.C"), "tk_join: 0 when the path fits");
    memset(d, 'a', 250);
    d[250] = 0;
    snprintf(tk, sizeof tk, "D:\\%s", d);
    CHECK(tk_join(tk, "abcdefghij.txt", p) == -1 && strlen(p) == TK_PATH - 1, "...-1 when it does not (out cut at TK_PATH - 1)");
    memset(d, 'a', 240);
    d[240] = 0;
    snprintf(rel, sizeof rel, "D/%s", d);
    mkdir(at(rel), 0755);
    snprintf(rel, sizeof rel, "D/%s/abcdefghijklmnopqrstu.txt", d);
    make_file(rel, 1);
    snprintf(tk, sizeof tk, "D:\\%s", d);
    open_screen();
    strcpy(out, "same");
    t_keys("\n<Snap>\n<Esc>");
    st = tk_pick_file("Open", tk, out, 0);
    CHECK(st == -1 && !strcmp(out, "same") && t_snap_has("too long"),
          "the picker: a file whose path is too long is not returned; a message says so");
    close_screen();
    snprintf(rel, sizeof rel, "D/%s/abcdefghijklmnopqrstu.txt", d);
    unlink(at(rel));
    snprintf(rel, sizeof rel, "D/%s", d);
    rmdir(at(rel));
    {
        TK_Ini ini = { 0 };
        char path[TK_PATH];
        memset(path, 'b', 257);            /* "C:\bbb...b\X.INI": its folder is 252 characters */
        memcpy(path, "C:\\", 3);
        memcpy(path + 251, "\\X.INI", 7);
        tk_ini_set(&ini, NULL, "a", "1");
        CHECK(tk_ini_save(&ini, path) == -1, "tk_ini_save: a path whose temporary name won't fit: -1, nothing written");
        tk_ini_free(&ini);
    }
}

/* The child ends without tk_done; what was put back reaches the parent. */
static void test_atexit(void)
{
    char got[64];
    int fd[2], n = 0, st = 0, k;
    pid_t pid;
    puts("Ending without tk_done");
    if (pipe(fd))
        return;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        close(fd[0]);
        fresh();
        setenv("DOSDEV_PALETTE", PAL_MIDNIGHT, 1);
        tk_init(&app);
        t_shapes_ok = 1;
        tk_shapes(codes2, 2, dots16, dots8);
        t_report_fd = fd[1];
        exit(4);
    }
    close(fd[1]);
    while ((k = (int)read(fd[0], got + n, sizeof got - 1 - n)) > 0)
        n += k;
    close(fd[0]);
    got[n > 0 ? n : 0] = 0;
    waitpid(pid, &st, 0);
    CHECK(!strcmp(got, "SPD") && WIFEXITED(st) && WEXITSTATUS(st) == 4,
          "exit() without tk_done: the shapes, colours and screen are put back, once, and the status kept");
}

static void test_box_limits(void)
{
    char title[120], many[200];
    int r, c, left, right, i;
    puts("A message's limits");
    open_screen();
    t_keys("<Snap>\n");
    tk_message("A title that is much longer than the box it sits in, by far", "Short.");
    t_use_snap();
    r = t_find("A title that is much longer than the box it sits in, by far");
    c = t_col(r, "A title");
    for (left = c; left > 0 && t_char(r, left) != TK_CH_TLL; left--)
        ;
    for (right = c; right < 79 && t_char(r, right) != TK_CH_TRR; right++)
        ;
    CHECK(r > 0 && t_char(r, left) == TK_CH_TLL && t_char(r, right) == TK_CH_TRR && right > c + 58,
          "a long title: the box is made wide enough for it, inside the frame");
    memset(title, 'T', 100);
    title[100] = 0;
    t_keys("<Snap>\n");
    tk_message(title, "Short.");
    t_use_snap();
    r = t_find("TTTT");
    CHECK(r > 0 && t_has(r, "...") && t_char(r, 0) != 'T' && t_char(r, 79) != 'T' && t_char(r, 2) == TK_CH_TLL,
          "...one wider than the screen: the box as wide as the screen allows, the title cut with ...");
    many[0] = 0;
    for (i = 1; i <= 20; i++)
        snprintf(many + strlen(many), sizeof many - strlen(many), "Line %d\n", i);
    t_keys("<Snap>\n");
    tk_message("Many", many);
    CHECK(t_snap_has("Line 15") && !t_snap_has("Line 17") && t_snap_has("Line 16..."),
          "more than 16 lines on 25 rows (tk_rows - 9): the 16th ends with ..., and the rest is not shown");
    t_keys("<Snap>\n");
    tk_ask("Many", many, "~Y~es|~N~o", 0);
    CHECK(!t_snap_has("Line 17") && t_snap_has("Line 16..."), "...the same in a question");
    close_screen();
}

static void test_picker_hidden(void)
{
    char out[TK_PATH];
    puts("The file picker and hidden files");
    open_screen();
    t_keys("<Snap><Esc>");
    tk_pick_file("Open", "D:\\PROJ", out, 0);
    CHECK(!t_snap_has(".hidden"), "flags 0: hidden files are left out");
    t_keys("<Snap><Down><Down>\n");
    CHECK(tk_pick_file("Open", "D:\\PROJ", out, TK_DIR_HIDDEN) == 0 && t_snap_has(" .hidden") && !strcmp(out, "D:\\PROJ\\.hidden"),
          "TK_DIR_HIDDEN: they are shown, and can be chosen");
    t_keys("<Snap><Esc>");
    tk_pick_file("Open", "D:\\PROJ", out, TK_DIR_FILES);
    CHECK(t_snap_has(" LIBS\\"), "...TK_DIR_FILES is not passed on: the picker always shows its folders");
    close_screen();
}

static int tall_got;
static void tall_command(int cmd) { tall_got = cmd; }
static const TK_Item tall_items[] = {
    { "~A~1", "", 0, 1, NULL, NULL }, { "~B~2", "", 0, 2, NULL, NULL }, { "~C~3", "", 0, 3, NULL, NULL },
    { "~D~4", "", 0, 4, NULL, NULL }, { "~E~5", "", 0, 5, NULL, NULL }, { "~F~6", "", 0, 6, NULL, NULL },
    { "~G~7", "", 0, 7, NULL, NULL }, { "~H~8", "", 0, 8, NULL, NULL }, { "~I~9", "", 0, 9, NULL, NULL },
    { "~J~10", "", 0, 10, NULL, NULL }, { "~K~11", "", 0, 11, NULL, NULL }, { "~L~12", "", 0, 12, NULL, NULL },
    { "~M~13", "", 0, 13, NULL, NULL }, { "~N~14", "", 0, 14, NULL, NULL }, { "~O~15", "", 0, 15, NULL, NULL },
    { "~P~16", "", 0, 16, NULL, NULL }, { "~Q~17", "", 0, 17, NULL, NULL }, { "~R~18", "", 0, 18, NULL, NULL },
    { "~S~19", "", 0, 19, NULL, NULL }, { "~T~20", "", 0, 20, NULL, NULL }, { "~U~21", "", 0, 21, NULL, NULL },
    { "~V~22", "", 0, 22, NULL, NULL }, { "~W~23", "", 0, 23, NULL, NULL }, { "~X~24", "", 0, 24, NULL, NULL },
    { "~Y~25", "", TK_F9, 25, NULL, NULL }, TK_MENU_END
};
static const TK_Menu tall_menus[] = { { "~F~ile", tall_items }, { NULL, NULL } };
static const TK_App tall_app = { tall_menus, NULL, NULL, tall_command, NULL };

static void test_tall_menu(void)
{
    int r, ok;
    puts("A menu taller than the desktop");
    fresh();
    tk_init(&tall_app);
    t_keys("<Alt-F><End><Snap>\n");
    tk_handle(tk_key());
    t_use_snap();
    r = t_find("T20");
    ok = r == 21 && t_char(22, 0) == TK_CH_BL && t_find("U21") < 0;
    CHECK(ok && tall_got == 20, "at 25 lines: 20 items shown, the box above the status row; End takes the last shown");
    t_keys("<Alt-F>y<Esc>");
    tall_got = 0;
    tk_handle(tk_key());
    CHECK(tall_got == 0, "...an item not shown can't be chosen in the menu");
    t_keys("<F9>");
    tk_handle(tk_key());
    CHECK(tall_got == 25, "...but its key still works");
    tk_lines(50);
    t_keys("<Alt-F><End>\n");
    tk_handle(tk_key());
    CHECK(tall_got == 25, "at 50 lines all 25 fit");
    tk_done();
}

static void test_input_max(void)
{
    char b[4] = "abc", guard[4] = "xyz";
    puts("A line to type, with no room");
    open_screen();
    t_keys("q\n");
    CHECK(tk_input("Go", "Folder:", b + 1, 0) == -1 && !strcmp(b, "abc") && !strcmp(guard, "xyz"),
          "tk_input with max 0: -1 at once, and nothing written");
    t_nkeys = t_kpos = t_extra = 0;
    close_screen();
}

static void test_shapes_null(void)
{
    puts("Shapes for one height only");
    open_screen();
    t_shapes_ok = 1;
    CHECK(tk_shapes(codes2, 2, dots16, NULL) == 0 && t_shapes_live && tk_safe(0xC6) == '.', "16 rows only, at 25 lines: shown");
    tk_lines(50);
    CHECK(!t_shapes_live && !tk_shapes_on() && tk_safe(0xC6) == 0xC6, "...at 50 lines: the display's own shapes");
    tk_lines(25);
    CHECK(t_shapes_live && tk_shapes_on(), "...and back at 25, the program's again");
    CHECK(tk_shapes(codes2, 2, NULL, dots8) == -1 && !t_shapes_live && !tk_shapes_on(), "8 rows only, at 25 lines: -1, none shown");
    tk_lines(50);
    CHECK(t_shapes_live && tk_shapes_on() && t_shape_height == 8, "...at 50 lines: shown");
    tk_lines(25);
    CHECK(tk_shapes(codes2, 2, NULL, NULL) == -1 && !tk_shapes_on(), "neither: -1");
    close_screen();
}

static void test_ini_rename_fail(void)
{
    TK_Ini ini = { 0 };
    puts("A settings file whose last step fails");
    mkdir(at("C/CFG"), 0755);
    write_text("C/CFG/R.INI", "a = 1\r\n");
    tk_ini_load(&ini, "C:\\CFG\\R.INI");
    tk_ini_set(&ini, NULL, "a", "2");
    t_rename_fail = 1;
    CHECK(tk_ini_save(&ini, "C:\\CFG\\R.INI") == -1, "the rename fails: -1");
    CHECK(!strcmp(read_file("C/CFG/TK$INI.TMP"), "a = 2\r\n"), "...the new settings are kept in TK$INI.TMP");
    t_rename_fail = 0;
    tk_ini_free(&ini);
    unlink(at("C/CFG/TK$INI.TMP"));
}

static void test_paging(void)
{
    static const char *book2[60];
    static char lines[50][24];
    char names[40][16];
    const char *items[40];
    int i, r;
    puts("Paging, and a dialog at 50 lines");
    for (i = 0; i < 40; i++) {
        snprintf(names[i], sizeof names[i], "I%02d", i % 100);
        items[i] = names[i];
    }
    open_screen();
    t_keys("<End><Snap>\n");
    CHECK(tk_pick("T", items, 40, 0, -1, -1) == 39 && t_snap_has(" I39 ") && !t_snap_has(" I00 "),
          "tk_pick: End goes to the last item, and the list scrolls to show it");
    t_keys("<End><PgUp>\n");
    CHECK(tk_pick("T", items, 40, 0, -1, -1) == 21, "...PgUp goes up a page (19 rows: 18 items), as in a list (0.4)");
    t_keys("<End><Home><Snap>\n");
    CHECK(tk_pick("T", items, 40, 0, -1, -1) == 0 && t_snap_has(" I00 "), "...Home to the first");
    t_keys("<PgDn><PgDn><PgDn>\n");
    CHECK(tk_pick("T", items, 40, 0, -1, -1) == 39, "...PgDn stops at the last");
    t_wheel(10, 40, 1);
    t_keys("\n");
    CHECK(tk_pick("T", items, 40, 0, -1, -1) == 3, "...the wheel moves three a step, as in a list");
    t_keys("<Down><Down><Down>\n");
    CHECK(tk_pick("T", items, 40, 37, -1, -1) == 39, "...Down stops at the last");
    book2[0] = "Long";
    book2[1] = "";
    book2[2] = "Intro.";
    book2[3] = "";
    book2[4] = "Topic";
    book2[5] = "-----";
    for (i = 0; i < 50; i++) {
        snprintf(lines[i], sizeof lines[i], "Line %02d", i);
        book2[6 + i] = lines[i];
    }
    book2[56] = NULL;
    t_keys("\n<Snap><Esc><Esc>");
    tk_manual(book2, NULL);
    CHECK(t_snap_has("Line 00") && !t_snap_has("Line 49"), "tk_manual: a long topic shows its first page");
    t_keys("\n<PgDn><Snap><Esc><Esc>");
    tk_manual(book2, NULL);
    CHECK(!t_snap_has("Line 00") && t_snap_has("Line 30"), "...PgDn the next");
    t_keys("\n<End><Snap><Esc><Esc>");
    tk_manual(book2, NULL);
    CHECK(t_snap_has("Line 49") && !t_snap_has("Line 10"), "...End the last page");
    t_keys("\n<End><Home><Down><Snap><Esc><Esc>");
    tk_manual(book2, NULL);
    CHECK(t_snap_has("Line 01") && !t_snap_has("Line 00"), "...Home the first, Down one line on");
    t_keys("\n");
    t_wheel(10, 10, 1);
    t_keys("<Snap><Esc><Esc>");
    tk_manual(book2, NULL);
    CHECK(t_snap_has("Line 03") && !t_snap_has("Line 02"), "...the wheel 3 lines");
    tk_lines(50);
    t_keys("<Snap>\n");
    tk_message("Fifty", "At fifty lines.");
    t_use_snap();
    r = t_find("At fifty lines.");
    CHECK(r > 20 && r < 28 && t_has(49, "F1 Help"), "a message at 50 lines is in the middle of the 50");
    t_keys("<Snap><Esc><Esc>");
    tk_manual(book2, "Topic");
    CHECK(t_snap_has("Line 40"), "...and the manual uses the taller page");
    close_screen();
}

static void test_shell_flag(void)
{
    puts("A DOS prompt");
    open_screen();
    tk_exec("COMMAND.COM", TK_EXEC_SHELL);
    CHECK(t_nruns == 1 && t_runs[0].flags == TK_EXEC_SHELL, "TK_EXEC_SHELL reaches the platform");
    close_screen();
}

/* The loop TOUR.md shows, written by hand: it must do what tk_run does. */
static void test_own_loop(void)
{
    puts("A main loop of the program's own");
    fresh();
    t_keys("ab<F3><Esc><Alt-X>");
    tk_init(&app);
    CHECK(tk_running(), "tk_running: 1 after tk_init");
    tk_paint();
    tk_show(0, 0, 0);
    while (tk_running()) {
        tk_handle(tk_key());
        if (tk_running() && !tk_pending()) {
            tk_paint();
            tk_show(0, 0, 0);
        }
    }
    CHECK(!tk_running() && t_extra == 0 && ncmds == 2 && cmds[0] == C_OPEN && cmds[1] == C_EXIT && seen[0] == 'a',
          "...0 after tk_quit; the loop ends on Alt+X having given every key");
    tk_done();
}

/* ---- TK 0.2: what DX found ----------------------------------------------------------- */

static void test_peek(void)
{
    puts("Looking at a key without taking it");
    fresh();
    tk_init(&app);
    t_batch = 1;
    t_keys("x<Esc>");
    CHECK(tk_peek() == 'x' && tk_peek() == 'x' && t_kpos == 0, "tk_peek: the waiting key, left waiting");
    CHECK(tk_key() == 'x' && tk_peek() == TK_ESC && tk_key() == TK_ESC, "...tk_key then takes it");
    CHECK(tk_peek() == TK_NONE, "...and with none waiting: TK_NONE");
    t_keys("<Snap>y");
    CHECK(tk_peek() == 'y', "(the script's own keys are passed over)");
    tk_key();
    t_batch = 0;
    t_keys("z");
    CHECK(tk_peek() == TK_NONE, "keys not yet typed are not waiting");
    t_nkeys = t_kpos = t_extra = 0;
    tk_done();
}

static void test_status_parts(void)
{
    static const char *const parts[] = { "Offset 1F (31)", "Byte 41 (65) 'A'", "16-bit 16961", "32-bit 1145258561" };
    static const char *const wide[] = { "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA", "BBBBBBBBBBBBBBBBBBBB", "CCCCCCCCCC", "DDDD" };
    int c;
    puts("The status row in parts");
    open_screen();
    tk_paint();
    tk_status_parts(parts, 4, "F1 Help");
    tk_show(0, 0, 0);
    c = t_col(23, "Offset");
    CHECK(c == 1 && t_col(23, "Byte") == 1 + 14 + 2 && t_has(23, "32-bit 1145258561") && t_col(23, "F1 Help") == 79 - 7,
          "parts from column 1, two spaces apart, and the right part as tk_status puts it");
    tk_status_parts(wide, 4, "right side");
    tk_show(0, 0, 0);
    CHECK(t_has(23, "AAAA") && t_has(23, "BBBB") && !t_has(23, "CCC") && !t_has(23, "DDD") && t_has(23, "right side"),
          "parts that don't fit are dropped whole, the last first, though a later one would fit alone");
    tk_status_parts(wide, 1, "");
    tk_show(0, 0, 0);
    CHECK(t_has(23, "AAAA") && t_attr(23, 0) == tk_attr[TK_A_STATUS], "...one part, no right part");
    tk_status_parts(NULL, 0, "only right");
    tk_show(0, 0, 0);
    CHECK(t_col(23, "only right") == 79 - 10, "...no parts at all");
    close_screen();
    fresh();
    t_cols = 132;
    tk_init(&app);
    tk_paint();
    tk_status_parts(wide, 4, "right side");
    tk_show(0, 0, 0);
    CHECK(t_has(23, "CCCC") && t_has(23, "DDDD"), "at 132 columns, more of them fit");
    close_screen();
}

static void test_window_foot(void)
{
    int c;
    char longer[100];
    puts("A window's foot");
    open_screen();
    tk_paint();
    tk_window(2, 10, 10, 40, "Top", 1);
    tk_window_foot(2, 10, 10, 40, "Field: x");
    tk_show(0, 0, 0);
    c = t_col(11, " Field: x ");
    CHECK(c > 10 && c + 10 < 50 && t_attr(11, c + 1) == tk_attr[TK_A_TITLE] && t_char(11, 10) == TK_CH_BLL
          && t_char(11, 49) == TK_CH_BRR && abs((c - 10) - (49 - (c + 9))) <= 1,
          "tk_window_foot: the text in the bottom edge, centred, in the title's colour, the corners kept");
    memset(longer, 'L', 99);
    longer[99] = 0;
    tk_window_foot(2, 10, 10, 40, longer);
    tk_show(0, 0, 0);
    CHECK(t_char(11, 10) == TK_CH_BLL && t_char(11, 11) != 'L' && t_char(11, 48) != 'L' && t_has(11, "LLL"),
          "...a text too long is cut, inside the corners");
    close_screen();
}

/* WCAG 2's contrast ratio, and CIE76's colour difference, as DE's tests
 * measure its syntax colours. */
static double lin(int v)
{
    double c = v / 255.0;
    return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

static double lum(const unsigned char *c)
{
    return 0.2126 * lin(c[0]) + 0.7152 * lin(c[1]) + 0.0722 * lin(c[2]);
}

static double contrast(const unsigned char *a, const unsigned char *b)
{
    double x = lum(a), y = lum(b);
    return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

static void lab(const unsigned char *c, double *out)
{
    double r = lin(c[0]), g = lin(c[1]), b = lin(c[2]), v[3];
    int i;
    v[0] = (0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047;
    v[1] = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    v[2] = (0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883;
    for (i = 0; i < 3; i++)
        v[i] = v[i] > 0.008856 ? cbrt(v[i]) : 7.787 * v[i] + 16.0 / 116;
    out[0] = 116 * v[1] - 16;
    out[1] = 500 * (v[0] - v[1]);
    out[2] = 200 * (v[1] - v[2]);
}

static double delta_e(const unsigned char *a, const unsigned char *b)
{
    double x[3], y[3];
    lab(a, x);
    lab(b, y);
    return sqrt((x[0] - y[0]) * (x[0] - y[0]) + (x[1] - y[1]) * (x[1] - y[1]) + (x[2] - y[2]) * (x[2] - y[2]));
}

static void test_mark_roles(void)
{
    static const unsigned char cga[48] = {
        0, 0, 0, 0, 0, 170, 0, 170, 0, 0, 170, 170, 170, 0, 0, 170, 0, 170, 170, 85, 0, 170, 170, 170,
        85, 85, 85, 85, 85, 255, 85, 255, 85, 85, 255, 255, 255, 85, 85, 255, 85, 255, 255, 255, 85, 255, 255, 255 };
    static const int roles[] = { TK_A_TEXT, TK_A_MARK1, TK_A_MARK2, TK_A_MARK3 };
    static const char *const pal_name[] = { "Borland blue", "Midnight", "Paper", "Solar" };
    int t, i, j, low = 0, alike = 0, same_bg = 1;
    double worst = 99, worst_d = 999;
    puts("Roles for marking data: contrast on every palette");
    open_screen();
    for (t = 1; t <= 4; t++) {
        const unsigned char *pal;
        tk_theme_set(t);
        pal = t == 1 ? cga : t_pal;
        for (i = 0; i < 4; i++) {
            int a = tk_attr[roles[i]];
            double k = contrast(pal + 3 * (a & 15), pal + 3 * (a >> 4));
            if ((a >> 4) != (tk_attr[TK_A_TEXT] >> 4))
                same_bg = 0;
            if (k < worst)
                worst = k;
            if (k < 3.0) {
                low++;
                printf("        %s: role %d is %.2f:1 on its background\n", pal_name[t - 1], roles[i], k);
            }
            for (j = 0; j < i; j++) {
                double d = delta_e(pal + 3 * (a & 15), pal + 3 * (tk_attr[roles[j]] & 15));
                if (d < worst_d)
                    worst_d = d;
                if (d < 15) {
                    alike++;
                    printf("        %s: roles %d and %d look alike (%.1f)\n", pal_name[t - 1], roles[i], roles[j], d);
                }
            }
        }
    }
    printf("        (lowest contrast %.2f:1, lowest difference %.1f)\n", worst, worst_d);
    CHECK(TK_A_MARK1 > TK_A_MARKWARN && TK_A_MARK3 == TK_A_COUNT - 1, "TK_A_MARK1 to 3 come after 0.1's roles, which keep their numbers");
    CHECK(same_bg, "...on the window's background, so they mark text inside a window");
    CHECK(low == 0, "...each at least 3:1 on it (WCAG, large text), on all four palettes");
    CHECK(alike == 0, "...and each differs from text and from the others by 15 or more (CIE76)");
    tk_theme_set(0);
    close_screen();
}

static void test_reset_size(void)
{
    puts("t_reset");
    t_rows = 50;
    t_cols = 132;
    t_reset();
    CHECK(t_rows == 25 && t_cols == 80, "t_reset puts the stand-in screen back to 80 x 25");
}

/* ---- TK 0.2: TK draws the mouse pointer ----------------------------------------------- */

static unsigned short looks(unsigned short cell) { return (unsigned short)((cell & 0x77FF) ^ 0x7700); }
static unsigned short cell_at(int r, int c) { return tk_cells[r * tk_cols + c]; }

static void test_pointer(void)
{
    int w, r, c, trail, i;
    puts("The mouse pointer, drawn by TK");
    open_screen();
    tk_paint();
    tk_show(0, 0, 0);
    w = t_cell_writes;
    t_move(5, 10);
    t_keys("<Snap>q");
    tk_handle(tk_key());
    CHECK(t_cell_writes == w + 1 && t_snap[5 * 80 + 10] == looks(cell_at(5, 10)) && t_snap[5 * 80 + 10] != cell_at(5, 10),
          "a move with no key: one cell written, the cell under the mouse with its colours swapped");
    t_move(5, 11);
    t_keys("<Snap>q");
    tk_handle(tk_key());
    CHECK(t_cell_writes == w + 3 && t_snap[5 * 80 + 10] == cell_at(5, 10) && t_snap[5 * 80 + 11] == looks(cell_at(5, 11)),
          "a move: two cells written, the one left as TK drew it, the one reached");
    tk_show(0, 0, 0);
    CHECK(t_screen[5 * 80 + 11] == looks(cell_at(5, 11)) && t_screen[5 * 80 + 10] == cell_at(5, 10),
          "tk_show shows it too, and tk_cells never holds it");
    t_move(24, 79);
    t_keys("<Snap>q");
    tk_handle(tk_key());
    CHECK(t_snap[24 * 80 + 79] == looks(cell_at(24, 79)), "it reaches the last row and column");
    t_move(12, 40);
    t_keys("<Snap>\n");
    tk_message("Over", "A box under the pointer.");
    t_use_snap();
    trail = 0;
    for (i = 0; i < 80 * 25; i++)
        if ((t_screen[i] & 0xFF00) != (tk_cells[i] & 0xFF00) && i != 12 * 80 + 40)
            trail++;
    r = t_find("A box under");
    CHECK(r > 0 && t_screen[12 * 80 + 40] == looks(tk_cells[12 * 80 + 40]) && trail == 0,
          "over a dialog: the dialog's cell swapped, and no trail anywhere else");
    tk_lines(50);
    tk_show(0, 0, 0);
    trail = 0;
    for (i = 0; i < 80 * 50; i++)
        if (t_screen[i] != tk_cells[i])
            trail++;
    CHECK(trail == 0, "a new size: the pointer is forgotten until the mouse says where it is");
    t_move(49, 79);
    t_keys("q");
    tk_handle(tk_key());
    tk_show(0, 0, 0);
    CHECK(t_screen[49 * 80 + 79] == looks(cell_at(49, 79)), "...then it is at the mouse again, here at the last row of 50");
    tk_exec("PROG.EXE", 0);
    tk_show(0, 0, 0);
    trail = 0;
    for (i = 0; i < tk_rows * tk_cols; i++)
        if (t_screen[i] != tk_cells[i])
            trail++;
    CHECK(trail == 0, "...and after another program");
    t_mouse(TK_PRESS, 3, 3);
    t_keys("q");
    tk_handle(tk_key());
    tk_show(0, 0, 0);
    c = t_screen[3 * 80 + 3] == looks(cell_at(3, 3));
    CHECK(c, "a press moves it there too");
    close_screen();
}

/* ---- TK 0.2: screen sizes ------------------------------------------------------------- */

static void test_sizes(void)
{
    TK_Size v[TK_MAX_SIZES];
    int n, i, ok;
    puts("Screen sizes");
    open_screen();
    n = tk_sizes(v, TK_MAX_SIZES);
    CHECK(n == 8 && v[0].cols == 80 && v[0].rows == 25 && v[7].cols == 132 && v[7].rows == 60,
          "tk_sizes: what the display offers (the stand-in: DOSBox-X's S3's eight)");
    CHECK(tk_set_size(132, 43) == 0 && tk_rows == 43 && tk_cols == 132 && t_rows == 43 && t_cols == 132,
          "tk_set_size(132, 43): the screen and TK's cells are that size");
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(t_has(42, "F1 Help") && t_col(41, "right side") == 131 - 10 && t_attr(0, 131) == tk_attr[TK_A_MENU],
          "...the key row, status row and bar laid out across 132 columns");
    CHECK(tk_set_size(100, 30) == -1 && tk_rows == 43 && tk_cols == 132, "a size not offered: -1, nothing changes");
    t_size_fail = 1;
    CHECK(tk_set_size(132, 60) == -1 && tk_rows == 25 && tk_cols == 80 && t_rows == 25,
          "a change that fails: -1, and TK's cells follow the screen, back at DOS's 80 x 25");
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(t_has(24, "F1 Help"), "...and everything is drawn for that size");
    tk_set_size(80, 60);
    t_run_hook = hook_50;
    tk_exec("PROG.EXE", 0);
    t_run_hook = NULL;
    CHECK(tk_rows == 60 && tk_cols == 80, "after another program, the program's size again");
    CHECK(tk_lines(50) == 50 && tk_cols == 80 && tk_lines(25) == 25, "tk_lines still changes the lines");
    close_screen();
    CHECK(t_rows == 25 && t_cols == 80, "tk_done: DOS's size back");

    open_screen();
    tk_set_size(132, 50);
    t_keys("<Snap><Esc>");
    CHECK(tk_pick_size() == -1 && tk_rows == 50, "tk_pick_size: Esc changes nothing");
    t_use_snap();
    ok = 0;
    for (i = 0; i < t_rows; i++)
        if (t_has(i, "\x10 132 x 50") && t_has(i, "VESA text mode 10Bh"))
            ok = 1;
    CHECK(ok && t_snap_has("  80 x 25") && t_snap_has(" Screen size "), "...it lists every size, the one now marked");
    t_keys("<Home><Down>\n");
    CHECK(tk_pick_size() == 0 && tk_rows == 25 && tk_cols == 80, "...Enter on another changes to it");
    t_keys("\n");
    CHECK(tk_pick_size() == 0 && tk_rows == 25, "...Enter on the one now: 0, nothing to do");
    t_size_fail = 1;
    t_keys("<End>\n<Snap>\n");
    CHECK(tk_pick_size() == -1 && tk_rows == 25 && t_snap_has("could not change to 132 x 60"),
          "...a change that fails: -1, and a message says so");
    close_screen();
}

/* The box whose top edge holds text at row r, found by its corners
 * (double, or single for a menu): 1 and its edges, if it is whole. */
static int box_at(int r, const char *text, int dbl, int *left, int *right, int *bottom)
{
    int c = t_col(r, text), tl = dbl ? TK_CH_TLL : TK_CH_TL, tr = dbl ? TK_CH_TRR : TK_CH_TR;
    int bl = dbl ? TK_CH_BLL : TK_CH_BL, br = dbl ? TK_CH_BRR : TK_CH_BR, b;
    if (c < 0)
        return 0;
    for (*left = c; *left > 0 && t_char(r, *left) != tl; (*left)--)
        ;
    for (*right = c; *right < t_cols - 1 && t_char(r, *right) != tr; (*right)++)
        ;
    if (t_char(r, *left) != tl || t_char(r, *right) != tr)
        return 0;
    for (b = r + 1; b < t_rows && t_char(b, *left) != bl; b++)
        ;
    *bottom = b;
    return b < t_rows && t_char(b, *right) == br;
}

/* Every part of TK drawn at one size, with the heaviest content each
 * takes (12 lines of 52 characters, four buttons, 100 items, long
 * names): each whole, inside the screen, the dialogs centred across (and
 * the message boxes up and down too), and nothing of the picker's or the
 * manual's over the status row. */
static int lay_out(int cols, int rows)
{
    static const char *items[100];
    static char names[100][20];
    char what[80], b[20] = "x", out[TK_PATH], msg[800];
    int l, r, bot, row, bad = 0, i;
    fresh();
    t_cols = cols;
    t_rows = rows;
    tk_init(&app);
#define LAYOUT_CHECK(cond, part) do { if (!(cond)) { bad++; snprintf(what, sizeof what, "%s at %dx%d", part, cols, rows); \
        printf("        not laid out right: %s\n", what); } } while (0)
    msg[0] = 0;
    for (i = 0; i < 12; i++)
        snprintf(msg + strlen(msg), sizeof msg - strlen(msg), "%sabcdefghij abcdefghij abcdefghij abcdefghij abcdefghi",
                 i ? "\n" : "");
    t_keys("<Snap>\n");
    tk_message("Message", msg);
    t_use_snap();
    row = t_find(" Message ");
    LAYOUT_CHECK(box_at(row, " Message ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && abs(row - (rows - 1 - bot)) <= 1
                 && t_has(bot - 2, "OK"), "a message of 12 full lines");
    t_keys("<Snap>\n");
    tk_ask("Question", "Which?", "~O~ne|~T~wo|T~h~ree|Cancel", 0);
    t_use_snap();
    row = t_find(" Question ");
    LAYOUT_CHECK(box_at(row, " Question ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && t_col(bot - 2, "Cancel") < r
                 && t_col(bot - 2, "One") > l, "a question with four buttons");
    t_keys("<Snap>\n");
    tk_input("Input", "Type:", b, sizeof b);
    t_use_snap();
    row = t_find(" Input ");
    LAYOUT_CHECK(box_at(row, " Input ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1, "a line to type");
    for (i = 0; i < 100; i++) {
        snprintf(names[i], sizeof names[i], "Item %d", i);
        items[i] = names[i];
    }
    t_keys("<Snap>\n");
    tk_pick("Pick", items, 100, 50, -1, -1);
    t_use_snap();
    row = t_find(" Pick ");
    LAYOUT_CHECK(box_at(row, " Pick ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && bot + 1 < rows - 2 && t_find("Item 50") > 0,
                 "a list of 100, its lit item shown, above the status row");
    t_keys("<Snap><Esc>");
    tk_pick_file("Files", "D:\\LONG", out, 0);
    t_use_snap();
    row = t_find(" Files ");
    LAYOUT_CHECK(box_at(row, " Files ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && bot == rows - 4 && t_has(bot - 2, "Cancel")
                 && t_attr(rows - 2, r + 2) == tk_attr[TK_A_STATUS], "the file picker (long names), its shadow above the status row");
    t_keys("<Snap><Esc>");
    tk_manual(book, NULL);
    t_use_snap();
    row = t_find(" The Test Manual ");
    LAYOUT_CHECK(box_at(row, " The Test Manual ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && bot == rows - 4
                 && t_attr(rows - 2, r + 2) == tk_attr[TK_A_STATUS], "the manual, its shadow above the status row");
    t_keys("<Snap><Esc>");
    tk_pick_size();
    t_use_snap();
    row = t_find(" Screen size ");
    LAYOUT_CHECK(box_at(row, " Screen size ", 1, &l, &r, &bot) && abs(l - (cols - 1 - r)) <= 1 && abs(row - (rows - 1 - bot)) <= 1,
                 "the screen sizes, centred");
    t_keys("<Alt-H><Snap><Esc>");
    tk_handle(tk_key());
    t_use_snap();
    row = t_find("Manual");
    l = t_col(0, "Help") - 1;
    LAYOUT_CHECK(row == 2 && t_char(1, l) == TK_CH_TL && l + 20 < cols, "the Help menu under its title");
    tk_paint();
    tk_show(0, 0, 0);
    LAYOUT_CHECK(t_has(rows - 1, "Alt+X Exit") && t_col(rows - 2, "right side") == cols - 1 - 10 && t_attr(0, cols - 1) == tk_attr[TK_A_MENU],
                 "the bar, the status row and the key row");
    tk_done();
    return bad;
}

static void test_layout(void)
{
    char rel[100];
    int i;
    puts("Everything TK draws, at 80x25, 80x60, 132x43 and 132x60");
    mkdir(at("D/LONG"), 0755);
    for (i = 0; i < 50; i++) {
        snprintf(rel, sizeof rel, "D/LONG/A file with a long name, number %02d, to see it cut.TXT", i);
        make_file(rel, i);
    }
    CHECK(lay_out(80, 25) == 0, "at 80 x 25: every dialog, the picker, the manual, a menu and the rows whole and centred");
    CHECK(lay_out(80, 60) == 0, "...at 80 x 60");
    CHECK(lay_out(132, 43) == 0, "...at 132 x 43");
    CHECK(lay_out(132, 60) == 0, "...at 132 x 60");
    t_reset();
}

/* ---- the review of 0.2 ---------------------------------------------------------------- */

static void test_review_02(void)
{
    static const char *const parts[] = { "One", "", NULL, "Two" };
    int w, i, l, r, bot, row, ok;
    puts("The review of 0.2");
    open_screen();
    tk_paint();
    tk_show(0, 0, 0);
    t_move(5, 10);
    t_keys("q");
    tk_handle(tk_key());
    CHECK(tk_set_size(100, 30) == -1, "(a size not offered)");
    tk_show(0, 0, 0);
    CHECK(t_screen[5 * 80 + 10] == looks(cell_at(5, 10)), "...changes nothing: the pointer is still shown");
    close_screen();

    open_screen();
    CHECK(tk_shapes(codes2, 2, dots16, dots8) == -1 && !tk_shapes_on(), "shapes the display can't take now: -1");
    t_shapes_ok = 1;
    tk_lines(50);
    CHECK(tk_shapes_on() && t_shapes_live && t_shape_height == 8, "...but kept, and shown when a new size allows them");
    tk_set_size(132, 43);
    CHECK(tk_lines(50) == 50 && tk_cols == 132, "tk_lines keeps the columns: 132 x 43 to 132 x 50");
    tk_paint();
    tk_status_parts(parts, 4, NULL);
    tk_show(0, 0, 0);
    CHECK(t_col(48, "One  Two") == 1, "tk_status_parts: an empty part and a NULL one are passed over; a NULL right is none");
    close_screen();

    open_screen();
    t_batch = 1;
    tk_paint();
    tk_show(0, 0, 0);
    w = t_cell_writes;
    t_move(3, 3);
    t_keys("x");
    CHECK(tk_peek() == 'x' && t_cell_writes == w + 1 && t_screen[3 * 80 + 3] == looks(cell_at(3, 3)),
          "tk_peek: the pointer follows the mouse while a long job looks for keys");
    tk_key();
    t_batch = 0;
    t_keys("<Snap>\n");
    tk_ask("Many", "Eight buttons.", "~1~ First|~2~ Second|~3~ Third|~4~ Fourth|~5~ Fifth|~6~ Sixth|~7~ Seventh|~8~ Eighth", 0);
    t_use_snap();
    row = t_find(" Many ");
    ok = box_at(row, " Many ", 1, &l, &r, &bot);
    for (i = 1; ok && i <= 8; i++) {
        char lab[16];
        static const char *const n[] = { "", "First", "Second", "Third", "Fourth", "Fifth", "Sixth", "Seventh", "Eighth" };
        int rr;
        snprintf(lab, sizeof lab, "%d %s", i, n[i]);
        rr = t_find(lab);
        if (rr <= row || rr >= bot || t_col(rr, lab) <= l || t_col(rr, lab) + (int)strlen(lab) >= r)
            ok = 0;
    }
    CHECK(ok, "a question with eight buttons: each inside the box, on two rows if one won't hold them");
    t_keys("8");
    CHECK(tk_ask("Many", "Eight buttons.", "~1~ First|~2~ Second|~3~ Third|~4~ Fourth|~5~ Fifth|~6~ Sixth|~7~ Seventh|~8~ Eighth", 0) == 7,
          "...and the last one answers");
    t_keys("<Snap><Esc>");
    tk_ask("Many", "Eight buttons.", "~1~ First|~2~ Second|~3~ Third|~4~ Fourth|~5~ Fifth|~6~ Sixth|~7~ Seventh|~8~ Eighth", 0);
    t_use_snap();
    row = t_find("8 Eighth");
    t_mouse(TK_PRESS, row, t_col(row, "8 Eighth"));
    CHECK(tk_ask("Many", "?", "~1~ First|~2~ Second|~3~ Third|~4~ Fourth|~5~ Fifth|~6~ Sixth|~7~ Seventh|~8~ Eighth", 0) == 7,
          "...a press on it, on the second row, too");
    close_screen();

    /* giving the screen to the program, and taking it back */
    open_screen();
    tk_set_size(132, 60);
    w = t_shows;
    tk_screen_give();
    CHECK(t_rows == 25 && t_cols == 80 && t_given && !t_shapes_live, "tk_screen_give: DOS's own text mode, size and shapes");
    tk_paint();
    tk_show(0, 0, 0);
    t_move(4, 4);
    t_keys("a");
    i = t_cell_writes;
    CHECK(tk_key() == 'a' && t_shows == w && t_cell_writes == i, "...TK shows nothing and draws no pointer, but keys still come");
    t_rows = 50;                       /* the program leaves another mode */
    tk_screen_take();
    CHECK(!t_given && tk_rows == 60 && tk_cols == 132 && t_rows == 60 && t_shows == w + 1,
          "tk_screen_take: the program's size again, whatever was left, and everything drawn");
    close_screen();
}

/* ---- TK 0.3: what DS needs, and DOSDev's screen size ---------------------------------- */

static void test_file_calls(void)
{
    TK_Entry e;
    char p[TK_PATH];
    struct stat st;
    puts("TK 0.3: the file work's calls");
    CHECK(tk_mkdir("D:\\NEWDIR") == 0 && stat(at("D/NEWDIR"), &st) == 0 && S_ISDIR(st.st_mode), "tk_mkdir makes a folder");
    CHECK(tk_mkdir("D:\\NEWDIR") == -1, "...-1 if it is there already");
    CHECK(tk_rmdir("D:\\NEWDIR") == 0 && stat(at("D/NEWDIR"), &st) != 0, "tk_rmdir removes an empty one");
    CHECK(tk_rmdir("D:\\PROJ") == -1, "...and not one with something in it");
    make_file("D/PROJ/T.TMP", 3);
    CHECK(tk_set_time("D:\\PROJ\\T.TMP", 1000000000L) == 0 && tk_stat("D:\\PROJ\\T.TMP", &e) == 0 && e.mtime == 1000000000L,
          "tk_set_time: the file's time");
    CHECK(tk_set_attr("D:\\PROJ\\T.TMP", TK_FA_RDONLY) == 0 && tk_stat("D:\\PROJ\\T.TMP", &e) == 0 && (e.attr & TK_FA_RDONLY),
          "tk_set_attr: read-only");
    CHECK(tk_set_attr("D:\\PROJ\\T.TMP", 0) == 0 && tk_stat("D:\\PROJ\\T.TMP", &e) == 0 && !(e.attr & TK_FA_RDONLY), "...and not");
    CHECK(tk_set_attr("D:\\PROJ\\NONE", 0) == -1, "...-1 for nothing of that name");
    tk_remove("D:\\PROJ\\T.TMP");
    t_free = 12345;
    CHECK(tk_free("D:\\PROJ") == 12345, "tk_free: the bytes free on the drive");
    t_free = -1;
    CHECK(tk_free("D:\\PROJ") == -1, "...-1 when it can't be known");
    CHECK(tk_long_names("D:\\") == 1, "tk_long_names: 1 where long names work");
    t_lfn = 0;
    CHECK(tk_long_names("D:\\") == 0, "...0 where they don't");
    t_lfn = 1;
    CHECK(tk_true_name("D:\\PROJ\\LIBS\\..", p) == 0 && strstr(p, "PROJ") && !strstr(p, "LIBS"),
          "tk_true_name: the drive's own name for a path (.. followed)");
    t_true_name_off = 1;
    CHECK(tk_true_name("D:\\PROJ", p) == -1 && !strcmp(p, "D:\\PROJ"), "...-1 where it can't, and the path as it is");
    t_true_name_off = 0;
    if (chdir(at("D/PROJ")) == 0) {
        tk_drive_dir('D', p);
        CHECK(!strcmp(p, "D:\\PROJ"), "tk_drive_dir: that drive's current folder");
        tk_drive_dir('C', p);
        CHECK(!strcmp(p, "C:\\"), "...another drive's: its root, on the host");
    }
    make_file("C/TOOL.EXE", 1);
    snprintf(t_path, sizeof t_path, "C:\\NOPE;C:\\");
    CHECK(tk_which("TOOL", p) == 1 && !strcmp(p, "C:\\TOOL.EXE"), "tk_which: a program on the PATH");
    CHECK(tk_which("NONE", p) == 0 && p[0] == 0, "...0 and empty if there is none");
    t_path[0] = 0;
    unlink(at("C/TOOL.EXE"));
    {
        long a = tk_ms(), b = tk_ms();
        CHECK(b > a, "tk_ms: a clock that goes on");
    }
}

static int build_calls;
static char built_label[2][32];
static int build_go(TK_Item *out, int max)
{
    build_calls++;
    if (max < 3)
        return 0;
    snprintf(built_label[0], sizeof built_label[0], "~U~p");
    snprintf(built_label[1], sizeof built_label[1], "Drive ~%c~:", 'C' + build_calls % 2);
    memset(out, 0, 3 * sizeof *out);
    out[0].label = built_label[0];
    out[0].keys = "Ctrl+U";
    out[0].key = TK_CTRL | 'U';
    out[0].cmd = 40;
    out[2].label = built_label[1];
    out[2].keys = build_calls % 2 ? "On" : "Off";
    out[2].cmd = 41;
    return 3;                          /* Up, a line, a drive */
}
static const TK_Item m_sys[] = { { "~A~bout", "", 0, C_ABOUT, NULL, NULL }, TK_MENU_END };
/* Go's items with a key, for the keys (TK never calls build for a key) */
static const TK_Item go_keys[] = { { "~U~p", "Ctrl+U", TK_CTRL | 'U', 40, NULL, NULL }, TK_MENU_END };
static const TK_Menu built_menus[] = {
    { "\xF0", m_sys, NULL }, { "~F~ile", m_file, NULL }, { "~G~o", go_keys, build_go }, { NULL, NULL, NULL }
};
static const TK_App built_app = { built_menus, NULL, NULL, app_command, app_key, 1 };

static void test_built_menus(void)
{
    puts("TK 0.3: menus made when they open; the menu F10 lights");
    fresh();
    build_calls = 0;
    t_keys("<Alt-G><Snap><Esc><Alt-X>");
    tk_init(&built_app);
    tk_run();
    tk_done();
    CHECK(build_calls >= 1 && t_snap_has(" Up ") && t_snap_has("Ctrl+U") && (t_snap_has("Drive D:") || t_snap_has("Drive C:"))
          && (t_snap_has(" On ") || t_snap_has(" Off ")), "a menu's build hook gives its items as it opens, text at the right too");
    fresh();
    t_keys("<Alt-G>\n<Alt-G><End>\n<Ctrl-U><Alt-X>");
    tk_init(&built_app);
    tk_run();
    tk_done();
    CHECK(ncmds == 4 && cmds[0] == 40 && cmds[1] == 41 && cmds[2] == 40 && cmds[3] == C_EXIT,
          "...its items give their commands, and the keys in its items table work too");
    fresh();
    build_calls = 0;
    t_keys("<Ctrl-U>z<F5><Ctrl-Q><Alt-X>");
    tk_init(&built_app);
    tk_run();
    tk_done();
    CHECK(build_calls == 0 && ncmds == 2 && cmds[0] == 40, "keys, used or not, call no build hook: only an open menu does");
    fresh();
    t_keys("<F10><Snap><Esc><Alt-X>");
    tk_init(&built_app);
    tk_run();
    tk_done();
    t_use_snap();
    CHECK(t_attr(0, t_col(0, "File")) == tk_attr[TK_A_MENUSELHOT], "first_menu 1: F10 lights the second title, File");
    fresh();
    t_keys("<F10><Left>\n<Snap><Esc><Alt-X>");
    tk_init(&built_app);
    tk_run();
    tk_done();
    CHECK(t_snap_has(" About "), "...Left from it is the first, the system menu");
}

static void test_progress(void)
{
    int r;
    puts("TK 0.3: the progress line");
    open_screen();
    tk_paint();
    tk_show(0, 0, 0);
    CHECK(tk_progress("Copying D:\\A.TXT", "Stop here?") == 0 && t_col(23, "Copying D:\\A.TXT") == 1 && t_has(23, "Esc stops"),
          "tk_progress: the text on the status row at once, \"Esc stops\" at its right; 0");
    t_batch = 1;
    t_keys("xy");
    CHECK(tk_progress("Copying B", "Stop here?") == 0 && t_kpos == 2, "...keys typed meanwhile are let go");
    t_keys("<Esc><Snap>\n");
    r = tk_progress("Copying C", "Stop here? What is done stays done.");
    CHECK(r == 1 && t_snap_has("Stop here? What is done stays done."), "...Esc asks; Enter on Stop: 1");
    t_keys("<Esc><Right>\n");
    CHECK(tk_progress("Copying D", "Stop here?") == 0, "...Go on: 0");
    t_keys("<Esc>");
    CHECK(tk_progress("Copying E", NULL) == 1, "...with no question, Esc stops at once");
    t_batch = 0;
    close_screen();
}

static void test_size_default(void)
{
    int c = 0, r = 0, i, k;
    puts("TK 0.3: DOSDev's screen size");
    open_screen();
    unsetenv("DOSDEV_SCREEN");
    CHECK(tk_size_default(&c, &r) == -1, "no DOSDEV_SCREEN: -1");
    setenv("DOSDEV_SCREEN", "132x50", 1);
    CHECK(tk_size_default(&c, &r) == 0 && c == 132 && r == 50, "DOSDEV_SCREEN=132x50: 0, 132 x 50");
    {
        static const char *const bad[] = { "132x", "x50", "100x30", "132x50x2", " 132x50", "132x50 ", "-132x50",
                                           "99999999999999999999x50", "", "80x25;rm", "0x0" };
        for (i = 0, k = 0; i < (int)(sizeof bad / sizeof bad[0]); i++) {
            c = r = 7;
            setenv("DOSDEV_SCREEN", bad[i], 1);
            if (tk_size_default(&c, &r) != -1 || c != 7 || r != 7) {
                printf("        taken: \"%s\"\n", bad[i]);
                k++;
            }
        }
        CHECK(k == 0, "...a value badly formed, or a size this display hasn't: -1, nothing changed");
    }
    tk_set_size(132, 60);
    CHECK(tk_set_size(0, 0) == 0 && tk_rows == 25 && tk_cols == 80, "tk_set_size(0, 0): DOS's own size");
    setenv("DOSDEV_SCREEN", "132x43", 1);
    setenv("DOSDEV_THEME", "midnight", 1);
    t_keys("<Snap><Home>\n");
    CHECK(tk_pick_size() == TK_SIZE_DEFAULT && tk_rows == 43 && tk_cols == 132 && t_snap_has("DOSDev's setting (132 x 43)"),
          "tk_pick_size: its first entry is DOSDev's setting; choosing it sets that size and answers TK_SIZE_DEFAULT");
    unsetenv("DOSDEV_SCREEN");
    tk_set_size(80, 50);               /* (the snapped screen is read at the size the screen has after) */
    t_keys("<Snap><Home>\n");
    CHECK(tk_pick_size() == TK_SIZE_DEFAULT && tk_rows == 25 && tk_cols == 80 && t_snap_has("DOSDev's setting (DOS's own size)"),
          "...with none set: DOSDev's setting is DOS's own size (from 80 x 50)");
    unsetenv("DOSDEV_THEME");
    t_keys("<Snap><Home>\n");
    CHECK(tk_pick_size() == TK_SIZE_DEFAULT && t_snap_has("No size of its own (DOS's)"), "...outside DOSDev: no size of its own");
    t_keys("<End>\n");
    CHECK(tk_pick_size() == 0 && tk_rows == 60, "...another entry: 0, as before");
    setenv("DOSDEV_SCREEN", "132X43", 1);
    CHECK(tk_size_default(&c, &r) == 0 && c == 132 && r == 43, "DOSDEV_SCREEN=132X43: a capital X is taken too");
    setenv("DOSDEV_SCREEN", "80x50", 1);
    t_size_fail = 1;
    t_keys("<Home>\n<Snap>\n");
    CHECK(tk_pick_size() == -1 && t_snap_has("could not change to DOSDev's setting,") && t_snap_has("80 x 50. The screen is"),
          "...its first entry failing: -1, and a message says so");
    unsetenv("DOSDEV_SCREEN");
    t_size_fail = 1;
    t_keys("<Home>\n<Snap>\n");
    CHECK(tk_pick_size() == -1 && t_snap_has("could not go back to DOS's own size"), "...DOS's own size failing: the same");
    close_screen();
}

/* ---- review of 0.3: boxes gone before a job goes on; keys let go; /CHECK ------------ */

static void test_boxes_gone(void)
{
    static const char *const items[] = { "One", "Two" };
    char buf[20] = "";
    int before;
    puts("TK 0.3 review: no box stays on the screen while a job goes on");
    open_screen();
    tk_paint();
    tk_show(0, 0, 0);
    before = draws;
    CHECK(tk_progress("Copying A", NULL) == 0 && draws == before, "tk_progress after nothing drawn over the program: no drawing");
    t_keys("r");
    tk_ask("Already there", "ONE.TXT is already there.", "~R~eplace|~S~kip", 1);
    tk_progress("Copying TWO.TXT", NULL);
    CHECK(t_find("already there") < 0 && t_has(23, "Copying TWO.TXT"),
          "after a question answered, the next step draws the program again: the box is gone");
    t_keys("\n");
    tk_message("Note", "A message.");
    tk_progress("Copying C", NULL);
    CHECK(t_find("A message.") < 0, "...after a message");
    t_keys("\n");
    tk_pick("Pick", items, 2, 0, -1, -1);
    tk_progress("Copying D", NULL);
    CHECK(t_find("Pick") < 0, "...after a short list");
    t_keys("ab\n");
    tk_input("Name", "Name:", buf, sizeof buf);
    tk_progress("Copying E", NULL);
    CHECK(t_find("Name:") < 0, "...after a line to type");
    t_keys("<Esc>");
    tk_manual(book, NULL);
    tk_progress("Copying F", NULL);
    CHECK(t_find(book[0]) < 0, "...after the manual");
    before = draws;
    tk_progress("Copying G", NULL);
    CHECK(draws == before, "...and only once: the next step draws nothing again");
    close_screen();
}

static void test_keys_drop(void)
{
    puts("TK 0.3 review: tk_keys_drop");
    open_screen();
    t_batch = 1;
    t_keys("rs<Down>");
    tk_keys_drop();
    CHECK(t_kpos == t_nkeys, "every key waiting is let go");
    t_batch = 0;
    t_keys("<Snap>");
    tk_keys_drop();
    CHECK(t_kpos == 0 || t_kpos < t_nkeys, "...and none is waited for when none is waiting");
    close_screen();
}

static void test_wide_message(void)
{
    char text[400];
    int r;
    puts("TK 0.3 review: a message on a wider and taller screen");
    open_screen();
    tk_set_size(132, 60);
    snprintf(text, sizeof text, "%s", "These words are many, so that on a wide screen the message is wider than fifty-two "
             "columns and its lines are longer.");
    t_keys("<Snap>\n");
    tk_message("Wide", text);
    t_use_snap();
    r = t_find("These words");
    CHECK(r > 0 && t_has(r, "is wider") && !t_has(r, "fifty-two"), "at 132 columns a message's lines are up to 70 wide (52 on 80)");
    tk_set_size(80, 25);
    close_screen();
}

/* ---- TK 0.4: two ways out, and keys the same in every dialog --------------------------- */

static const TK_Item exit_file[] = { { "~O~pen", "", 0, 5 }, TK_MENU_LINE, TK_EXIT_ITEMS(C_EXIT), TK_MENU_END };
static const TK_Menu exit_menus[] = { { "~F~ile", exit_file }, { NULL } };
static const TK_App exit_app = { exit_menus, NULL, NULL, app_command, NULL };

static int exit_mouse;                 /* 1: a press on File comes first */

static int declines, ndeclined;        /* decline_command: how many C_EXIT to decline, and did */

static void decline_command(int cmd)
{
    if (cmd == C_EXIT && declines > 0) {
        declines--;
        ndeclined++;
        return;
    }
    app_command(cmd);
}

static int decline_key(int k)
{
    if (k == 'q') {
        tk_quit();
        return 1;
    }
    return 0;
}

static const TK_App decline_app = { exit_menus, NULL, NULL, decline_command, decline_key };

static int decline_run(const char *script)
{
    fresh();
    ndeclined = 0;
    t_keys(script);
    tk_init(&decline_app);
    tk_run();
    tk_done();
    return tk_exit_code();
}

static int exit_run(const char *script)
{
    fresh();
    if (exit_mouse) {
        t_mouse(TK_PRESS, 0, 2);
        t_mouse(TK_RELEASE, 0, 2);
    }
    t_keys(script);
    tk_init(&exit_app);
    tk_run();
    tk_done();
    return tk_exit_code();
}

static void test_two_exits(void)
{
    puts("TK 0.4: two ways out");
    unsetenv("DOSDEV_BACK");
    CHECK(tk_host_back() == 0, "no DOSDEV_BACK: tk_host_back is 0");
    CHECK(exit_run("<Alt-F><Snap><Esc><Alt-X>") == 0 && t_snap_has(" Exit ") && t_snap_has("Alt+X")
          && !t_snap_has("DOSDev") && !t_snap_has("to DOS") && ncmds == 1 && cmds[0] == C_EXIT,
          "...the File menu has one Exit, on Alt+X; the program gets its command; code 0");
    t_said[0] = 0;
    CHECK(exit_run("<Alt-F>x") == 0 && !t_said[0], "...File > Exit: code 0, nothing said");
    setenv("DOSDEV_BACK", "1", 1);
    CHECK(tk_host_back() == 1, "DOSDEV_BACK=1: tk_host_back is 1");
    CHECK(exit_run("<Alt-F><Snap><Esc><Alt-X>") == 100 && t_snap_has("Exit to DOSDev") && t_snap_has("Exit to DOS ")
          && ncmds == 1 && cmds[0] == C_EXIT, "...Exit to DOSDev (Alt+X) and Exit to DOS; Alt+X: code 100");
    CHECK(exit_run("<Alt-F>s") == 0 && ncmds == 1 && cmds[0] == C_EXIT,
          "...File > Exit to DOS: the same command for the program (the bit taken off), code 0");
    CHECK(exit_run("<Alt-F>x") == 100, "...File > Exit to DOSDev: code 100");
    CHECK(exit_run("<F10><Down><Down><Down>\n") == 0, "...Exit to DOS through F10 and the arrows: code 0");
    CHECK(exit_run("<Alt-F>s") == 0 && exit_run("<Alt-X>") == 100, "...after an Exit to DOS, the next Alt+X is 100 again");
    t_said[0] = 0;
    CHECK(exit_run("<Alt-F>s") == 0 && !strcmp(t_said, "This is a DOS prompt: type EXIT to go back to DOSDev."),
          "...Exit to DOS: one line at the DOS prompt says how to go back to DOSDev (TK 0.4.1)");
    t_said[0] = 0;
    CHECK(exit_run("<Alt-X>") == 100 && !t_said[0], "...Exit to DOSDev: nothing said");
    t_said[0] = 0;
    exit_run("<Alt-F>s");
    t_said[0] = 0;
    CHECK(tk_exit_code() == 0 && !t_said[0], "...said once, not at each call");
    exit_mouse = 1;
    CHECK(exit_run("<Down><Down>\n") == 0, "...and with the mouse on the bar");
    exit_mouse = 0;
    setenv("DOSDEV_BACK", "0", 1);
    CHECK(tk_host_back() == 0 && exit_run("<Alt-X>") == 0, "DOSDEV_BACK=0: as outside DOSDev");
    setenv("DOSDEV_BACK", "2", 1);
    CHECK(tk_host_back() == 0 && exit_run("<Alt-X>") == 0, "DOSDEV_BACK=2: as outside DOSDev (only 1, as DOSDev sets it, counts)");
    setenv("DOSDEV_BACK", "1 ", 1);
    CHECK(tk_host_back() == 0 && exit_run("<Alt-X>") == 0, "DOSDEV_BACK=\"1 \" (a space after it): as outside DOSDev");
    setenv("DOSDEV_BACK", "", 1);
    CHECK(tk_host_back() == 0 && exit_run("<Alt-X>") == 0, "DOSDEV_BACK set to nothing: as outside DOSDev");

    /* A quit the program declines: Exit to DOS chosen, then not left. A
     * later tk_quit from a key of the program's own ends as Alt+X would. */
    setenv("DOSDEV_BACK", "1", 1);
    declines = 1;
    CHECK(decline_run("<Alt-F>sq") == 100 && ndeclined == 1, "Exit to DOS declined, then a quit by a key of the program's: code 100");
    declines = 1;
    CHECK(decline_run("<Alt-F>s<Alt-F>s") == 0 && ndeclined == 1, "...Exit to DOS declined, then chosen again and taken: code 0");
    unsetenv("DOSDEV_BACK");
}

/* DOSBox-X keeps a folder's list; inside DOSDev, tk_rescan makes it read
 * the drive again (a file put there from Linux), outside it does nothing. */
static void test_rescan(void)
{
    puts("TK 0.4.2: tk_rescan");
    unsetenv("DOSDEV_THEME");
    unsetenv("DOSDEV_PALETTE");
    t_rescans = 0;
    tk_rescan("D:\\PROJ");
    CHECK(t_rescans == 0, "outside DOSDev: nothing (real DOS keeps no such list)");
    setenv("DOSDEV_THEME", "midnight", 1);
    tk_rescan("d:\\PROJ\\SRC");
    CHECK(t_rescans == 1 && t_rescan_drive == 'D', "inside DOSDev: that path's drive, D");
    tk_rescan("NOTES.TXT");
    CHECK(t_rescans == 1, "...a path with no drive: nothing (the caller gives a whole path)");
    unsetenv("DOSDEV_THEME");
}

/* The program a TK program starts doesn't get DOSDEV_BACK: it was started
 * by a TK program, not by DOSDev's menu, so its File menu has the one
 * Exit. The value is back after. */
static void test_exec_back(void)
{
    puts("TK 0.4 review: a program run gets DOSDEV_BACK empty");
    fresh();
    setenv("DOSDEV_BACK", "1", 1);
    t_nruns = 0;
    tk_exec("DX.EXE PIC.BMP", 0);
    CHECK(t_nruns == 1 && !strcmp(t_runs[0].back, ""), "while DX runs, DOSDEV_BACK is empty: DX shows one Exit");
    CHECK(getenv("DOSDEV_BACK") && !strcmp(getenv("DOSDEV_BACK"), "1") && tk_host_back(), "...and it is 1 again after");
    tk_exec("DE.EXE MAIN.C", 0);
    CHECK(t_nruns == 2 && !strcmp(t_runs[1].back, "") && tk_host_back(), "...also the second time");
    unsetenv("DOSDEV_BACK");
    t_nruns = 0;
    tk_exec("DX.EXE PIC.BMP", 0);
    CHECK(t_nruns == 1 && !strcmp(t_runs[0].back, "(unset)") && !getenv("DOSDEV_BACK"), "without it: still not set, then or after");
}

static void test_dialog_keys(void)
{
    puts("TK 0.4: Home and End in a question, as in a list or a menu");
    open_screen();
    t_keys("<End>\n");
    CHECK(tk_ask("Q", "Which?", "~O~ne|~T~wo|T~h~ree", 0) == 2, "End lights the last button");
    t_keys("<End><Home>\n");
    CHECK(tk_ask("Q", "Which?", "~O~ne|~T~wo|T~h~ree", 2) == 0, "Home the first");
    close_screen();
}

static void test_check(void)
{
    char a0[] = "HELLO.EXE", a1[] = "/check", a2[] = "D:\\CHECK.TXT", a3[] = "-CHECK", a4[] = "FILE.TXT";
    char *v1[] = { a0, a1, a2, NULL }, *v2[] = { a0, a4, NULL }, *v3[] = { a0, a3, NULL }, *v4[] = { a0, NULL };
    char p[600], line[40] = "";
    FILE *f;
    puts("TK 0.3 review: PROGRAM /CHECK FILE");
    fresh();
    t_keys("");
    CHECK(tk_check(3, v1, "HELLO 0.3") == 0 && t_inits == 1 && t_dones == 1 && t_kpos == 0,
          "/check FILE: the screen taken and given back, no key read, 0");
    snprintf(p, sizeof p, "%s/D/CHECK.TXT", work);
    f = fopen(p, "rb");
    if (f) {
        if (!fgets(line, sizeof line, f))
            line[0] = 0;
        fclose(f);
    }
    CHECK(!strcmp(line, "HELLO 0.3 ok\n"), "...FILE holds \"HELLO 0.3 ok\" and a line end");
    CHECK(tk_check(2, v2, "HELLO 0.3") == -1 && tk_check(1, v4, "HELLO 0.3") == -1, "no /CHECK: -1, nothing done");
    CHECK(tk_check(2, v3, "HELLO 0.3") == 1, "/CHECK without a file: 1");
    fresh();
    t_init_fail = 1;
    CHECK(tk_check(3, v1, "HELLO 0.3") == 1, "a screen too small: 1");
    fresh();
}

/* ---- main ------------------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    snprintf(work, sizeof work, "%s", argc > 1 ? argv[1] : "/tmp/tktests");
    mkdir(work, 0755);
    snprintf(t_root, sizeof t_root, "%s", work);
    unsetenv("DOSDEV_THEME");
    unsetenv("DOSDEV_PALETTE");
    test_drawing();
    test_themes();
    test_shapes();
    test_start();
    test_rows();
    test_key_and_mouse();
    test_lines();
    test_exec();
    test_ways_out();
    test_menus();
    test_menu_mouse();
    test_message();
    test_dialog_double();
    test_input();
    test_pick();
    test_manual();
    test_list();
    test_safe();
    make_tree();
    test_files();
    test_picker();
    test_ini();
    test_long_paths();
    test_atexit();
    test_box_limits();
    test_picker_hidden();
    test_tall_menu();
    test_input_max();
    test_shapes_null();
    test_ini_rename_fail();
    test_paging();
    test_shell_flag();
    test_own_loop();
    test_peek();
    test_status_parts();
    test_window_foot();
    test_mark_roles();
    test_reset_size();
    test_pointer();
    test_sizes();
    test_layout();
    test_review_02();
    test_file_calls();
    test_built_menus();
    test_progress();
    test_size_default();
    test_boxes_gone();
    test_keys_drop();
    test_wide_message();
    test_check();
    test_two_exits();
    test_exec_back();
    test_rescan();
    test_dialog_keys();
    printf("\nTK: %d passed, %d failed\n", t_passes, t_fails);
    return t_fails != 0;
}
