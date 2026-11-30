/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE. */
/* The example's tests: examples/HELLO.C, run from start to end on
 * scripted keys and mouse, as any program built on TK is tested. Its
 * main is compiled as hello_main (tests/run.sh: -Dmain=hello_main).
 *   hellot WORKDIR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "TKTEST.H"

int hello_main(int argc, char **argv);

static char work[200];

static char *at(const char *rel)
{
    static char p[400];
    snprintf(p, sizeof p, "%s/%s", work, rel);
    return p;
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

/* HELLO started in a folder of the tree (DOS's current folder), on the
 * keys queued and the script given. Returns its exit status. */
static int hello_in(const char *rel, const char *script)
{
    int st;
    if (chdir(at(rel))) {
        perror(at(rel));
        exit(2);
    }
    static char name[] = "HELLO.EXE";
    char *argv[] = { name, NULL };
    t_keys(script);
    st = hello_main(1, argv);
    return st;                         /* t_extra says how many keys it asked for after the script */
}

/*   D/PROJ/  LIBS/UTIL.C (5 bytes), GFX.C (212), MAIN.C (9,214), README.TXT (30)
 *   E/       (empty) */
static void make_tree(void)
{
    mkdir(at("D"), 0755);
    mkdir(at("E"), 0755);
    mkdir(at("D/PROJ"), 0755);
    mkdir(at("D/PROJ/LIBS"), 0755);
    make_file("D/PROJ/LIBS/UTIL.C", 5);
    make_file("D/PROJ/GFX.C", 212);
    make_file("D/PROJ/MAIN.C", 9214);
    make_file("D/PROJ/README.TXT", 30);
}

