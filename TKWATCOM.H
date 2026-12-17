/* Part of TK, the DOSDev Toolkit. zlib licence: see LICENSE. */
/* TKWATCOM.H - TK with Open Watcom, 32-bit (DOS/4GW or DOS/32A).
 *
 * TKDOS.C and tkg/TKGDOS.C were written for DJGPP, and talk to DOS and
 * the BIOS with DJGPP's calls: __dpmi_int, _farpeekw, dosmemput,
 * ScreenRows... Open Watcom has none of them. This file makes the ones
 * TK uses, with the same names and the same meaning, out of Open
 * Watcom's own calls and DPMI's (the interrupt 31h every DOS extender
 * offers a 32-bit program). So the two files stay one program, and where
 * Open Watcom needs something else entirely, they say so with
 * #ifdef __WATCOMC__ (Open Watcom's compiler defines that word).
 *
 * Only TKDOS.C and TKGDOS.C include this file, and only with Open
 * Watcom. Everything here is static: each of the two has its own copy,
 * and a program has at most one of them. TKGDOS.C says
 * #define TKWATCOM_GRAPHICS first: it gets the calls for a graphics
 * screen, and TKDOS.C the ones for the text screen and the files (Open
 * Watcom warns of a static function no one calls).
 *
 * Two things make this simple. A 32-bit Open Watcom program has one
 * flat memory, in which the extender puts DOS's first megabyte at the
 * same addresses (the "zero-based" model): the BIOS's data at 400h, the
 * text screen at B8000h, are plain pointers. And DPMI's call 0300h runs
 * a real-mode interrupt with every register given in a block laid out
 * exactly as DJGPP's __dpmi_regs, which is where DJGPP took it from. */
#ifndef TKWATCOM_H
#define TKWATCOM_H

/* Long file names where DOS has them (Windows 9x, DOSLFN, DOSBox-X), as
 * DJGPP gives them, come with Open Watcom's long-name library: build
 * every file with -D__WATCOM_LFN__ (DOSDev's Toolkit types do), and the
 * linker takes doslfn3r.lib before the usual C library. Every file, as
 * the word changes the size of a name in <dos.h> and <direct.h>. Without
 * it TK works the same, with DOS's short names (MYPROJ~1). */

#include <conio.h>                     /* inp, outp, outpw */
#include <direct.h>                    /* getcwd, chdir, rmdir */
#include <dos.h>                       /* _dos_findfirst, _dos_setdrive ... */
#include <i86.h>                       /* int386, int386x, segread */
#include <io.h>                        /* access, F_OK */
#include <stdlib.h>
#include <string.h>                    /* memcpy, movedata */
#include <time.h>

/* ---- DOS's memory, as plain pointers -------------------------------------------- */
/* DJGPP reaches DOS's memory through a selector (_dos_ds); here it is
 * there already, so the selector is not needed (it is 0, and unused). */
#define _dos_ds 0
#define _farpeekb(sel, a)    (*(volatile unsigned char *)(a))
#define _farpeekw(sel, a)    (*(volatile unsigned short *)(a))
#define _farpeekl(sel, a)    (*(volatile unsigned long *)(a))
#define _farpokeb(sel, a, v) (*(volatile unsigned char *)(a) = (unsigned char)(v))
#define _farpokew(sel, a, v) (*(volatile unsigned short *)(a) = (unsigned short)(v))
#define dosmemget(a, n, to)   memcpy((to), (const void *)(a), (n))
#define dosmemput(from, n, a) memcpy((void *)(a), (from), (n))

/* The VGA's ports: Open Watcom's names for the same instructions. */
#define outportb(port, v) outp((port), (v))
#define outportw(port, v) outpw((port), (v))
#define inportb(port)     inp(port)

/* ---- DPMI -------------------------------------------------------------------- */
/* The block DPMI's call 0300h reads the registers from and writes them
 * back to: as DJGPP's __dpmi_regs, by words (x), bytes (h) and double
 * words (d). */
typedef union {
    struct { unsigned long edi, esi, ebp, res, ebx, edx, ecx, eax; } d;
    struct {
        unsigned short di, di_hi, si, si_hi, bp, bp_hi, res, res_hi;
        unsigned short bx, bx_hi, dx, dx_hi, cx, cx_hi, ax, ax_hi;
        unsigned short flags, es, ds, fs, gs, ip, cs, sp, ss;
    } x;
    struct {
        unsigned char edi[4], esi[4], ebp[4], res[4];
        unsigned char bl, bh, ebx_b2, ebx_b3, dl, dh, edx_b2, edx_b3;
        unsigned char cl, ch, ecx_b2, ecx_b3, al, ah, eax_b2, eax_b3;
    } h;
} __dpmi_regs;

