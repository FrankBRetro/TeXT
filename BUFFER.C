/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * BUFFER.C - the text of a document, line numbers, and undo.
 *
 * The text has a gap at the place that was changed last, so that typing
 * moves nothing, however long the file is. */
#include "TEDIT.H"
#include <stdlib.h>
#include <string.h>

#define SPARE     2048L                 /* the gap to begin with */
#define UNDO_MOST 100000L               /* bytes kept for undo in each document */

int buf_init(EDIT *e)
{
    memset(e, 0, sizeof *e);
    e->buf = malloc(SPARE);
    if (!e->buf)
    {
        return 0;
    }
    e->hole = SPARE;
    e->mark = e->want = -1;
    e->nline = e->knownline = 1;
    return 1;
}

void buf_free(EDIT *e)
{
    undo_forget(&e->undo, e);
    undo_forget(&e->redo, e);
    free(e->buf);
    free(e->row);
    e->buf = NULL;
    e->row = NULL;
}

int buf_at(EDIT *e, long i)
{
    if (i < 0 || i >= e->len)
    {
        return -1;
    }
    return (unsigned char)e->buf[i < e->gap ? i : i + e->hole];
}

void buf_get(EDIT *e, long pos, long n, char *to)
{
    long a = 0;
    if (pos < e->gap)
    {
        a = e->gap - pos;
        if (a > n)
        {
            a = n;
        }
        memcpy(to, e->buf + pos, a);
    }
    if (n > a)
    {
        memcpy(to + a, e->buf + pos + a + e->hole, n - a);
    }
}

static void gap_to(EDIT *e, long pos)
{
    if (pos < e->gap)
    {
        memmove(e->buf + pos + e->hole, e->buf + pos, e->gap - pos);
    }
    else if (pos > e->gap)
    {
        memmove(e->buf + e->gap, e->buf + e->gap + e->hole, pos - e->gap);
    }
    e->gap = pos;
}

int buf_room(EDIT *e, long n)
{
    char *b;
    long more;
    if (e->hole >= n)
    {
        return 1;
    }
    more = n - e->hole + SPARE + e->len / 16;
    b = malloc(e->len + e->hole + more);
    if (!b)                             /* just as much as is needed, then */
    {
        more = n - e->hole;
        b = malloc(e->len + e->hole + more);
        if (!b)
        {
            return 0;
        }
    }
    memcpy(b, e->buf, e->gap);
    memcpy(b + e->gap + e->hole + more, e->buf + e->gap + e->hole, e->len - e->gap);
    free(e->buf);
    e->buf = b;
    e->hole += more;
    return 1;
}

static long count(const char *s, long n)
{
    const char *end = s + n;
    long k = 0;
    while ((s = skip_text(s, end, '\n')) < end)
    {
        if (*s++ == '\n')
        {
            k++;
        }
    }
    return k;
}

/* the line ends between a and b */
static long between(EDIT *e, long a, long b)
{
    long n = 0;
    if (a < e->gap)
    {
        long m = b < e->gap ? b : e->gap;
        n = count(e->buf + a, m - a);
        a = m;
    }
    if (a < b)
    {
        n += count(e->buf + a + e->hole, b - a);
    }
    return n;
}

/* counting starts at the last place that was asked for, so that it stays
 * quick while the cursor moves about at the end of a long file */
long buf_line(EDIT *e, long pos)
{
    if (pos < e->known / 2)
    {
        e->known = 0;
        e->knownline = 1;
    }
    if (pos >= e->known)
    {
        e->knownline += between(e, e->known, pos);
    }
    else
    {
        e->knownline -= between(e, pos, e->known);
    }
    e->known = pos;
    return e->knownline;
}

long buf_goto(EDIT *e, long line)
{
    long i, n = 1;
    if (line < 1)
    {
        line = 1;
    }
    if (line > e->nline)
    {
        line = e->nline;
    }
    if (e->known && e->knownline <= line)       /* from the last place that was asked for */
    {
        i = buf_start(e, e->known);
        n = e->knownline;
    }
    else
    {
        i = 0;
    }
    while (n < line)
    {
        i = buf_end(e, i) + 1;
        n++;
    }
    return i;
}

long buf_start(EDIT *e, long pos)
{
    while (pos > 0 && buf_at(e, pos - 1) != '\n')
    {
        pos--;
    }
    return pos;
}