int main(int argc, char **argv)
{
    int r, st;
    setvbuf(stdout, NULL, _IOLBF, 0);
    snprintf(work, sizeof work, "%s", argc > 1 ? argv[1] : "/tmp/hellot");
    mkdir(work, 0755);
    snprintf(t_root, sizeof t_root, "%s", work);
    unsetenv("DOSDEV_PALETTE");
    unsetenv("DOSDEV_THEME");
    make_tree();
    puts("HELLO, the example");

    t_reset();
    {
        char a0[] = "HELLO.EXE", a1[] = "/CHECK", a2[] = "D:\\OUT.TXT", line[40] = "";
        char *argv[] = { a0, a1, a2, NULL };
        FILE *f;
        st = hello_main(3, argv);
        f = fopen(at("D/OUT.TXT"), "rb");
        if (f) {
            if (!fgets(line, sizeof line, f))
                line[0] = 0;
            fclose(f);
        }
        CHECK(st == 0 && t_inits == 1 && t_dones == 1 && t_kpos == 0 && !strcmp(line, "HELLO 0.4 ok\n"),
              "HELLO /CHECK FILE: started and stopped without a key, \"HELLO 0.4 ok\" in FILE, status 0");
    }
    t_reset();
    st = hello_in("D/PROJ", "<Alt-X>");
    CHECK(st == 0 && t_inits == 1 && t_dones == 1, "Alt+X leaves, with status 0, the screen given back");
    CHECK(t_has(0, " File  View  Help ") && t_attr(0, 1) == tk_attr[TK_A_MENUHOT], "the menu bar: File, View and Help");
    CHECK(t_char(1, 0) == TK_CH_TLL && t_has(1, " D:\\PROJ ") && t_char(22, 79) == TK_CH_BRR,
          "a window over the desktop, the folder's path as its title");
    r = t_find(" GFX.C");
    CHECK(r == 2 && t_has(3, " MAIN.C") && t_has(4, " README.TXT") && t_find("LIBS") < 0,
          "...listing the folder's files, and not its folders");
    CHECK(t_attr(2, 1) == tk_attr[TK_A_LISTSEL] && t_attr(3, 1) == tk_attr[TK_A_TEXT], "...the first file lit");
    CHECK(t_col(23, "GFX.C") == 1 && t_has(23, "3 files"), "the status row: the file lit, and how many there are");
    CHECK(t_has(24, "F1 Help") && t_has(24, "Enter Size") && t_has(24, "F3 Open") && t_has(24, "Alt+X Exit"),
          "the key row says what the keys do");

    t_reset();
    hello_in("D/PROJ", "<Down>\n<Snap>\n<Alt-X>");
    CHECK(t_snap_has(" Size ") && t_snap_has("MAIN.C is 9,214 bytes."), "Down, Enter: MAIN.C's size, in a message");
    t_reset();
    hello_in("D/PROJ", "<Down>\n\n<Alt-X>");
    CHECK(t_extra == 0 && t_has(23, "MAIN.C"), "...Enter closes it, and HELLO goes on");
    t_reset();
    t_mouse(TK_PRESS, 4, 10);
    t_mouse(TK_PRESS, 4, 10);
    hello_in("D/PROJ", "<Snap>\n<Alt-X>");
    CHECK(t_snap_has("README.TXT is 30 bytes."), "a double press on a file: its size");
    t_reset();
    t_mouse(TK_PRESS, 3, 10);
    hello_in("D/PROJ", "<Snap><Alt-X>");
    CHECK(!t_snap_has("bytes.") && t_has(23, "MAIN.C"), "...a single press only lights it");

    t_reset();
    hello_in("D/PROJ", "<F3><Snap>\n\n<Snap>\n<Alt-X>");
    CHECK(t_snap_has("D:\\PROJ\\LIBS\\UTIL.C is 5 bytes."), "F3: the file picker; LIBS, then UTIL.C: its size");
    t_reset();
    hello_in("D/PROJ", "<Alt-F>o<Esc><Alt-X>");
    CHECK(t_extra == 0, "File > Open is the same, and Esc in the picker goes back");
    t_reset();
    hello_in("D/PROJ", "<Alt-F><Snap><Esc><Alt-X>");
    CHECK(t_snap_has("Open...") && t_snap_has("F3") && t_snap_has("Exit") && t_snap_has("Alt+X"),
          "the File menu: Open... F3 and Exit Alt+X");
    t_reset();
    st = hello_in("D/PROJ", "<Alt-F>x");
    CHECK(st == 0 && t_extra == 0, "File > Exit leaves");
    setenv("DOSDEV_BACK", "1", 1);
    t_reset();
    st = hello_in("D/PROJ", "<Alt-F><Snap><Esc><Alt-X>");
    CHECK(st == 100 && t_snap_has("Exit to DOSDev") && t_snap_has("Exit to DOS "),
          "started from DOSDev's menu: Exit to DOSDev and Exit to DOS; Alt+X ends with 100");
    t_reset();
    st = hello_in("D/PROJ", "<Alt-F>s");
    CHECK(st == 0, "...File > Exit to DOS ends with 0");
    {
        char a0[] = "HELLO.EXE", a1[] = "/CHECK", a2[] = "D:\\OUT2.TXT";
        char *argv[] = { a0, a1, a2, NULL };
        t_reset();
        CHECK(hello_main(3, argv) == 0, "...and /CHECK still ends with 0");
    }
    unsetenv("DOSDEV_BACK");

    t_reset();
    hello_in("D/PROJ", "<F1><Snap>\n<Snap><Esc><Down>\n<Snap><Esc><Esc><Alt-X>");
    CHECK(t_snap_has("  (2 of 2)"), "F1: the manual, with two topics");
    t_reset();
    hello_in("D/PROJ", "<Alt-H><Snap><Esc><Alt-X>");
    CHECK(t_snap_has("Manual") && t_snap_has("About"), "the Help menu: Manual and About");
    t_reset();
    hello_in("D/PROJ", "<Alt-H>a<Snap>\n<Alt-X>");
    CHECK(t_snap_has(" About HELLO ") && t_snap_has("DOSDev Toolkit") && t_snap_has("HELLO 0.4"), "Help > About says what HELLO is");

    t_reset();
    hello_in("D/PROJ", "<Alt-V><Snap><Esc><Alt-X>");
    CHECK(t_has(0, " File  View  Help ") && t_snap_has("Screen size..."), "View > Screen size...");
    t_reset();
    hello_in("D/PROJ", "<Alt-V>s<End>\n<Snap><Alt-X>");
    /* the screen kept by <Snap> was 132 x 60: its cells, 132 to a row */
    CHECK((t_snap[1 * 132 + 131] & 0xFF) == TK_CH_TRR && (t_snap[57 * 132 + 131] & 0xFF) == TK_CH_BRR
          && (t_snap[59 * 132 + 1] & 0xFF) == 'F', "...132 x 60 chosen: the window and the rows across the new screen");
    CHECK(t_rows == 25 && t_cols == 80, "...and DOS's 80 x 25 back when HELLO ends");
    t_reset();
    setenv("DOSDEV_SCREEN", "132x43", 1);
    hello_in("D/PROJ", "<Snap><Alt-X>");
    unsetenv("DOSDEV_SCREEN");
    CHECK((t_snap[42 * 132 + 1] & 0xFF) == 'F' && (t_snap[1 * 132 + 131] & 0xFF) == TK_CH_TRR,
          "DOSDEV_SCREEN=132x43: HELLO starts at DOSDev's size");
    t_reset();
    setenv("DOSDEV_SCREEN", "nonsense", 1);
    hello_in("D/PROJ", "<Snap><Alt-X>");
    unsetenv("DOSDEV_SCREEN");
    CHECK(t_has(24, "F1 Help"), "...a value it can't use is passed over: DOS's 80 x 25");
    t_reset();
    hello_in("E", "\n<Alt-X>");
    CHECK(t_has(23, "No files here.") && t_extra == 0, "an empty folder: the status row says so, and Enter does nothing");
    t_reset();
    t_init_fail = 1;
    fflush(stderr);
    {
        int err = dup(2);              /* HELLO's sentence goes to stderr: kept out of the test's output */
        if (!freopen("/dev/null", "w", stderr))
            return 2;
        st = hello_in("D/PROJ", "");
        fflush(stderr);
        dup2(err, 2);
        close(err);
    }
    CHECK(st == 1 && t_shows == 0, "a screen too small: HELLO says so and ends with status 1");

    printf("\nHELLO: %d passed, %d failed\n", t_passes, t_fails);
    return t_fails != 0;
}
