/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE. */
/* TKDOS.C on Linux, against a pretend DOS. The calls TKDOS.C makes to
 * DJGPP's library and to the BIOS (through __dpmi_int) are answered here,
 * and each one that changes the machine is written down in a log, in
 * order: "crit+" (TK's critical-error handler in), "crit-" (DOS's back),
 * "ctrlc0" and "ctrlc1" (DJGPP's Ctrl+C off and on), "shape" (one
 * character's shape written), "dac" (one colour register written),
 * "mode" (a video mode set), "font8" (the 8x8 font, for 50 lines),
 * "mouse-" and "mouse+" (the driver's pointer hidden and shown), "mreset"
 * (the mouse driver reset, which hides its pointer), "vesa" (a VESA mode
 * set), "cell" (one cell written straight to the screen), "blink1",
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
#include <errno.h>
#include <sys/stat.h>
#include <crt0.h>
#include <dir.h>
#include <dpmi.h>
#include <go32.h>
#include <pc.h>
#include <sys/exceptn.h>
#include <sys/farptr.h>
#include <sys/movedata.h>
#include <sys/vfs.h>
#include <stdarg.h>
#include <io.h>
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
static int m_scan = 2, m_vesa, m_vesa_bios = 1, m_vesa_fail;   /* scan lines (0 200, 1 350, 2 400); the VESA mode */
static int m_mx, m_my, m_buttons;      /* the mouse, in the driver's virtual pixels */
static int m_wheel, m_steps;           /* a wheel the driver reports, and its steps since last asked */
static int yield_key;                  /* a key that arrives the next time TKDOS.C rests */
static int cell_row = -1, cell_col = -1;
static unsigned short cell_value;      /* the last cell written by _farpokew */
static int m_no7139, m_7100ok;         /* 7139h not there (no long names); 7139h done, AX left 7100h */
static unsigned char mem[0x30000];     /* DOS memory, as far as the transfer buffer and the VESA list */
static unsigned short keyq[32];
static int khead, ktail;
static void (*during_run)(void);       /* what a program "does" while it runs */

int ScreenRows(void) { return m_rows; }
int ScreenCols(void) { return m_cols; }
/* DOS's text, as kept and put back: each cell of row r holds 'A' + r % 26,
 * so a test can see which rows were put back. */
static unsigned short put_back[132 * 60];
static int m_crow;                     /* the cursor's row */
void ScreenUpdate(const void *v) { memcpy(put_back, v, (size_t)m_rows * m_cols * 2); note("screen"); }
void ScreenUpdateLine(const void *v, int r) { (void)v; (void)r; }
void ScreenRetrieve(void *v)
{
    unsigned short *c = v;
    int i;
    for (i = 0; i < m_rows * m_cols; i++)
        c[i] = (unsigned short)(0x0700 | ('A' + (i / m_cols) % 26));
}
void ScreenSetCursor(int r, int c) { (void)r; (void)c; }
void ScreenGetCursor(int *r, int *c) { *r = m_crow; *c = 0; }
void ScreenClear(void) { note("clear"); }
unsigned char inportb(unsigned short port) { (void)port; return 0; }
void outportb(unsigned short port, unsigned char data) { (void)port; (void)data; }
void outportw(unsigned short port, unsigned short data) { (void)port; (void)data; }
void dosmemput(const void *b, size_t n, unsigned long off) { if (off + n <= sizeof mem) memcpy(mem + off, b, n); }
void dosmemget(unsigned long off, size_t n, void *b)
{
    if (off + n <= sizeof mem)
        memcpy(b, mem + off, n);
    else
        memset(b, 0, n);
}
unsigned long ScreenPrimary = 0xB8000;
static int m_break;                    /* the BIOS's byte at 0040:0071 */
void _farpokeb(unsigned short sel, unsigned long off, unsigned char v)
{
    (void)sel;
    if (off == 0x471) {
        m_break = v;
        note("break");
    }
}
void _farpokew(unsigned short sel, unsigned long off, unsigned short v)
{
    (void)sel;
    if (off == 0x41A) {                /* the keyboard buffer's head */
        khead = (v - 0x1E) / 2;
        note("kbdhead");
        return;
    }
    note("cell");
    cell_row = (int)((off - ScreenPrimary) / 2) / m_cols;
    cell_col = (int)((off - ScreenPrimary) / 2) % m_cols;
    cell_value = v;
}
void _fixpath(const char *in, char *out) { (void)in; strcpy(out, "c:/work"); }
int __dpmi_get_and_disable_virtual_interrupt_state(void) { return 1; }
int __dpmi_get_and_set_virtual_interrupt_state(int s) { return s; }
static void key_in(unsigned short k);
void __dpmi_yield(void)
{
    if (yield_key) {
        key_in((unsigned short)yield_key);
        yield_key = 0;
    }
}
int __dpmi_allocate_dos_memory(int paras, int *sel) { (void)paras; *sel = 1; return 0x9000; }
int __dpmi_get_real_mode_interrupt_vector(int v, __dpmi_raddr *a) { (void)v; a->segment = 0x70; a->offset16 = 0; return 0; }
int __dpmi_set_real_mode_interrupt_vector(int v, __dpmi_raddr *a)
{
    if (v == 0x24)
        note(a->segment == 0x9000 ? "crit+" : "crit-");
    return 0;
}
int __djgpp_set_ctrl_c(int on) { int was = m_ctrl_c; m_ctrl_c = on; note(on ? "ctrlc1" : "ctrlc0"); return was; }
/* One name (no wildcard): the host's file of that name, so tk_plat_stat
 * sees what is there; a pattern finds nothing. */
