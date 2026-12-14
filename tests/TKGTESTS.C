/* TKGTESTS.C - TKG's tests, on Linux: HELLOG, the example, is run from
 * start to end on the pretend machine (host/TKGHOST.C) with a script of
 * keys and mouse presses, and what it left behind is checked: the files
 * it saved, its exit code, the screen's size.
 *
 * Part of TK, the DOSDev Toolkit. Free for any use: see LICENSE.
 *   sh tests/run.sh      (or: make test)
 *
 * A script that runs out while the program still waits for a key ends
 * the test with code 3 and saves the screen as stuck.ppm: the picture
 * shows where it was waiting.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "TKG.H"
#include "TKGHOST.H"

int hello_main(void);                   /* HELLOG's main, renamed by run.sh */

static int checks, failures;

static void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failures++;
        printf("FAILED: %s\n", what);
    }
}

/* HELLOG's picture is 32 squares across and 24 down, a byte each. */
enum { COLS = 32, ROWS = 24 };
static unsigned char saved[ROWS][COLS];

static int read_picture(const char *name)
{
    FILE *f = fopen(name, "rb");
    size_t n;
    memset(saved, 255, sizeof saved);
    if (!f)
        return 0;
    n = fread(saved, 1, sizeof saved, f);
    fclose(f);
    return n == sizeof saved;
}

static int squares_set(void)
{
    int r, c, n = 0;
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            n += saved[r][c] != 0;
    return n;
}

/* The middle of a square, as HELLOG's place() lays the picture out:
 * on the big screen squares of 17 pixels from 48, 36; on the small one
 * squares of 6 from 64, 28. */
static void press_square(int r, int c, int small, int button)
{
    int x = small ? 64 + c * 6 + 3 : 48 + c * 17 + 8;
    int y = small ? 28 + r * 6 + 3 : 36 + r * 17 + 8;
    tkg_host_mouse(x, y, button);
    tkg_host_mouse(x, y, 0);
}

static void save_as(const char *name)
{
    tkg_host_key(TK_F2);
    tkg_host_key(TK_CTRL | 'Y');        /* the name offered is cleared (Ctrl+Y: the whole line) */
    tkg_host_keys(name);
    tkg_host_key(TK_ENTER);
}

int main(void)
{
    int rc;

    /* 1. Draw with the mouse, save by the file dialog, leave. */
    tkg_host_reset();
    press_square(2, 3, 0, 1);
    press_square(5, 7, 0, 1);
    press_square(5, 7, 0, 2);           /* the right button rubs out */
    tkg_host_mouse(48 + 8, 36 + 10 * 17 + 8, 1);        /* a drag along row 10 */
    tkg_host_mouse(48 + 17 + 8, 36 + 10 * 17 + 8, 1);
    tkg_host_mouse(48 + 34 + 8, 36 + 10 * 17 + 8, 1);
    tkg_host_mouse(48 + 34 + 8, 36 + 10 * 17 + 8, 0);
    save_as("t1");
    tkg_host_key(TK_ALT | 'X');
    rc = hello_main();
    check(rc == 0, "1: the exit code is 0 outside DOSDev");
    check(tkg_host_left() == 0, "1: every step of the script was used");
    check(read_picture("t1.HLO"), "1: t1.HLO was saved, with the ending added");
    check(saved[2][3] == 14, "1: a press of the left button paints in ink 14");
    check(saved[5][7] == 0, "1: the right button rubs out");
    check(saved[10][0] == 14 && saved[10][1] == 14 && saved[10][2] == 14, "1: a drag paints along its way");
    check(squares_set() == 4, "1: nothing else was painted");

    /* 2. New (by the menu and the hot letter of its question's button),
     * then Open the file by its first letter in the list, and save it
     * under another name: the same picture. */
    tkg_host_reset();
    tkg_host_key(TK_F10);
    tkg_host_key(TK_ENTER);             /* File > New */
    tkg_host_key('c');                  /* Clear */
    tkg_host_key(TK_F3);
    tkg_host_key('t');                  /* the list: the name starting with t */
    tkg_host_key(TK_ENTER);
    tkg_host_key(TK_F2);                /* the name offered is the file's own: t1.HLO */
    tkg_host_key(TK_HOME);
    tkg_host_keys("x");
    tkg_host_key(TK_ENTER);
    tkg_host_key(TK_ALT | 'X');
    rc = hello_main();
    check(rc == 0 && tkg_host_left() == 0, "2: ran to its end");
    check(read_picture("xt1.HLO"), "2: saved under the name edited");
    check(saved[2][3] == 14 && squares_set() == 4, "2: New, then Open, brought the picture back");

    /* 3. Another ink from the list, the small screen, the mouse there. */
    tkg_host_reset();
    tkg_host_key('i');
    tkg_host_key(TK_HOME);
    tkg_host_key(TK_DOWN);
    tkg_host_key(TK_ENTER);             /* ink 1 */
    press_square(0, 0, 0, 1);
    tkg_host_key('m');                  /* 320 x 200 */
    press_square(23, 31, 1, 1);
    save_as("t3");
    tkg_host_key(TK_ALT | 'X');
    rc = hello_main();
    check(rc == 0 && tkg_host_left() == 0, "3: ran to its end");
    check(tkg_w == 320 && tkg_h == 200 && tkg_ch == 8 && tkg_bar == 12, "3: the small screen's sizes");
    check(read_picture("t3.HLO"), "3: saved");
    check(saved[0][0] == 1, "3: the ink chosen from the list is painted with");
    check(saved[23][31] == 1, "3: the mouse finds the last square on the small screen");

    /* 4. Started from DOSDev's menu: two ways out, two codes. */
    setenv("DOSDEV_BACK", "1", 1);
    tkg_host_reset();
    tkg_host_key(TK_ALT | 'X');
    rc = hello_main();
    check(rc == 100, "4: Alt+X from DOSDev's menu ends with 100");
    check(tkg_w == 640 && tkg_h == 480 && tkg_ch == 16 && tkg_bar == 24, "4: a new start is on the big screen");
    tkg_host_reset();
    tkg_host_key(TK_F10);
    tkg_host_key(TK_UP);                /* the last item: Exit to DOS */
    tkg_host_key(TK_ENTER);
    rc = hello_main();
    check(rc == 0, "4: Exit to DOS ends with 0");
    unsetenv("DOSDEV_BACK");

    /* 5. A machine without the big screen: the small one is used. */
    setenv("TKG_HOST_SMALL_ONLY", "1", 1);
    tkg_host_reset();
    tkg_host_key(TK_F1);
    tkg_host_key(TK_ENTER);
    tkg_host_key(TK_ALT | 'X');
    rc = hello_main();
    check(rc == 0 && tkg_w == 320, "5: without the big screen the program runs on the small one");

    printf("TKG: %d checks, %d failed\n", checks, failures);
    return failures != 0;
}
