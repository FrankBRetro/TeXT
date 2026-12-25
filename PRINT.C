/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * PRINT.C - printing on GDOS's printer, device 21. With XGDOS that is a
 * numbered PDF file for each print.
 *
 * A copy of the text is printed, one page at a time between the other
 * events, so that you can go on writing. */
#include "TEDIT.H"
#include <tos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct
{
    char *text;                         /* NULL: nothing is being printed */
    long  len, pos;
    int   page, left, top, w, h, line;  /* the paper inside the margins, in dots */
    FACE  face;
    char  name[44];
} job;

int print_busy(void)
{
    return job.text != NULL;
}

static void job_end(void)
{
    big_in[0] = 0;
    big_vdi(job.face.h, 120, 0, 0, 1);              /* vst_unload_fonts */
    big_vdi(job.face.h, 2, 0, 0, 0);                /* v_clswk */
    free(job.text);
    job.text = NULL;
    ticks();
    status_soon();
}

int print_start(FORM *f)
{
    EDIT *e = ED(f);
    int i, h, dx, dy;
    const char *q;
    if (job.text)
    {
        return -2;
    }
    if (!vq_gdos())
    {
        return 0;
    }
    job.text = malloc(e->len + 1);
    if (!job.text)
    {
        return -1;
    }
    buf_get(e, 0, e->len, job.text);
    job.len = e->len;
    job.pos = 0;
    job.page = 0;
    for (i = 0; i < 10; i++)
    {
        big_in[i] = 1;
    }
    big_in[0] = 21;
    big_in[10] = 2;
    graf_mouse(BUSYBEE, NULL);
    big_vdi(0, 1, 0, 0, 11);                        /* v_opnwk */
    h = big_ctl[6];
    if (h > 0)
    {
        /* asked again: EdWord found emulators that give the screen's size at first */
        big_in[0] = 0;
        big_vdi(h, 102, 0, 0, 1);                   /* vq_extnd */
    }
    if (h <= 0 || big_out[3] <= 0 || big_out[4] <= 0)
    {
        if (h > 0)
        {
            big_vdi(h, 2, 0, 0, 0);
        }
        free(job.text);
        job.text = NULL;
        graf_mouse(ARROW, NULL);
        return 0;
    }
    dx = big_out[3];                                /* the size of a dot, in thousandths of a millimetre */
    dy = big_out[4];
    job.left = 15000 / dx;
    job.top = 12000 / dy;
    job.w = big_out[0] + 1 - 2 * job.left;
    job.h = big_out[1] + 1 - 2 * job.top;
    job.line = dy >= 200 ? 1 : 200 / dy;
    font_list();                                    /* so that we know their kinds */
    font_load(h);
    job.face.h = h;
    font_use(&job.face, face.id, face.size);
    vswr_mode(h, 2);
    vst_color(h, 1);
    q = *doc_path(f) ? strrchr(doc_path(f), '\\') : NULL;
    sprintf(job.name, "%.40s", q ? q + 1 : *doc_path(f) ? doc_path(f) : "Untitled");
    graf_mouse(ARROW, NULL);
    ticks();
    status_soon();
    return 1;
}

static int wide(const char *s)
{
    int w = 0;
    while (*s)
    {
        w += job.face.w[(unsigned char)*s++];
    }
    return w;
}

/* one line of the text, or as much of it as fits */
static void row(int y)
{
    int tab = tab_size * job.face.w[' '];
    long start = job.pos, i, brk = 0, from;
    int x = 0, x0 = 0;
    for (i = start; i < job.len; i++)
    {
        int c = (unsigned char)job.text[i], w;
        if (c == '\n')
        {
            break;
        }
        w = c == '\t' ? tab - x % tab : job.face.w[c];
        if (x + w > job.w && c != ' ' && c != '\t' && i > start)
        {
            if (brk)
            {
                i = brk;
            }
            break;
        }
        x += w;
        if (c == ' ' || c == '\t')
        {
            brk = i + 1;
        }
    }
    job.pos = i < job.len && job.text[i] == '\n' ? i + 1 : i;
    for (x = 0, from = start; from < i; )
    {
        long k = from;
        for (x0 = x; k < i && job.text[k] != '\t'; k++)
        {
            if (!job.text[k])
            {
                job.text[k] = '.';
            }
            x += job.face.w[(unsigned char)job.text[k]];
        }
        font_draw(&job.face, job.left + x0, y, job.text + from, k - from);
        if (k < i)
        {
            x += tab - x % tab;
            k++;
        }
        from = k;
    }
}

void print_step(void)
{
    int y = job.top, bottom = job.top + job.h, high = job.face.high;
    char t[30];
    GRECT r;
    if (!job.text)
    {
        return;
    }
    job.page++;
    sprintf(t, "Page %d", job.page);
    font_draw(&job.face, job.left, y, job.name, strlen(job.name));
    font_draw(&job.face, job.left + job.w - wide(t), y, t, strlen(t));
    r.x = job.left;
    r.y = y + high + high / 4;
    r.w = job.w;
    r.h = job.line;
    vsf_color(job.face.h, 1);
    vsf_interior(job.face.h, 1);
    vsf_perimeter(job.face.h, 0);
    vr_recfl(job.face.h, &r);
    y += 2 * high;
    do
    {
        row(y);
        y += high;
    }
    while (job.pos < job.len && y + high <= bottom);
    big_vdi(job.face.h, 4, 0, 0, 0);                /* v_updwk: print it */
    if (job.pos < job.len)
    {
        big_vdi(job.face.h, 3, 0, 0, 0);            /* v_clrwk: the next sheet */
        status_soon();
    }
    else
    {
        job_end();
    }
}