int findfirst(const char *p, struct ffblk *f, int a)
{
    struct stat st;
    (void)a;
    if (strpbrk(p, "*?") || stat(p, &st))
        return -1;
    memset(f, 0, sizeof *f);
    snprintf(f->ff_name, sizeof f->ff_name, "%s", strrchr(p, '/') ? strrchr(p, '/') + 1 : p);
    f->ff_attrib = S_ISDIR(st.st_mode) ? 0x10 : 0x20;
    f->ff_fsize = S_ISDIR(st.st_mode) ? 0 : (unsigned long)st.st_size;
    return 0;
}
int findnext(struct ffblk *f) { (void)f; return -1; }
static int disk = 2;
int getdisk(void) { return disk; }
int setdisk(int d) { if (d >= 2 && d < 4) disk = d; return 4; }

unsigned char _farpeekb(unsigned short sel, unsigned long off)
{
    (void)sel;
    return off == 0x449 ? (unsigned char)m_mode : off == 0x471 ? (unsigned char)m_break : 0;
}

unsigned short _farpeekw(unsigned short sel, unsigned long off)
{
    (void)sel;
    if (off == 0x485) return (unsigned short)m_points;
    if (off == 0x41A) return (unsigned short)(0x1E + 2 * khead);
    if (off == 0x41C) return (unsigned short)(0x1E + 2 * ktail);
    if (off >= 0x41E && off < 0x41E + 64) return keyq[(off - 0x41E) / 2];
    if (off >= 0x1000 && off + 1 < sizeof mem) return (unsigned short)(mem[off] | mem[off + 1] << 8);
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
        } else if (r->h.ah == 0x12 && r->h.bl == 0x30) {
            m_scan = r->h.al;
        } else if (r->h.ah == 0) {
            m_mode = r->h.al;
            m_rows = 25;
            m_cols = 80;
            m_points = 16;
            m_vesa = 0;
            note("mode");
        } else if (ax == 0x1112) {
            m_rows = m_scan == 1 ? 43 : 50;
            m_points = 8;
            note("font8");
        } else if (ax == 0x1114) {
            m_rows = 25;
            m_points = 16;
        } else if (ax == 0x4F00 && m_vesa_bios) {
            /* "VESA", and at bytes 14-17 a far pointer to the list of modes */
            static const unsigned short list[] = { 0x100, 0x108, 0x109, 0x10A, 0x10B, 0x10C, 0xFFFF };
            unsigned long at = (unsigned long)r->x.es * 16 + r->x.di;
            memcpy(mem + at, "VESA", 4);
            mem[at + 14] = 0;
            mem[at + 15] = 0;
            mem[at + 16] = 0x00;
            mem[at + 17] = 0x20;               /* segment 2000h: at 20000h */
            memcpy(mem + 0x20000, list, sizeof list);
            r->x.ax = 0x004F;
        } else if (ax == 0x4F01) {
            unsigned long at = (unsigned long)r->x.es * 16 + r->x.di;
            mem[at] = r->x.cx == 0x100 ? 0x11 : 0x01;   /* 100h is a graphics mode; the rest text, and shown */
            r->x.ax = 0x004F;
        } else if (ax == 0x4F02) {
            static const struct { int mode, rows, cols; } t[] = {
                { 0x108, 60, 80 }, { 0x109, 25, 132 }, { 0x10A, 43, 132 }, { 0x10B, 50, 132 }, { 0x10C, 60, 132 } };
            int i;
            r->x.ax = 0x014F;
            for (i = 0; i < 5 && !m_vesa_fail; i++)
                if (t[i].mode == r->x.bx) {
                    m_vesa = t[i].mode;
                    m_rows = t[i].rows;
                    m_cols = t[i].cols;
                    m_points = 8;
                    m_mode = 0x6A;
                    r->x.ax = 0x004F;
                    note("vesa");
                }
        } else if (ax == 0x4F03) {
            r->x.ax = m_vesa_bios ? 0x004F : 0x0100;
            r->x.bx = (unsigned short)m_vesa;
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
        if (ax == 0) {
            r->x.ax = m_mouse ? 0xFFFF : 0;
            m_pointer = -1;                    /* a reset hides the pointer */
            note("mreset");
        }
        else if (ax == 1) {
            note("mouse+");
            if (m_pointer < 0)
                m_pointer++;
        } else if (ax == 2) {
            note("mouse-");
            m_pointer--;
        }
        else if (ax == 3) {
            r->x.bx = (unsigned short)(m_buttons | ((m_steps & 0xFF) << 8));
            r->x.cx = (unsigned short)m_mx;
            r->x.dx = (unsigned short)m_my;
            m_steps = 0;
        }
        else if (ax == 0x11) {
            r->x.ax = m_wheel ? 0x574D : 0;
            r->x.cx = (unsigned short)m_wheel;
        }
    } else if (vec == 0x16 && r->h.ah == 0x10) {
        r->x.ax = khead < ktail ? keyq[khead++] : 0;
    } else if (vec == 0x21 && r->h.ah == 0x36)
        r->x.ax = 1;
    else if (vec == 0x21 && (r->x.ax == 0x7139 || r->h.ah == 0x39)) {
        /* make a folder: the name at DS:DX, as DOS reads it */
        unsigned long at = ((unsigned long)r->x.ds << 4) + r->x.dx;
        char name[300];
        snprintf(name, sizeof name, "%s", at < sizeof mem ? (char *)mem + at : "");
        note(r->x.ax == 0x7139 ? "mkdir7139" : "mkdir39");
        if (r->x.ax == 0x7139 && m_no7139) {
            r->x.ax = 0x7100;          /* a DOS without long names: carry as it was, AL 0 */
            return 0;
        }
        if (r->x.ax == 0x7139 && m_7100ok && !mkdir(name, 0755)) {
            r->x.flags &= ~1;
            r->x.ax = 0x7100;
            return 0;
        }
        if (!strncmp(name, "FULL", 4)) {
            r->x.flags |= 1;           /* a full root folder, a read-only disk: access denied */
            r->x.ax = 5;
        } else if (mkdir(name, 0755)) {
            r->x.flags |= 1;
            r->x.ax = errno == EEXIST ? 5 : 3;   /* access denied; path not found */
        } else
            r->x.flags &= ~1;
    }
    return 0;
}

