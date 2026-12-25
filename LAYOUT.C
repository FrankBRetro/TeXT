/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * LAYOUT.C - which part of the text is on which row of the window.
 *
 * Without wrapping a row is a line of the file. With it, a line that is too
 * wide for the window goes on in the next row, from the last space on. Only
 * the places where rows start are kept. The rows below a change count from
 * the end of the text: they stay right without being touched. */
#include "TEDIT.H"
#include <stdlib.h>
#include <string.h>

#define NOMORE (-1L)

long rows_start(EDIT *e, long r)
{
    if (r < e->rgap)
    {
        return e->row[r];
    }
    return e->len - e->row[r + e->rhole];
}

long rows_end(EDIT *e, long r)
{
    long next;
    if (r + 1 >= e->nrow)
    {
        return e->len;
    }
    next = rows_start(e, r + 1);
    return buf_at(e, next - 1) == '\n' ? next - 1 : next;
}

/* the row a place is in. Between two rows of a line it is the lower one */
long rows_of(EDIT *e, long pos)
{
    long a = 0, b = e->nrow - 1;
    while (a < b)
    {
        long m = (a + b + 1) / 2;
        if (rows_start(e, m) <= pos)
        {
            a = m;
        }
        else
        {
            b = m - 1;
        }
    }
    return a;
}

static int row_room(EDIT *e)
{
    long *p, more;
    if (e->rhole > 0)
    {
        return 1;
    }
    more = 64 + e->nrow / 8;
    p = malloc((e->nrow + more) * sizeof(long));
    if (!p)
    {
        return 0;
    }
    if (e->row)
    {
        memcpy(p, e->row, e->rgap * sizeof(long));
        memcpy(p + e->rgap + more, e->row + e->rgap, (e->nrow - e->rgap) * sizeof(long));
        free(e->row);
    }
    e->row = p;
    e->rhole = more;
    return 1;
}

static int row_add(EDIT *e, long start)
{
    if (!row_room(e))
    {
        return 0;
    }
    e->row[e->rgap++] = start;
    e->rhole--;
    e->nrow++;
    return 1;
}

static void row_gap(EDIT *e, long r)
{
    while (e->rgap > r)
    {
        e->rgap--;
        e->row[e->rgap + e->rhole] = e->len - e->row[e->rgap];
    }
    while (e->rgap < r)
    {
        e->row[e->rgap] = e->len - e->row[e->rgap + e->rhole];
        e->rgap++;
    }
}

/* Where the row after the one at pos starts, or NOMORE. *wide gets its
 * width as far as that is known without extra work. */
static long next_row(EDIT *e, long pos, long *wide)
{
    long i = pos, x = 0, brk = 0, width = e->width;
    int tab = tab_size * font_w[' '];
    for (;;)
    {
        const char *p, *end, *from;
        if (i < e->gap)
        {
            p = e->buf + i;
            end = e->buf + e->gap;
        }
        else
        {
            p = e->buf + i + e->hole;
            end = e->buf + e->len + e->hole;
        }
        from = p;
        if (font_fixed && !(width && x))
        {
            /* the usual case, and the quick one: letters of one width */
            const char *stop = width && end - p > width / font_fixed ? p + width / font_fixed : end;
            p = skip_text(p, stop, '\n');
            if (p < end && *p == '\n')
            {
                *wide = x + (p - from) * font_fixed;
                return i + (p - from) + 1;
            }
            if (!width)
            {
                x += (p - from) * font_fixed;
                i += p - from;
                from = p;
            }
            else if (p == stop && stop < end && *p != '\t')
            {
                /* the row is full: it ends at the last space, and those behind it hang over */
                if (*p == ' ')
                {
                    while (p < end && *p == ' ')
                    {
                        p++;
                    }
                }
                else
                {
                    while (p > from && p[-1] != ' ')
                    {
                        p--;
                    }
                    if (p == from)
                    {
                        p = stop > from ? stop : from + 1;
                    }
                }
                if (p < end && *p >= ' ')
                {
                    *wide = width;
                    return i + (p - from);
                }
                p = from;               /* a tab or a line end comes next: look closely */
            }
            else
            {
                p = from;
            }
        }
        while (p < end)
        {
            int c = (unsigned char)*p++, w;
            if (c == '\n')
            {
                *wide = x;
                return i + (p - from);
            }
            if (c == '\t')
            {
                w = tab - x % tab;
            }
            else
            {
                w = font_w[c];
            }
            if (width && x + w > width && c != ' ' && c != '\t' && i + (p - from) - 1 > pos)
            {
                *wide = width;
                return brk ? brk : i + (p - from) - 1;
            }
            x += w;
            if (c == ' ' || c == '\t')
            {
                brk = i + (p - from);
            }
            if (!width && font_fixed)
            {
                break;                  /* that tab is done, the quick way goes on */
            }
        }
        i += p - from;
        if (i >= e->len)
        {
            *wide = x;
            return NOMORE;
        }
    }
}

