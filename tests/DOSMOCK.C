/* TKDOS.C on Linux, against a pretend DOS. The calls TKDOS.C makes to
 * DJGPP's library and to the BIOS (through __dpmi_int) are answered here,
 * and each one that changes the machine is written down in a log, in
 * order: "crit+" (TK's critical-error handler in), "crit-" (DOS's back),
 * "ctrlc0" and "ctrlc1" (DJGPP's Ctrl+C off and on), "shape" (one
 * character's shape written), "dac" (one colour register written),
 * "mode" (a video mode set), "font8" (the 8x8 font, for 50 lines),
 * "mouse-" and "mouse+" (the pointer hidden and shown), "blink1",
 * "screen" (DOS's screen put back), "run" (a program run). The tests
 * then check the order: that what TK changed is put back before a
 * program runs and when TK ends, and taken again after.
 *
 * It cannot check that the BIOS, the VGA or a mouse driver do what TKDOS.C
 * expects of them: only a real DOS can. */
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <crt0.h>
#include <dir.h>
#include <dpmi.h>
#include <go32.h>
#include <pc.h>
#include <sys/exceptn.h>
#include <sys/farptr.h>
#include <sys/movedata.h>
#include "TK.H"

static int passes, fails;
#define CHECK(cond, what) do { if (cond) passes++; else { fails++; printf("  FAIL  %s (line %d)\n", what, __LINE__); } } while (0)

/* ---- the log ------------------------------------------------------------------ */

static char logbuf[32768];
static int log_fd = -1;                /* a crash test's pipe: the log goes there too */

static void note(const char *s)
{
    if (strlen(logbuf) + strlen(s) + 2 < sizeof logbuf) {
        strcat(logbuf, s);
        strcat(logbuf, " ");
    }
    if (log_fd >= 0 && (write(log_fd, s, strlen(s)) < 0 || write(log_fd, " ", 1) < 0))
        log_fd = -1;
}

static void clear_log(void) { logbuf[0] = 0; }

/* Where word first appears in the log (from from), or -1. */
static int at(const char *word, int from)
{
    char w[40];
    const char *p;
    snprintf(w, sizeof w, "%s ", word);
    if (from < 0 || from > (int)strlen(logbuf))
        return -1;
    for (p = logbuf + from; (p = strstr(p, w)) != NULL; p++)
        if (p == logbuf || p[-1] == ' ')
            return (int)(p - logbuf);
    return -1;
}

/* Where word last appears, or -1. */
static int last(const char *word)
{
    int i = -1, j;
    while ((j = at(word, i + 1)) >= 0)
        i = j;
    return i;
}

static int count(const char *word)
{
    int n = 0, i = -1;
    while ((i = at(word, i + 1)) >= 0)
        n++;
    return n;
}

/* ---- the pretend machine --------------------------------------------------------- */

unsigned short _dos_ds;
unsigned long __tb = 0x10000;
int _crt0_startup_flags;

/* The driver's count of hides: 0 shows the pointer; function 2 takes one
 * off, function 1 adds one back, up to 0. */
static int m_pointer = -1;
static int m_rows = 25, m_cols = 80, m_mode = 3, m_points = 16, m_vga = 1, m_mouse = 1, m_ctrl_c = 1;
static unsigned short keyq[32];
static int khead, ktail;
static void (*during_run)(void);       /* what a program "does" while it runs */

int ScreenRows(void) { return m_rows; }
int ScreenCols(void) { return m_cols; }
void ScreenUpdate(const void *v) { (void)v; note("screen"); }
void ScreenUpdateLine(const void *v, int r) { (void)v; (void)r; }
void ScreenRetrieve(void *v) { memset(v, 0, (size_t)m_rows * m_cols * 2); }
void ScreenSetCursor(int r, int c) { (void)r; (void)c; }
void ScreenGetCursor(int *r, int *c) { *r = *c = 0; }
void ScreenClear(void) { note("screen"); }
unsigned char inportb(unsigned short port) { (void)port; return 0; }
void outportb(unsigned short port, unsigned char data) { (void)port; (void)data; }
void outportw(unsigned short port, unsigned short data) { (void)port; (void)data; }
void dosmemput(const void *b, size_t n, unsigned long off) { (void)b; (void)n; (void)off; }
void dosmemget(unsigned long off, size_t n, void *b) { (void)off; memset(b, 0, n); }
void _fixpath(const char *in, char *out) { (void)in; strcpy(out, "c:/work"); }
int __dpmi_get_and_disable_virtual_interrupt_state(void) { return 1; }
int __dpmi_get_and_set_virtual_interrupt_state(int s) { return s; }
void __dpmi_yield(void) { }
int __dpmi_allocate_dos_memory(int paras, int *sel) { (void)paras; *sel = 1; return 0x9000; }
int __dpmi_get_real_mode_interrupt_vector(int v, __dpmi_raddr *a) { (void)v; a->segment = 0x70; a->offset16 = 0; return 0; }
int __dpmi_set_real_mode_interrupt_vector(int v, __dpmi_raddr *a)
{
    if (v == 0x24)
        note(a->segment == 0x9000 ? "crit+" : "crit-");
    return 0;
}
int __djgpp_set_ctrl_c(int on) { int was = m_ctrl_c; m_ctrl_c = on; note(on ? "ctrlc1" : "ctrlc0"); return was; }
int findfirst(const char *p, struct ffblk *f, int a) { (void)p; (void)f; (void)a; return -1; }
int findnext(struct ffblk *f) { (void)f; return -1; }
static int disk = 2;
int getdisk(void) { return disk; }
int setdisk(int d) { if (d >= 2 && d < 4) disk = d; return 4; }