/* The file work's calls: DOS's attribute bits, the free space, long and
 * true names, as a test sets them. */
static int m_attr = 0x20, m_lfn = 1;
static long long m_free = 5000000;
int _chmod(const char *path, int func, ...)
{
    (void)path;
    if (func == 1) {
        va_list ap;
        va_start(ap, func);
        m_attr = va_arg(ap, int);
        va_end(ap);
        note("chmod");
    }
    return m_attr;
}
char _use_lfn(const char *path) { (void)path; return (char)m_lfn; }
char *_truename_sfn(const char *path, char *out)
{
    if (strchr(path, '?'))
        return NULL;
    snprintf(out, FILENAME_MAX, "D:\\TRUE\\%s", path + 3);
    return out;
}
int statfs(const char *path, struct statfs *st)
{
    (void)path;
    memset(st, 0, sizeof *st);
    if (m_free < 0)
        return -1;
    st->f_bsize = 512;
    st->f_bavail = m_free / 512;
    return 0;
}

/* A program: the log says so, and it does what during_run says. */
static char m_cmd[200];                /* the last command system was given */

int system(const char *cmd)
{
    snprintf(m_cmd, sizeof m_cmd, "%s", cmd);
    note("run");
    if (during_run)
        during_run();
    return 0;
}

static void key_in(unsigned short k) { if (ktail < 32) keyq[ktail++] = k; }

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
    m_vesa = m_vesa_fail = m_buttons = yield_key = 0;
    m_vesa_bios = 1;
    m_scan = 2;
    m_crow = 0;
    khead = ktail = 0;
    during_run = NULL;
    clear_log();
}

