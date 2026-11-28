/* TK - paths, reading a folder, the drives, files, and the file picker.
 * It is plain C: the platform (TKDOS.C, or host/TKHOST.C) reads a folder
 * an entry at a time, and this file keeps, filters and sorts them.
 *
 * A path is DOS's: a drive letter, a colon and names joined by \. A
 * drive's root is "D:\"; no other path ends in \.
 *
 * This file began as DS's FS.C; the file picker is new. See SHARED.md. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TK.H"

/* ---- paths ------------------------------------------------------------------------ */

int tk_is_root(const char *path)
{
    return path[0] && path[1] == ':' && (path[2] == '\\' || path[2] == '/') && !path[3];
}

void tk_parent(const char *path, char *out)
{
    char *s;
    if (out != path)
        snprintf(out, TK_PATH, "%s", path);
    if (tk_is_root(out))
        return;
    s = strrchr(out, '\\');
    if (!s)
        return;
    if (s == out + 2 && out[1] == ':')
        s[1] = 0;                      /* D:\A -> D:\ */
    else
        *s = 0;
}

void tk_join(const char *dir, const char *name, char *out)
{
    size_t n = strlen(dir);
    int sep = n && dir[n - 1] != '\\' && dir[n - 1] != '/';
    snprintf(out, TK_PATH, "%s%s%s", dir, sep ? "\\" : "", name);
}

const char *tk_base_name(const char *path)
{
    const char *a = strrchr(path, '/'), *b = strrchr(path, '\\'), *c = strrchr(path, ':');
    const char *p = path;
    if (a && a + 1 > p) p = a + 1;
    if (b && b + 1 > p) p = b + 1;
    if (c && c + 1 > p) p = c + 1;
    return p;
}