unsigned char _farpeekb(unsigned short sel, unsigned long off)
{
    (void)sel;
    return off == 0x449 ? (unsigned char)m_mode : 0;
}

unsigned short _farpeekw(unsigned short sel, unsigned long off)
{
    (void)sel;
    if (off == 0x485) return (unsigned short)m_points;
    if (off == 0x41A) return (unsigned short)(0x1E + 2 * khead);
    if (off == 0x41C) return (unsigned short)(0x1E + 2 * ktail);
    if (off >= 0x41E && off < 0x41E + 64) return keyq[(off - 0x41E) / 2];
    return 0;
}

unsigned long _farpeekl(unsigned short sel, unsigned long off) { (void)sel; (void)off; return 0; }

int __dpmi_int(int vec, __dpmi_regs *r)
{
    if (vec == 0x10) {
        int ax = r->x.ax;
        if (ax == 0x1A00 && m_vga) {
            r->h.al = 0x1A;
            r->h.bl = 8;
        } else if (r->h.ah == 0) {
            m_mode = r->h.al;
            m_rows = 25;
            m_points = 16;
            note("mode");
        } else if (ax == 0x1112) {
            m_rows = 50;
            m_points = 8;
            note("font8");
        } else if (ax == 0x1100)
            note("shape");
        else if (ax == 0x1010)
            note("dac");
        else if (ax == 0x1007)
            r->h.bh = r->h.bl;
        else if (ax == 0x1003 && r->h.bl)
            note("blink1");
    } else if (vec == 0x33) {
        int ax = r->x.ax;
        if (ax == 0)
            { r->x.ax = m_mouse ? 0xFFFF : 0; m_pointer = -1; }   /* a reset hides the pointer */
        else if (ax == 1) {
            note("mouse+");
            if (m_pointer < 0)
                m_pointer++;
        } else if (ax == 2) {
            note("mouse-");
            m_pointer--;
        }
        else if (ax == 3)
            r->x.bx = r->x.cx = r->x.dx = 0;
        else if (ax == 0x11)
            r->x.ax = 0;
    } else if (vec == 0x16 && r->h.ah == 0x10) {
        r->x.ax = khead < ktail ? keyq[khead++] : 0;
    } else if (vec == 0x21 && r->h.ah == 0x36)
        r->x.ax = 1;
    return 0;
}

/* A program: the log says so, and it does what during_run says. */
int system(const char *cmd)
{
    (void)cmd;
    note("run");
    if (during_run)
        during_run();
    return 0;
}

static void key_in(unsigned short k) { keyq[ktail++] = k; }

/* ---- the tests ------------------------------------------------------------------------- */

static const unsigned char codes[2] = { 0xC6, 0xB5 };
static const unsigned char dots[32];
static unsigned char rgb[48];

static void fresh(void)
{
    m_rows = 25;
    m_cols = 80;
    m_mode = 3;
    m_points = 16;
    khead = ktail = 0;
    during_run = NULL;
    clear_log();
}

static void program_sets_mode(void) { m_mode = 0x13; m_rows = 25; m_points = 16; }
static void program_sets_25(void) { m_rows = 25; m_points = 16; }