static void program_sets_mode(void) { m_mode = 0x13; m_rows = 25; m_points = 16; }
static void program_sets_50(void) { m_rows = 50; m_points = 8; }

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
    CHECK(tk_plat_shapes(codes, dots, 2, 16) == 0 && count("shape") == 2 && count("mouse+") == 0,
          "shapes: two characters written; the driver's pointer is never shown");
    CHECK(tk_plat_shapes(codes, dots, 2, 8) == -1, "...a height the font hasn't: -1");
    clear_log();
    tk_plat_shapes_done();
    CHECK(count("shape") == 2 && count("mouse+") == 0, "...put back, the same");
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
    CHECK(at("crit+", run) > run && at("dac", run) > run && at("mreset", run) > run && count("mouse+") == 0 && m_pointer < 0,
          "...after it: TK's handler and colours again, the mouse reset, its own pointer still hidden");
    CHECK(at("shape", run) < 0, "...and its shapes are given again by TK's own code, not here");
    fresh();
    during_run = program_sets_mode;
    tk_plat_run("GAME.EXE", 0);
    run = at("run", 0);
    CHECK(at("mode", run) > run && m_mode == 3, "a program that leaves another video mode: TK's mode set again");
    during_run = NULL;
    fresh();
    during_run = program_sets_50;
    tk_plat_run("TOOL.EXE", 0);
    run = at("run", 0);
    CHECK(at("mode", run) > run && tk_plat_rows() == 25, "a program that leaves 50 lines: DOS's (and TK's) 25 again");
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

    tk_plat_set_size(80, 50);
    clear_log();
    tk_plat_palette(rgb);
    tk_plat_shapes(codes, dots, 2, 8);
    clear_log();
    tk_plat_done();
    CHECK(at("crit-", 0) >= 0 && at("ctrlc1", 0) > 0 && at("dac", 0) >= 0 && at("blink1", 0) >= 0 && at("screen", 0) >= 0,
          "giving the screen back: DOS's handler, Ctrl+C, colours, blinking and screen");
    CHECK(at("shape", 0) >= 0 && at("mode", 0) >= 0 && m_rows == 25, "...the shapes, and DOS's 25 lines");
    CHECK(m_pointer == -1, "...and the driver's pointer hidden once, as the reset left it");
    clear_log();
    tk_plat_done();
    CHECK(at("crit-", 0) < 0, "...and DOS's handler is put back only once");
}

static int has_size(const TK_Size *v, int n, int cols, int rows, const char *how)
{
    int i;
    for (i = 0; i < n; i++)
        if (v[i].cols == cols && v[i].rows == rows && (!how || !strcmp(v[i].how, how)))
            return 1;
    return 0;
}