/* A real-mode address, segment:offset (an interrupt vector). */
typedef struct { unsigned short offset16, segment; } __dpmi_raddr;

/* A block of physical memory mapped into the program's (a VESA card's
 * frame buffer). */
typedef struct { unsigned long handle, size, address; } __dpmi_meminfo;

/* One DPMI call by interrupt 31h: AX in, then the carry flag (set: it
 * failed) and the registers as they came back. */
static int dpmi(union REGS *r)
{
    int386(0x31, r, r);
    return r->x.cflag ? -1 : 0;
}

/* A real-mode interrupt, with all the registers (DPMI 0300h). ES:EDI
 * points at the block; in the flat model ES is the program's own data
 * segment. SS:SP 0 asks DPMI for a stack of its own. */
static int __dpmi_int(int vec, __dpmi_regs *regs)
{
    union REGS r;
    struct SREGS s;
    segread(&s);
    s.es = s.ds;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0300;
    r.h.bl = (unsigned char)vec;
    r.x.edi = (unsigned)regs;
    regs->x.ss = regs->x.sp = 0;
    int386x(0x31, &r, &r, &s);
    return r.x.cflag ? -1 : 0;
}

/* A block of DOS memory (paragraphs of 16 bytes), below 1 MB where the
 * BIOS and DOS can reach it (0100h). Its segment, or -1. */
static int __dpmi_allocate_dos_memory(int paragraphs, int *selector)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0100;
    r.w.bx = (unsigned short)paragraphs;
    if (dpmi(&r))
        return -1;
    *selector = r.w.dx;
    return r.w.ax;
}

/* Give the time of a slice to the system while nothing happens: INT
 * 2Fh AX=1680h, which DOSBox-X, Windows and others take as "idle". */
static void __dpmi_yield(void)
{
    __dpmi_regs r;
    memset(&r, 0, sizeof r);
    r.x.ax = 0x1680;
    __dpmi_int(0x2F, &r);
}

/* The transfer buffer: DOS memory for the BIOS and DOS to read and
 * write (a path, a font's rows, VESA's answers). DJGPP keeps one, at
 * __tb; here it is made the first time it's needed, 2 KB, and kept. 0 if
 * DOS had no memory to give: TK's calls then fail as DOS would. */
static unsigned long tk_watcom_tb(void)
{
    static unsigned long tb;
    int sel;
    if (!tb) {
        int seg = __dpmi_allocate_dos_memory(128, &sel);
        if (seg != -1)
            tb = (unsigned long)seg * 16;
    }
    return tb;
}
#define __tb tk_watcom_tb()

/* ---- Ctrl+C -------------------------------------------------------------------- */
/* DJGPP's keyboard handler turns Ctrl+C into SIGINT unless told not to.
 * Open Watcom's library has no handler of its own: a Ctrl+C reaches it
 * only through DOS (interrupt 23h), as SIGINT, which TK ignores. So there
 * is nothing to turn off, and nothing to put back. */
static int __djgpp_set_ctrl_c(int on)
{
    (void)on;
    return 1;
}

#ifdef TKWATCOM_GRAPHICS
/* ---- for TKGDOS.C only ----------------------------------------------------------- */
/* The program's data segment (its selector), for movedata. */
static unsigned _my_ds(void)
{
    struct SREGS s;
    segread(&s);
    return s.ds;
}

/* What TKGDOS.C needs for a VESA card's frame buffer: physical memory
 * mapped in (0800h), and a selector (a segment of its own) for it. */
static int __dpmi_physical_address_mapping(__dpmi_meminfo *m)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0800;
    r.w.bx = (unsigned short)(m->address >> 16);
    r.w.cx = (unsigned short)m->address;
    r.w.si = (unsigned short)(m->size >> 16);
    r.w.di = (unsigned short)m->size;
    if (dpmi(&r))
        return -1;
    m->address = (unsigned long)r.w.bx << 16 | r.w.cx;
    return 0;
}

