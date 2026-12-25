/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * CLIP.C - the GEM clipboard: SCRAP.TXT, which EdWord and most other GEM
 * programs read and write too. */
#include "TEDIT.H"
#include <easy.h>
#include <tos.h>
#include <stdlib.h>
#include <string.h>

static int scrap(char *p, const char *name)
{
    int n;
    p[0] = 0;
    scrp_read(p);
    if (!p[0])                          /* nobody has set one up yet */
    {
        strcpy(p, Dsetdrv(Dgetdrv()) & 4 ? "C:\\CLIPBRD" : "A:\\CLIPBRD");
        Dcreate(p);
        scrp_write(p);
    }
    n = strlen(p);
    if (p[n - 1] != '\\')
    {
        char *q = strrchr(p, '\\');
        if (q && strchr(q, '.'))        /* some programs leave C:\CLIPBRD\SCRAP.* there */
        {
            q[1] = 0;
        }
        else
        {
            strcat(p, "\\");
        }
    }
    n = strlen(p);
    if (n > 3)                          /* it may be registered and not exist */
    {
        p[n - 1] = 0;
        Dcreate(p);
        p[n - 1] = '\\';
    }
    if (n + strlen(name) > 126)
    {
        return 0;
    }
    strcat(p, name);
    return 1;
}

int text_to_clip(EDIT *e, long a, long b)
{
    static const char *const old[] = { "SCRAP.RTF", "SCRAP.ASC", "SCRAP.IMG", "SCRAP.TXT", NULL };
    char p[260], *t, *q;
    long i, n = b - a;
    int k, ok;
    for (i = a; i < b; i++)
    {
        n += buf_at(e, i) == '\n';
    }
    t = q = malloc(n + 1);
    if (!t)
    {
        app_say("There is not enough memory to copy this.");
        return 0;
    }
    for (i = a; i < b; i++)
    {
        k = buf_at(e, i);
        if (k == '\n')
        {
            *q++ = '\r';
        }
        *q++ = k;
    }
    for (k = 0; old[k]; k++)            /* the others would paste what was there before */
    {
        if (scrap(p, old[k]))
        {
            Fdelete(p);
        }
    }
    ok = scrap(p, "SCRAP.TXT") && file_write(p, t, n);
    free(t);
    if (!ok)
    {
        app_say("The clipboard can't be written.");
        return 0;
    }
    if (aes_version >= 0x400)           /* tell the other programs: SC_CHANGED */
    {
        short m[8];
        memset(m, 0, sizeof m);
        m[0] = 80;
        m[1] = aes_info(2);
        m[3] = 1;                       /* text, ".TXT" */
        m[4] = 0x2E54;
        m[5] = 0x5854;
        shel_write(7, 0, 0, (char *)m, NULL);
    }
    return 1;
}

char *text_from_clip(long *n)
{
    char p[260], *t;
    int eol, mixed, zeros;
    long lines;
    if (!scrap(p, "SCRAP.TXT"))
    {
        return NULL;
    }
    t = file_read(p, n);
    if (t)
    {
        *n = buf_clean(t, *n, &eol, &mixed, &zeros, &lines);
    }
    return t;
}