static void test_platform(void)
{
    int run, i;
    puts("TKDOS.C, on a pretend DOS");
    fresh();
    m_cols = 40;
    CHECK(tk_plat_init() == -1 && logbuf[0] == 0, "a screen under 80 columns: -1, and nothing changed");
    fresh();
    CHECK(tk_plat_init() == 0 && at("crit+", 0) >= 0 && at("ctrlc0", 0) >= 0 && tk_plat_rows() == 25,
          "taking the screen: TK's critical-error handler in, DJGPP's Ctrl+C off");
    clear_log();
    CHECK(tk_plat_shapes(codes, dots, 2, 16) == 0 && count("shape") == 2 && at("mouse-", 0) < at("shape", 0)
          && last("mouse+") > last("shape"), "shapes: two characters written, with the mouse pointer off");
    CHECK(tk_plat_shapes(codes, dots, 2, 8) == -1, "...a height the font hasn't: -1");
    clear_log();
    tk_plat_shapes_done();
    CHECK(count("shape") == 2 && at("mouse-", 0) < at("shape", 0) && last("mouse+") > last("shape"),
          "...put back, with the pointer off too");
    clear_log();
    tk_plat_shapes_done();
    CHECK(logbuf[0] == 0, "...and putting them back twice does nothing the second time");
    for (i = 0; i < 48; i++)
        rgb[i] = (unsigned char)(i * 5);
    clear_log();
    tk_plat_palette(rgb);
    CHECK(count("dac") == 16, "the theme's colours: 16 registers written");

    tk_plat_shapes(codes, dots, 2, 16);
    clear_log();
    tk_plat_run("PROG.EXE", 0);
    run = at("run", 0);
    CHECK(run > 0 && at("crit-", 0) >= 0 && at("crit-", 0) < run, "running a program: DOS's critical-error handler back first");
    CHECK(at("shape", 0) >= 0 && last("shape") < run, "...the display's own shapes back first");
    CHECK(at("dac", 0) >= 0 && at("dac", 0) < run && at("mouse-", 0) < run && at("blink1", 0) < run && at("screen", 0) < run,
          "...DOS's colours, no pointer, blinking, and DOS's screen, first");
    CHECK(at("crit+", run) > run && at("dac", run) > run && at("mouse+", run) > run,
          "...after it: TK's handler, colours and pointer again");
    CHECK(at("shape", run) < 0, "...and its shapes are given again by TK's own code, not here");
    fresh();
    during_run = program_sets_mode;
    tk_plat_run("GAME.EXE", 0);
    run = at("run", 0);
    CHECK(at("mode", run) > run && m_mode == 3, "a program that leaves another video mode: TK's mode set again");
    during_run = NULL;
    fresh();
    CHECK(tk_plat_lines(50) == 50 && at("mode", 0) >= 0 && at("font8", 0) > at("mode", 0), "50 lines: the mode, then the 8x8 font");
    clear_log();
    during_run = program_sets_25;
    tk_plat_run("TOOL.EXE", 0);
    run = at("run", 0);
    CHECK(at("font8", 0) < 0 || at("font8", 0) > run, "(before the program: not 50 lines)");
    CHECK(at("font8", run) > run && tk_plat_rows() == 50, "...a program that leaves 25: TK's 50 come back");
    during_run = NULL;
    key_in(0x1E61);
    clear_log();
    {
        int out = dup(1), null = open("/dev/null", O_WRONLY);   /* "Press a key to go back." */
        fflush(stdout);
        dup2(null, 1);
        tk_plat_run("X.BAT", TK_EXEC_PAUSE);
        fflush(stdout);
        dup2(out, 1);
        close(null);
        close(out);
    }
    CHECK(khead == 1, "TK_EXEC_PAUSE waits for a key after the program");
    {
        char said[200];
        FILE *f;
        int out = dup(1), fd = open("dosmock.out", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        size_t n;
        clear_log();
        fflush(stdout);
        dup2(fd, 1);
        tk_plat_run("COMMAND.COM", TK_EXEC_SHELL);
        fflush(stdout);
        dup2(out, 1);
        close(fd);
        close(out);
        f = fopen("dosmock.out", "rb");
        n = f ? fread(said, 1, sizeof said - 1, f) : 0;
        said[n] = 0;
        if (f)
            fclose(f);
        remove("dosmock.out");
        CHECK(strstr(said, "Type EXIT to come back.") != NULL && at("crit-", 0) < at("run", 0),
              "TK_EXEC_SHELL: \"Type EXIT to come back.\" is written before the prompt runs");
    }

    clear_log();
    tk_plat_palette(rgb);
    tk_plat_shapes(codes, dots, 2, 8);
    clear_log();
    tk_plat_done();
    CHECK(at("crit-", 0) >= 0 && at("ctrlc1", 0) > 0 && at("dac", 0) >= 0 && at("blink1", 0) >= 0 && at("screen", 0) >= 0,
          "giving the screen back: DOS's handler, Ctrl+C, colours, blinking and screen");
    CHECK(at("shape", 0) >= 0 && at("mode", 0) >= 0 && m_rows == 25, "...the shapes, and DOS's 25 lines");
    CHECK(m_pointer < 0, "...and the mouse pointer hidden, as the driver counts");
    clear_log();
    tk_plat_done();
    CHECK(at("crit-", 0) < 0, "...and DOS's handler is put back only once");
}

static void test_keys(void)
{
    static const struct { unsigned short bios; int key; const char *what; } v[] = {
        { 0x2E03, TK_CTRL | 'C', "Ctrl+C is a key" }, { 0x2D00, TK_ALT | 'X', "Alt+X" }, { 0x4400, TK_F10, "F10" },
        { 0x1C0D, TK_ENTER, "Enter" }, { 0x011B, TK_ESC, "Esc" }, { 0x48E0, TK_UP, "the arrow keys' Up" },
        { 0x0F00, TK_SHIFT | TK_TAB, "Shift+Tab" }, { 0x1E61, 'a', "a letter" }, { 0x5D00, TK_SHIFT | TK_F10, "Shift+F10" },
    };
    char what[80];
    int i;
    puts("TKDOS.C: keys");
    fresh();
    tk_plat_init();
    for (i = 0; i < (int)(sizeof v / sizeof v[0]); i++) {
        khead = ktail = 0;
        key_in(v[i].bios);
        snprintf(what, sizeof what, "%s (%04X)", v[i].what, v[i].bios);
        CHECK(tk_plat_pending() && tk_plat_key() == v[i].key, what);
    }
    khead = ktail = 0;
    CHECK(!tk_plat_pending(), "no key waiting: tk_plat_pending says 0");
    key_in(0x011B);
    CHECK(tk_plat_peek() == TK_ESC && tk_plat_peek() == TK_ESC && khead == 0, "tk_plat_peek: Esc, left in the BIOS's buffer");
    CHECK(tk_plat_key() == TK_ESC && tk_plat_peek() == TK_NONE, "...then taken by tk_plat_key; none left: TK_NONE");
    khead = ktail = 0;
    key_in(0x0000);                    /* what the BIOS puts in its buffer for Ctrl+Break */
    CHECK(!tk_plat_pending(), "Ctrl+Break (0000h from the BIOS): not a key TK gives, so not pending");
    key_in(0x1E61);
    CHECK(tk_plat_key() == 'a' && khead == 2, "...and tk_plat_key passes over it to the next key");
    tk_plat_done();
}

/* The same through TK's own calls: tk_exec and tk_done. */
static void test_through_tk(void)
{
    int run, fd[2], st = 0, n;
    char got[4096];
    pid_t pid;
    puts("TKDOS.C under TK's calls");
    fresh();
    tk_init(NULL);
    tk_shapes(codes, 2, dots, dots);
    clear_log();
    tk_exec("PROG.EXE", 0);
    run = at("run", 0);
    CHECK(at("crit-", 0) < run && last("shape") > run && at("crit+", run) > run,
          "tk_exec: the handler off and the shapes back around the program, both again after");
    clear_log();
    tk_done();
    CHECK(at("shape", 0) >= 0 && at("crit-", 0) >= 0 && at("ctrlc1", 0) >= 0, "tk_done: shapes, handler and Ctrl+C put back");

    /* a crash, in a child: what is put back reaches the parent through a pipe */
    if (pipe(fd))
        return;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        struct rlimit no = { 0, 0 };
        setrlimit(RLIMIT_CORE, &no);
        close(fd[0]);
        fresh();
        setenv("DOSDEV_PALETTE", "1013182e34408fb5737f9fc09a35408e6f8fa0704a98a3b64c566a5e81aca3be8c88c0d0d08770b48eadf3d58feceff4", 1);
        tk_init(NULL);
        tk_shapes(codes, 2, dots, dots);
        log_fd = fd[1];
        raise(SIGSEGV);
        _exit(8);
    }
    close(fd[1]);
    n = 0;                             /* to the end: the child writes in many pieces */
    for (;;) {
        int k = (int)read(fd[0], got + n, sizeof got - 1 - n);
        if (k <= 0)
            break;
        n += k;
    }
    close(fd[0]);
    got[n > 0 ? n : 0] = 0;
    waitpid(pid, &st, 0);
    CHECK(WIFSIGNALED(st) && WTERMSIG(st) == SIGSEGV && strstr(got, "shape") && strstr(got, "dac") && strstr(got, "crit-")
          && strstr(got, "ctrlc1") && strstr(got, "screen") && strstr(got, "mouse-"),
          "a crash: shapes, colours, the pointer, the handler, Ctrl+C and DOS's screen put back, then the program ends by its signal");
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    unsetenv("DOSDEV_PALETTE");
    unsetenv("DOSDEV_THEME");
    test_platform();
    test_keys();
    test_through_tk();
    printf("\nTKDOS.C: %d passed, %d failed\n", passes, fails);
    return fails != 0;
}