static int __dpmi_free_physical_address_mapping(__dpmi_meminfo *m)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0801;
    r.w.bx = (unsigned short)(m->address >> 16);
    r.w.cx = (unsigned short)m->address;
    return dpmi(&r);
}

static int __dpmi_allocate_ldt_descriptors(int n)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0000;
    r.w.cx = (unsigned short)n;
    return dpmi(&r) ? -1 : r.w.ax;
}

static int __dpmi_free_ldt_descriptor(int selector)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0001;
    r.w.bx = (unsigned short)selector;
    return dpmi(&r);
}

static int __dpmi_set_segment_base_address(int selector, unsigned long base)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0007;
    r.w.bx = (unsigned short)selector;
    r.w.cx = (unsigned short)(base >> 16);
    r.w.dx = (unsigned short)base;
    return dpmi(&r);
}

static int __dpmi_set_segment_limit(int selector, unsigned long limit)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0008;
    r.w.bx = (unsigned short)selector;
    r.w.cx = (unsigned short)(limit >> 16);
    r.w.dx = (unsigned short)limit;
    return dpmi(&r);
}

#else
/* ---- for TKDOS.C only ------------------------------------------------------------ */
/* Interrupts off (0900h) and back as they were (0901h, or 0900h). DPMI
 * says the old state in AL: 1 on, 0 off. */
static int __dpmi_get_and_disable_virtual_interrupt_state(void)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0900;
    int386(0x31, &r, &r);
    return r.h.al;
}

static int __dpmi_get_and_set_virtual_interrupt_state(int on)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = on ? 0x0901 : 0x0900;
    int386(0x31, &r, &r);
    return r.h.al;
}

/* DOS's critical-error handler: interrupt 24h's vector (0200h, 0201h). */
static int __dpmi_get_real_mode_interrupt_vector(int vec, __dpmi_raddr *a)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0200;
    r.h.bl = (unsigned char)vec;
    if (dpmi(&r))
        return -1;
    a->segment = r.w.cx;
    a->offset16 = r.w.dx;
    return 0;
}

static int __dpmi_set_real_mode_interrupt_vector(int vec, __dpmi_raddr *a)
{
    union REGS r;
    memset(&r, 0, sizeof r);
    r.w.ax = 0x0201;
    r.h.bl = (unsigned char)vec;
    r.w.cx = a->segment;
    r.w.dx = a->offset16;
    return dpmi(&r);
}

/* ---- the text screen ----------------------------------------------------------- */
/* DJGPP's <pc.h> calls, from the BIOS's data: the columns at 44Ah, the
 * last row at 484h (EGA and later), and the screen's memory at B8000h,
 * or B0000h on a monochrome card (mode 7). */
#define ScreenPrimary ((_farpeekb(0, 0x449) & 0x7F) == 7 ? 0xB0000UL : 0xB8000UL)

static int ScreenCols(void) { return _farpeekw(0, 0x44A); }
static int ScreenRows(void) { return _farpeekb(0, 0x484) + 1; }

static void ScreenRetrieve(void *to)
{
    memcpy(to, (const void *)ScreenPrimary, (size_t)ScreenRows() * ScreenCols() * 2);
}

static void ScreenUpdate(const void *from)
{
    memcpy((void *)ScreenPrimary, from, (size_t)ScreenRows() * ScreenCols() * 2);
}

static void ScreenUpdateLine(const void *from, int row)
{
    memcpy((void *)(ScreenPrimary + (unsigned long)row * ScreenCols() * 2), from, (size_t)ScreenCols() * 2);
}

static void ScreenClear(void)
{
    unsigned short *s = (unsigned short *)ScreenPrimary;
    int i, n = ScreenRows() * ScreenCols();
    for (i = 0; i < n; i++)
        s[i] = 0x0720;                 /* a blank, light grey on black */
}

/* The cursor, by the BIOS (INT 10h AH=2 and 3), on page 0. */
static void ScreenSetCursor(int row, int col)
{
    __dpmi_regs r;
    memset(&r, 0, sizeof r);
    r.h.ah = 0x02;
    r.h.dh = (unsigned char)row;
    r.h.dl = (unsigned char)col;
    __dpmi_int(0x10, &r);
}

static void ScreenGetCursor(int *row, int *col)
{
    __dpmi_regs r;
    memset(&r, 0, sizeof r);
    r.h.ah = 0x03;
    __dpmi_int(0x10, &r);
    *row = r.h.dh;
    *col = r.h.dl;
}