long buf_end(EDIT *e, long pos)
{
    while (pos < e->len)
    {
        char *from = e->buf + pos + (pos < e->gap ? 0 : e->hole);
        char *end = pos < e->gap ? e->buf + e->gap : e->buf + e->len + e->hole;
        char *p = skip_text(from, end, '\n');
        pos += p - from;
        if (p < end)
        {
            if (*p == '\n')
            {
                break;
            }
            pos++;
        }
    }
    return pos;
}

int buf_replace(EDIT *e, long pos, long cut, const char *s, long n)
{
    if (!buf_room(e, n))
    {
        return 0;
    }
    buf_line(e, pos);                   /* what is known is not behind the change */
    gap_to(e, pos);
    e->nline -= count(e->buf + pos + e->hole, cut);
    e->hole += cut;
    e->len -= cut;
    if (n)
    {
        memcpy(e->buf + pos, s, n);
        e->nline += count(s, n);
    }
    e->gap += n;
    e->hole -= n;
    e->len += n;
    return 1;
}

void buf_adopt(EDIT *e, char *b, long len, long size, long lines)
{
    free(e->buf);
    e->buf = b;
    e->len = e->gap = len;
    e->hole = size - len;
    e->nline = lines;
    e->known = 0;
    e->knownline = 1;
    e->ready = 0;
}

/* The three kinds of line ends all become \n, in place. The most frequent
 * one is what the file will be saved with. */
long buf_clean(char *b, long n, int *eol, int *mixed, int *zeros, long *lines)
{
    long crlf = 0, lf = 0, cr = 0;
    char *p = b, *q = b, *end = b + n;
    *zeros = 0;
    while (p < end)
    {
        char *stop = skip_text(p, end, '\r');
        int c;
        if (q != p)
        {
            memmove(q, p, stop - p);
        }
        q += stop - p;
        if (stop == end)
        {
            break;
        }
        p = stop;
        c = *p++;
        if (c == '\r')
        {
            if (p < end && *p == '\n')
            {
                p++;
                crlf++;
            }
            else
            {
                cr++;
            }
            c = '\n';
        }
        else if (c == '\n')
        {
            lf++;
        }
        else if (!c)
        {
            *zeros = 1;
        }
        *q++ = c;
    }
    *lines = 1 + crlf + lf + cr;
    *mixed = (crlf != 0) + (lf != 0) + (cr != 0) > 1;
    if (crlf || lf || cr)
    {
        *eol = crlf >= lf && crlf >= cr ? EOL_CRLF : lf >= cr ? EOL_LF : EOL_CR;
    }
    return q - b;
}

/* ---- undo ---- */

void undo_forget(CHANGE **c, EDIT *e)
{
    while (*c)
    {
        CHANGE *next = (*c)->next;
        e->kept -= sizeof(CHANGE) + (*c)->cut;
        free(*c);
        *c = next;
    }
}

/* the oldest changes go when there are too many of them, but never the one
 * that is being made */
static void undo_trim(EDIT *e)
{
    CHANGE *c = e->undo;
    long sum = 0;
    if (e->kept <= UNDO_MOST)
    {
        return;
    }
    for (; c; c = c->next)
    {
        sum += sizeof(CHANGE) + c->cut;
        if (c->next && c->next->group != c->group && sum > UNDO_MOST / 2)
        {
            undo_forget(&c->next, e);
            return;
        }
    }
}

/* Writes down what is going to happen: `cut` letters at pos will be replaced
 * by `added` others. Letters typed one after the other are one change. */
int undo_note(EDIT *e, long pos, long cut, long added, int kind)
{
    CHANGE *c = e->undo;
    undo_forget(&e->redo, e);
    if (kind == T_TYPE && e->typing == T_TYPE && !cut && c && c->pos + c->added == pos)
    {
        c->added += added;
        return 1;
    }
    if (kind != T_ERASE || e->typing != T_ERASE)        /* letters erased in a row go together */
    {
        e->group++;
    }
    e->typing = kind;
    c = malloc(sizeof(CHANGE) + cut);
    if (!c)
    {
        undo_forget(&e->undo, e);       /* rather this than not being able to work */
        c = malloc(sizeof(CHANGE) + cut);
        if (!c)
        {
            e->typing = T_NONE;
            return 0;
        }
    }
    c->pos = pos;
    c->cut = cut;
    c->added = added;
    c->group = e->group;
    c->before = e->cur;
    buf_get(e, pos, cut, c->text);
    c->next = e->undo;
    e->undo = c;
    e->kept += sizeof(CHANGE) + cut;
    undo_trim(e);
    return 1;
}