static void test_sizes(void)
{
    TK_Size v[16];
    int n, run;
    puts("TKDOS.C: screen sizes");
    fresh();
    tk_plat_init();
    n = tk_plat_sizes(v, 16);
    CHECK(n == 8 && has_size(v, n, 80, 25, "VGA, the 8 by 16 font") && has_size(v, n, 80, 43, NULL) && has_size(v, n, 80, 50, NULL)
          && has_size(v, n, 80, 60, "VESA text mode 108h") && has_size(v, n, 132, 60, "VESA text mode 10Ch") && !has_size(v, n, 100, 30, NULL),
          "the VGA's three sizes, and the VESA text modes the card lists (not its graphics mode 100h)");
    clear_log();
    CHECK(tk_plat_set_size(132, 60) == 0 && at("vesa", 0) >= 0 && tk_plat_rows() == 60 && tk_plat_cols() == 132,
          "132 x 60: VESA mode 10Ch, and the screen is that size");
    CHECK(at("mreset", at("vesa", 0)) > 0, "...the mouse reset after it (its ranges set for the new size)");
    clear_log();
    tk_plat_run("PROG.EXE", 0);
    run = at("run", 0);
    CHECK(at("mode", 0) >= 0 && at("mode", 0) < run && at("vesa", run) > run && tk_plat_rows() == 60 && tk_plat_cols() == 132,
          "a program runs at DOS's 80 x 25, and 132 x 60 comes back after it");
    clear_log();
    CHECK(tk_plat_set_size(80, 43) == 0 && tk_plat_rows() == 43 && m_points == 8 && at("font8", 0) > at("mode", 0),
          "80 x 43: the mode at 350 lines, then the 8 by 8 font");
    CHECK(tk_plat_set_size(80, 50) == 0 && tk_plat_rows() == 50, "80 x 50");
    clear_log();
    CHECK(tk_plat_set_size(80, 25) == 0 && tk_plat_rows() == 25, "80 x 25, DOS's own: back");
    clear_log();
    tk_plat_run("PROG.EXE", 0);
    CHECK(at("vesa", 0) < 0 && at("font8", 0) < 0 && tk_plat_rows() == 25, "...and after a program, no size is set again");
    CHECK(tk_plat_set_size(100, 30) == -1 && tk_plat_rows() == 25, "a size not offered: -1, nothing changed");
    tk_plat_set_size(132, 43);
    m_vesa_fail = 1;
    clear_log();
    CHECK(tk_plat_set_size(132, 50) == -1 && tk_plat_rows() == 25 && tk_plat_cols() == 80 && m_mode == 3,
          "a change the card refuses: -1, and the screen is DOS's 80 x 25 again, which TK then has");
    m_vesa_fail = 0;
    clear_log();
    tk_plat_run("PROG.EXE", 0);
    CHECK(at("vesa", 0) < 0 && tk_plat_rows() == 25, "...the refused size is forgotten: not tried again after a program");
    tk_plat_set_size(132, 60);
    clear_log();
    tk_plat_done();
    CHECK(at("mode", 0) >= 0 && m_rows == 25 && m_cols == 80 && m_mode == 3 && at("screen", at("mode", 0)) > 0,
          "giving the screen back at 132 x 60: DOS's mode and 80 x 25, then DOS's screen");
    fresh();
    m_vesa_bios = 0;
    tk_plat_init();
    n = tk_plat_sizes(v, 16);
    CHECK(n == 3 && !has_size(v, n, 132, 60, NULL), "with no VESA BIOS: the VGA's three");
    tk_plat_done();
    fresh();
    m_vga = 0;
    tk_plat_init();
    n = tk_plat_sizes(v, 16);
    CHECK(n == 6 && has_size(v, n, 80, 25, "as DOS had it"), "no VGA: DOS's own size, and the VESA modes");
    tk_plat_done();
    m_vga = 1;
}

/* TK's own pointer: needs TK's cells, so through tk_init. */
static void test_pointer(void)
{
    int k, w;
    puts("TKDOS.C: TK's mouse pointer");
    fresh();
    tk_init(NULL);
    tk_text(5, 10, "ab", 0x1E, -1);
    tk_show(0, 0, 0);
    clear_log();
    m_mx = 10 * 8;
    m_my = 5 * 8;
    yield_key = 0x1E61;
    k = tk_plat_key();
    w = count("cell");
    CHECK(k == 'a' && w == 1 && cell_row == 5 && cell_col == 10 && cell_value == ((('a' | 0x1E00) & 0x77FF) ^ 0x7700),
          "the mouse moved, no button: one cell written, the cell under it with its colours swapped");
    clear_log();
    m_mx = 11 * 8;
    yield_key = 0x1E61;
    tk_plat_key();
    CHECK(count("cell") == 2 && cell_col == 11, "...it moves on: the cell left and the cell reached");
    clear_log();
    m_mx = 5000;
    m_my = 5000;
    yield_key = 0x1E61;
    tk_plat_key();
    CHECK(count("cell") == 2 && cell_row == 24 && cell_col == 79, "...past the screen's edge: the last row and column");
    tk_set_size(132, 60);
    clear_log();
    m_mx = 131 * 8;
    m_my = 59 * 8;
    yield_key = 0x1E61;
    tk_plat_key();
    CHECK(count("cell") == 1 && cell_row == 59 && cell_col == 131, "at 132 x 60: a new size forgot the old place; the last cell");
    tk_done();
    CHECK(count("mouse+") == 0, "the driver's own pointer was never shown");
}