/* ---- drives, folders and files ------------------------------------------------ */
/* DJGPP counts drives from 0 (A:), DOS from 1. */
static void setdisk(int d)
{
    unsigned n;
    _dos_setdrive((unsigned)d + 1, &n);
}

static int getdisk(void)
{
    unsigned d;
    _dos_getdrive(&d);
    return (int)d - 1;
}

/* A folder's entries: DJGPP's findfirst and findnext, by Open Watcom's
 * _dos_findfirst and _dos_findnext (long names, with __WATCOM_LFN__).
 * The entry is copied into the names TKDOS.C reads. A search that ends
 * is closed here; one TK stops early, by find_close (TKDOS.C). */
struct ffblk {
    struct find_t find;
    char ff_name[NAME_MAX + 1];
    unsigned long ff_fsize;
    unsigned short ff_fdate, ff_ftime;
    int ff_attrib;
};

static void ffblk_fill(struct ffblk *f)
{
    memcpy(f->ff_name, f->find.name, sizeof f->ff_name);
    f->ff_fsize = f->find.size;
    f->ff_fdate = f->find.wr_date;
    f->ff_ftime = f->find.wr_time;
    f->ff_attrib = (unsigned char)f->find.attrib;
}

static int findfirst(const char *pattern, struct ffblk *f, int attrib)
{
    if (_dos_findfirst(pattern, (unsigned)attrib, &f->find))
        return -1;
    ffblk_fill(f);
    return 0;
}

static int findnext(struct ffblk *f)
{
    if (_dos_findnext(&f->find)) {
        _dos_findclose(&f->find);
        return -1;
    }
    ffblk_fill(f);
    return 0;
}

/* Does the drive of this path have long names? DOS's 71A0h (the volume's
 * details) answers with the carry flag clear if it does. */
static int _use_lfn(const char *path)
{
    __dpmi_regs r;
    char root[4];
    unsigned long tb = __tb;
    if (!tb)
        return 0;
    root[0] = path && path[0] && path[1] == ':' ? path[0] : (char)('A' + getdisk());
    root[1] = ':';
    root[2] = '\\';
    root[3] = 0;
    dosmemput(root, 4, tb);
    memset(&r, 0, sizeof r);
    r.x.ax = 0x71A0;
    r.x.flags = 1;                     /* a DOS without the call leaves the carry set */
    r.x.ds = r.x.es = (unsigned short)(tb >> 4);
    r.x.dx = (unsigned short)(tb & 15);
    r.x.di = (unsigned short)((tb & 15) + 16);
    r.x.cx = 32;
    __dpmi_int(0x21, &r);
    return !(r.x.flags & 1) && r.x.ax != 0x7100;
}

/* The drive's own name for a path, in short names (DOS's 7160h CL=1,
 * or 60h without long names): SUBST and JOIN are followed. NULL if DOS
 * has none (the path isn't there). */
static char *_truename_sfn(const char *path, char *out)
{
    __dpmi_regs r;
    unsigned long tb = __tb;
    size_t n = strlen(path) + 1;
    if (!tb || n > 260)
        return NULL;
    dosmemput(path, n, tb);
    memset(&r, 0, sizeof r);
    r.x.ax = _use_lfn(path) ? 0x7160 : 0x6000;
    r.x.cx = 0x0001;                   /* (7160h) the short name, SUBST followed */
    r.x.ds = r.x.es = (unsigned short)(tb >> 4);
    r.x.si = (unsigned short)(tb & 15);
    r.x.di = (unsigned short)((tb & 15) + 264);
    r.x.flags = 1;
    __dpmi_int(0x21, &r);
    if (r.x.flags & 1)
        return NULL;
    dosmemget(tb + 264, 128, out);
    out[127] = 0;
    return out;
}

/* A drive's free space: DOS's 36h, by Open Watcom's _dos_getdiskfree,
 * in DJGPP's statfs's two numbers. (36h stops at 2 GB on a big drive.) */
struct statfs { long f_bsize, f_bavail; };

static int statfs(const char *root, struct statfs *st)
{
    struct diskfree_t d;
    if (_dos_getdiskfree((unsigned)(root[0] & 0x1F), &d))
        return -1;
    st->f_bsize = (long)d.sectors_per_cluster * d.bytes_per_sector;
    st->f_bavail = (long)d.avail_clusters;
    return 0;
}

#endif

#endif