int rows_make(EDIT *e, long width)
{
    long pos = 0, wide;
    e->rhole += e->nrow;
    e->nrow = e->rgap = 0;
    e->width = width;
    e->widest = 0;
    e->ready = 1;
    while (pos != NOMORE)
    {
        if (!row_add(e, pos))
        {
            return 0;
        }
        pos = next_row(e, pos, &wide);
        if (wide > e->widest)
        {
            e->widest = wide;
        }
    }
    return 1;
}

/* Changes the text and the rows with it. first and last: the rows that look
 * different now. If the number of rows is another one, so do all below. */
int rows_change(EDIT *e, long pos, long cut, const char *s, long n, long *first, long *last)
{
    long r, p, next, wide;
    if (!e->ready)
    {
        *first = *last = 0;
        return buf_replace(e, pos, cut, s, n);
    }
    if (!buf_room(e, n))
    {
        return 0;
    }
    /* a word that has become shorter may fit in the row above, and so on up
     * through a word that is cut in pieces */
    r = rows_of(e, pos);
    if (e->width && r > 0 && buf_at(e, rows_start(e, r) - 1) != '\n')
    {
        r--;
        while (r > 0)
        {
            int c = buf_at(e, rows_start(e, r) - 1);
            if (c == '\n')
            {
                break;
            }
            r--;
            if (c == ' ' || c == '\t')
            {
                break;
            }
        }
    }
    row_gap(e, r + 1);
    while (e->nrow > e->rgap && rows_start(e, e->rgap) <= pos + cut)
    {
        e->rhole++;
        e->nrow--;
    }
    if (!buf_replace(e, pos, cut, s, n))
    {
        return 0;
    }
    *first = r;
    p = rows_start(e, r);
    for (;;)
    {
        next = next_row(e, p, &wide);
        if (wide > e->widest)
        {
            e->widest = wide;
        }
        while (e->nrow > e->rgap && (next == NOMORE || rows_start(e, e->rgap) < next))
        {
            e->rhole++;
            e->nrow--;
        }
        if (next == NOMORE || (e->nrow > e->rgap && rows_start(e, e->rgap) == next))
        {
            break;
        }
        if (!row_add(e, next))
        {
            e->ready = 0;               /* the text is right; the rows are made again */
            break;
        }
        p = next;
    }
    *last = e->rgap - 1;
    return 1;
}

long rows_x(EDIT *e, long r, long pos)
{
    long i = rows_start(e, r), x = 0;
    int tab = tab_size * font_w[' '];
    while (i < pos)
    {
        const char *p, *end, *from;
        p = from = e->buf + i + (i < e->gap ? 0 : e->hole);
        end = p + (i < e->gap && e->gap < pos ? e->gap - i : pos - i);
        i += end - p;
        while (p < end)
        {
            if (font_fixed)
            {
                from = p;
                p = skip_text(p, end, '\t');
                x += (p - from) * font_fixed;
                if (p == end)
                {
                    break;
                }
            }
            if (*p == '\t')
            {
                x += tab - x % tab;
            }
            else
            {
                x += font_w[(unsigned char)*p];
            }
            p++;
        }
    }
    return x;
}

long rows_hit(EDIT *e, long r, long x)
{
    long i, end, at = 0;
    int tab = tab_size * font_w[' '];
    if (r < 0)
    {
        return 0;
    }
    if (r >= e->nrow)
    {
        return e->len;
    }
    end = rows_end(e, r);
    for (i = rows_start(e, r); i < end; i++)
    {
        int c = buf_at(e, i), w = c == '\t' ? tab - at % tab : font_w[c];
        if (at + w / 2 >= x)
        {
            return i;
        }
        at += w;
    }
    /* the end of a wrapped row is the start of the next one: stay in this */
    if (r + 1 < e->nrow && end == rows_start(e, r + 1) && end > rows_start(e, r))
    {
        end--;
    }
    return end;
}