static int pointer_in_child;
static void child_sees_pointer(void) { pointer_in_child = m_pointer; }
static void child_50_cursor_40(void) { m_rows = 50; m_points = 8; m_crow = 40; }
static void child_graphics(void) { m_mode = 0x13; }

/* The review of 0.2: DOS in a VESA text mode, the driver's pointer
 * count, a child that leaves another size, a refused change from VESA,
 * giving the screen to the program. */
static void test_review(void)
{
    char got[4096];
    int fd[2], n = 0, k, st = 0, give;
    pid_t pid;
    puts("TKDOS.C: the review of 0.2");
    fresh();
    m_vesa = 0x109;
    m_mode = 0x6A;
    m_cols = 132;
    tk_plat_init();
    clear_log();
    tk_plat_done();
    CHECK(at("screen", 0) >= 0 && at("clear", 0) < 0, "DOS in a VESA text mode (132 x 25): its text is put back, not cleared");
    fresh();
    m_vesa = 0x109;
    m_mode = 0x6A;
    m_cols = 132;
    tk_plat_init();
    m_vesa_fail = 1;
    clear_log();
    CHECK(tk_plat_set_size(80, 60) == -1 && m_mode == 3 && tk_plat_rows() == 25 && tk_plat_cols() == 80,
          "...a change refused, and DOS's own VESA mode refused too: text mode 3, never the mode byte's 6Ah");
    m_vesa_fail = 0;
    tk_plat_done();

    fresh();
    tk_init(NULL);
    CHECK(m_pointer == -1, "the driver's pointer: hidden once, by the reset, as TK found it");
    during_run = child_sees_pointer;
    tk_exec("PROG.EXE", 0);
    CHECK(pointer_in_child == -1 && m_pointer == -1, "...not hidden twice while a program runs, nor after");
    tk_done();
    CHECK(m_pointer == -1, "...nor after tk_done");

    fresh();
    tk_init(NULL);
    during_run = child_50_cursor_40;
    tk_exec("PROG.EXE", 0);
    clear_log();
    tk_done();
    CHECK(at("screen", 0) >= 0 && at("clear", 0) < 0 && (put_back[0] & 0xFF) == 'A' + 16 && (put_back[24 * 80] & 0xFF) == 'A' + 40 % 26,
          "a program that left 50 lines: its last 25, down to its cursor's row, shown at DOS's 25");
    fresh();
    tk_init(NULL);
    during_run = child_graphics;
    tk_exec("GAME.EXE", 0);
    clear_log();
    tk_done();
    CHECK(at("clear", 0) >= 0 && at("screen", 0) < 0, "...one that left a graphics mode: a clean screen");

    /* giving the screen to the program */
    fresh();
    tk_init(NULL);
    tk_shapes(codes, 2, dots, dots);
    tk_set_size(132, 60);
    clear_log();
    tk_screen_give();
    give = 0;
    CHECK(at("mode", 0) >= 0 && m_mode == 3 && m_rows == 25 && m_cols == 80 && at("crit-", 0) < 0 && m_pointer == -1,
          "tk_screen_give: DOS's text mode and size; TK's critical-error handler stays; the driver's pointer still hidden");
    m_mode = 0x13;                     /* the program shows a picture */
    clear_log();
    tk_screen_take();
    CHECK(at("mode", 0) >= 0 && at("vesa", at("mode", 0)) > 0 && at("mreset", 0) > 0 && tk_rows == 60 && tk_cols == 132
          && at("crit+", 0) < 0, "tk_screen_take: from mode 13h, DOS's mode, then the program's 132 x 60, the mouse again");
    tk_done();
    (void)give;

    if (pipe(fd))
        return;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        struct rlimit no = { 0, 0 };
        setrlimit(RLIMIT_CORE, &no);
        close(fd[0]);
        fresh();
        tk_init(NULL);
        tk_set_size(132, 60);
        tk_screen_give();
        m_mode = 0x13;
        log_fd = fd[1];
        raise(SIGSEGV);
        _exit(8);
    }
    close(fd[1]);
    while ((k = (int)read(fd[0], got + n, sizeof got - 1 - n)) > 0)
        n += k;
    close(fd[0]);
    got[n] = 0;
    waitpid(pid, &st, 0);
    CHECK(WIFSIGNALED(st) && strstr(got, "mode") && strstr(got, "crit-"),
          "a crash while the program has the screen in mode 13h: DOS's text mode set again, the handler back");
    fresh();
    tk_init(NULL);
    tk_screen_give();
    m_mode = 0x13;
    clear_log();
    tk_done();
    CHECK(at("mode", 0) >= 0 && m_mode == 3, "...and tk_done then, the same");
}


static void test_file_calls(void)
{
    char out[TK_PATH];
    puts("TKDOS.C: the file work's calls");
    fresh();
    m_attr = 0x21;                     /* archive and read-only */
    clear_log();
    CHECK(tk_plat_set_attr("D:\\X.TXT", TK_FA_HIDDEN | TK_FA_SYSTEM) == 0 && m_attr == 0x26 && count("chmod") == 1,
          "tk_plat_set_attr: DOS's hidden and system bits set, read-only cleared, the archive bit kept");
    m_free = 5000000;
    CHECK(tk_plat_free("D:\\X") == 5000000 - 5000000 % 512, "tk_plat_free: from statfs");
    m_free = -1;
    CHECK(tk_plat_free("D:\\X") == -1, "...-1 if DOS can't say");
    m_lfn = 0;
    CHECK(tk_plat_long_names("D:\\") == 0, "tk_plat_long_names: as DJGPP says");
    m_lfn = 1;
    CHECK(tk_plat_true_name("D:\\MYPROJ~1", out) == 0 && !strcmp(out, "D:\\TRUE\\MYPROJ~1"), "tk_plat_true_name: DOS's own name");
    CHECK(tk_plat_true_name("D:\\?", out) == -1, "...-1 where DOS has none");
    unsetenv("PATH");
    CHECK(tk_plat_which("TOOL", out) == 0 && !out[0], "tk_plat_which: no PATH, nothing found");
}

static void test_file_calls_more(void)
{
    char out[TK_PATH], cwd[200];
    FILE *f;
    struct stat st;
    puts("TKDOS.C: folders, times, a drive's folder, the PATH");
    fresh();
    CHECK(tk_plat_mkdir("MOCKDIR") == 0 && !stat("MOCKDIR", &st) && S_ISDIR(st.st_mode), "tk_plat_mkdir makes a folder");
    CHECK(count("mkdir7139") == 1 && count("chmod") == 0,
          "...by DOS's own call (7139h), and sets no attribute after: DOSBox-X would keep it in .DBLOCALFILE_ATR_MOCKDIR");
    errno = 0;
    CHECK(tk_plat_mkdir("MOCKDIR") == -1 && errno == EEXIST, "...-1 if it is there: \"already there\" (EEXIST)");
    errno = 0;
    CHECK(tk_plat_mkdir("FULLROOT") == -1 && errno == EACCES && stat("FULLROOT", &st),
          "...DOS's access denied with nothing of that name there (a full root folder, a read-only disk): EACCES, not EEXIST");
    m_no7139 = 1;
    CHECK(tk_plat_mkdir("MOCKDIR3") == 0 && !stat("MOCKDIR3", &st) && count("mkdir39") == 1,
          "...7139h not there (carry left as it was): 39h, and the folder is made");
    m_no7139 = 0;
    rmdir("MOCKDIR3");
    m_7100ok = 1;
    CHECK(tk_plat_mkdir("MOCKDIR4") == 0 && !stat("MOCKDIR4", &st) && count("mkdir39") == 1,
          "...7139h done, carry clear, AX happening to be 7100h: done, not tried again by 39h (the carry decides)");
    m_7100ok = 0;
    rmdir("MOCKDIR4");
    tk_plat_rescan('d');
    CHECK(!strcmp(m_cmd, "RESCAN D: /Q >NUL"), "tk_plat_rescan: DOSBox-X's RESCAN for that drive, quietly");
    m_lfn = 0;
    CHECK(tk_plat_mkdir("MOCKDIR2") == 0 && count("mkdir39") == 2 && !stat("MOCKDIR2", &st), "...39h without long names");
    m_lfn = 1;
    rmdir("MOCKDIR2");
    f = fopen("MOCKDIR/TOOL.EXE", "wb");
    if (f)
        fclose(f);
    CHECK(tk_plat_set_time("MOCKDIR/TOOL.EXE", 1000000000L) == 0 && !stat("MOCKDIR/TOOL.EXE", &st) && st.st_mtime == 1000000000L,
          "tk_plat_set_time sets a file's time");
    /* tk_join makes "MOCKDIR\TOOL.EXE", DOS's way: on Linux, a file of
     * that name, backslash and all */
    (void)cwd;
    f = fopen("MOCKDIR\\TOOL.EXE", "wb");
    if (f)
        fclose(f);
    setenv("PATH", "NOWHERE;MOCKDIR", 1);
    CHECK(tk_plat_which("TOOL", out) == 1 && !strcmp(out, "MOCKDIR\\TOOL.EXE"),
          "tk_plat_which finds TOOL.EXE in the PATH's second folder");
    remove("MOCKDIR\\TOOL.EXE");
    CHECK(tk_plat_which("NONE", out) == 0 && !out[0], "...and nothing for a program that isn't there");
    unsetenv("PATH");
    CHECK(tk_plat_rmdir("MOCKDIR") == -1, "tk_plat_rmdir: -1 for a folder that isn't empty");
    remove("MOCKDIR/TOOL.EXE");
    CHECK(tk_plat_rmdir("MOCKDIR") == 0 && stat("MOCKDIR", &st), "...0, and gone, when it is empty");
    tk_plat_drive_dir('C', out);
    CHECK(!strcmp(out, "C:\\work"), "tk_plat_drive_dir: DJGPP's full path for \"C:.\", with \\ and a capital drive");
}

/* At the end, the keys and the Ctrl+Break the program had are let go. */
static void test_exit_keys(void)
{
    puts("TKDOS.C: the keyboard at the end");
    fresh();
    tk_plat_init();
    key_in(0x2E03);                    /* Ctrl+C, left in the buffer */
    key_in(0x1E61);
    m_break = 0x80 | 0x01;
    clear_log();
    tk_plat_done();
    CHECK(khead == ktail && !(m_break & 0x80) && (m_break & 1), "tk_plat_done empties the BIOS's keyboard buffer and clears its "
          "Ctrl+Break bit (the others kept)");
    CHECK(at("ctrlc1", 0) >= 0 && at("kbdhead", at("ctrlc1", 0)) > 0, "...after DJGPP's Ctrl+C setting is put back");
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
    tk_plat_done();                    /* a mouse with a wheel: three steps in one turn */
    m_wheel = 1;
    tk_plat_init();
    m_steps = 3;
    CHECK(tk_plat_key() == TK_MOUSE && tk_mouse.event == TK_WHEEL && tk_mouse.wheel == 1 && tk_plat_pending(),
          "the wheel: a step, and the steps still to come count as waiting (the screen is drawn once for the turn)");
    CHECK(tk_plat_key() == TK_MOUSE && tk_plat_pending() && tk_plat_key() == TK_MOUSE && !tk_plat_pending(),
          "...until the last one is given");
    m_wheel = 0;
    tk_plat_done();
    tk_plat_init();
    key_in(0x011B);
    CHECK(tk_plat_peek() == TK_ESC && tk_plat_peek() == TK_ESC && khead == 0, "tk_plat_peek: Esc, left in the BIOS's buffer");
    CHECK(tk_plat_key() == TK_ESC && tk_plat_peek() == TK_NONE, "...then taken by tk_plat_key; none left: TK_NONE");
    khead = ktail = 0;
    key_in(0x0000);                    /* what the BIOS puts in its buffer for Ctrl+Break */
    CHECK(!tk_plat_pending(), "Ctrl+Break (0000h from the BIOS): not a key TK gives, so not pending");
    key_in(0x011B);
    CHECK(tk_plat_peek() == TK_ESC && tk_plat_pending(), "...with Esc behind it: peek and pending see the Esc");
    khead = 0;
    ktail = 1;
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
          && strstr(got, "ctrlc1") && strstr(got, "screen") && !strstr(got, "mouse+"),
          "a crash: shapes, colours, the handler, Ctrl+C and DOS's screen put back (the driver's pointer never shown), then the program ends by its signal");
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    unsetenv("DOSDEV_PALETTE");
    unsetenv("DOSDEV_THEME");
    test_platform();
    test_keys();
    test_sizes();
    test_pointer();
    test_review();
    test_file_calls();
    test_file_calls_more();
    test_exit_keys();
    test_through_tk();
    printf("\nTKDOS.C: %d passed, %d failed\n", passes, fails);
    return fails != 0;
}
