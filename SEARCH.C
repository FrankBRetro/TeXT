/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * SEARCH.C - find and replace. The dialog stays open beside the text and
 * works on the document that was in front last. */
#include "TEDIT.H"
#include <stdio.h>
#include <string.h>

NEEDLE last_find;

int word_char(int c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c >= 128;
}

/* small letters, those of the Atari's character set too */
static unsigned char small[256];

static void make_small(void)
{
    static const unsigned char pairs[] = { 142, 132, 153, 148, 154, 129, 144, 130, 128, 135, 143, 134, 146, 145, 165, 164, 0 };
    int i;
    if (small['A'])
    {
        return;
    }
    for (i = 0; i < 256; i++)
    {
        small[i] = i >= 'A' && i <= 'Z' ? i + 32 : i;
    }
    for (i = 0; pairs[i]; i += 2)
    {
        small[pairs[i]] = pairs[i + 1];
    }
}

void needle_set(NEEDLE *n, const char *text, int exact, int words)
{
    char *p;
    make_small();
    sprintf(n->text, "%.63s", text);
    n->len = strlen(n->text);
    n->exact = exact;
    n->words = words;
    if (!exact)
    {
        for (p = n->text; *p; p++)
        {
            *p = small[(unsigned char)*p];
        }
    }
}

#define SAME(n, a, b) ((n)->exact ? (a) == (b) : small[a] == (b))

int needle_in(const NEEDLE *n, const char *s, long len, long from)
{
    const unsigned char *t = (const unsigned char *)s, *w = (const unsigned char *)n->text;
    long i, last = len - n->len;
    int k;
    if (!n->len)
    {
        return -1;
    }
    for (i = from; i <= last; i++)
    {
        if (!SAME(n, t[i], w[0]))
        {
            continue;
        }
        for (k = 1; k < n->len && SAME(n, t[i + k], w[k]); k++)
        {
        }
        if (k == n->len && (!n->words || ((i == 0 || !word_char(t[i - 1])) && (i == last || !word_char(t[i + k])))))
        {
            return i;
        }
    }
    return -1;
}

static int here(EDIT *e, const NEEDLE *n, long i)
{
    const unsigned char *w = (const unsigned char *)n->text;
    int k;
    if (i < 0 || i + n->len > e->len)
    {
        return 0;
    }
    for (k = 0; k < n->len; k++)
    {
        int c = buf_at(e, i + k);
        if (!SAME(n, c, w[k]))
        {
            return 0;
        }
    }
    return !n->words || (!word_char(buf_at(e, i - 1) < 0 ? ' ' : buf_at(e, i - 1)) &&
                         !word_char(buf_at(e, i + k) < 0 ? ' ' : buf_at(e, i + k)));
}

long find_from(EDIT *e, const NEEDLE *n, long i, int back)
{
    int w = (unsigned char)n->text[0];
    if (!n->len)
    {
        return -1;
    }
    if (back)
    {
        for (; i >= 0; i--)
        {
            if (here(e, n, i))
            {
                return i;
            }
        }
        return -1;
    }
    while (i + n->len <= e->len)        /* the first letter is looked for quickly, on both sides of the gap */
    {
        const unsigned char *p, *end, *from;
        if (i < e->gap)
        {
            p = (unsigned char *)e->buf + i;
            end = (unsigned char *)e->buf + e->gap;
        }
        else
        {
            p = (unsigned char *)e->buf + i + e->hole;
            end = (unsigned char *)e->buf + e->len + e->hole;
        }
        from = p;
        if (n->exact)
        {
            while (p < end && *p != w)
            {
                p++;
            }
        }
        else
        {
            while (p < end && small[*p] != w)
            {
                p++;
            }
        }
        i += p - from;
        if (p < end)
        {
            if (here(e, n, i))
            {
                return i;
            }
            i++;
        }
    }
    return -1;
}

int search_next(FORM *f, const NEEDLE *n, int back)
{
    EDIT *e = ED(f);
    long a, b, p;
    int r = 1;
    view_layout(f);
    view_selected(f, &a, &b);
    p = find_from(e, n, back ? a - 1 : b, back);
    if (p < 0)
    {
        p = find_from(e, n, back ? e->len : 0, back);
        r = 2;
    }
    if (p < 0)
    {
        return 0;
    }
    e->want = -1;
    view_select(f, p, p + n->len);
    return r;
}

long replace_all(FORM *f, const NEEDLE *n, const char *with)
{
    EDIT *e = ED(f);
    long p = 0, many = 0;
    int w = strlen(with);
    while ((p = find_from(e, n, p, 0)) >= 0)
    {
        if (!many)
        {
            graf_mouse(BUSYBEE, NULL);
            e->typing = T_NONE;
        }
        if (!buf_room(e, w))
        {
            many = -1;
            break;
        }
        undo_note(e, p, n->len, w, many ? T_ERASE : T_NONE);
        e->typing = T_ERASE;            /* the next ones belong to this one */
        e->ready = 0;
        buf_replace(e, p, n->len, with, w);
        p += w;
        e->cur = p;
        e->mark = -1;
        many++;
    }
    e->typing = T_NONE;
    if (!e->ready)
    {
        doc_changed(f);
        view_fresh(f);
        graf_mouse(ARROW, NULL);
    }
    return many;
}

/* ---- the dialog ---- */

static FORM *ready(void)
{
    FORM *f = cur_doc();
    ctl_set_text(&find_told, "");
    if (!f)
    {
        ctl_set_text(&find_told, "No text");
        return NULL;
    }
    if (!*ctl_text(&find_text))
    {
        ctl_focus(&find_text);
        return NULL;
    }
    needle_set(&last_find, ctl_text(&find_text), ctl_value(&find_exact), ctl_value(&find_words));
    return f;
}

static void go(int back)
{
    FORM *f = ready();
    if (f)
    {
        int r = search_next(f, &last_find, back);
        ctl_set_text(&find_told, !r ? "Not found" : r == 2 ? back ? "From the end" : "From the top" : "");
    }
}

void on_find_next(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    go(0);
}

void on_find_prev(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    go(1);
}

void on_replace(FORM *f, CONTROL *c)
{
    const char *with = ctl_text(&find_with);
    long a, b;
    (void)c;
    f = ready();
    if (!f)
    {
        return;
    }
    if (view_selected(f, &a, &b) && b - a == last_find.len && here(ED(f), &last_find, a))
    {
        if (!view_change(f, a, b - a, with, strlen(with), T_NONE))
        {
            return;
        }
    }
    go(0);
}

void on_replace_all(FORM *f, CONTROL *c)
{
    char t[40];
    long n;
    (void)c;
    f = ready();
    if (!f)
    {
        return;
    }
    n = replace_all(f, &last_find, ctl_text(&find_with));
    if (n < 0)
    {
        app_say("There was not enough memory for all of them. Undo takes back what was done.");
        return;
    }
    sprintf(t, "%ld replaced", n);
    ctl_set_text(&find_told, t);
}

/* what is selected, if it is a part of one line */
static int selection(char *t, int max)
{
    FORM *f = cur_doc();
    long a, b;
    if (!f || !view_selected(f, &a, &b) || b - a >= max)
    {
        return 0;
    }
    buf_get(ED(f), a, b - a, t);
    t[b - a] = 0;
    return !strchr(t, '\n') && strlen(t) == b - a;
}

void m_find(FORM *f, CONTROL *c)
{
    char t[40];
    (void)f;
    (void)c;
    if (selection(t, sizeof t))
    {
        ctl_set_text(&find_text, t);
    }
    ctl_set_text(&find_told, "");
    suggest(&find_text);
    form_show(&frm_find);
}

void m_next(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (!last_find.len)
    {
        m_find(NULL, NULL);
    }
    else if (f && !search_next(f, &last_find, 0))
    {
        say("\"%s\" is not in this text.", last_find.text);
    }
}

void m_prev(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (!last_find.len)
    {
        m_find(NULL, NULL);
    }
    else if (f && !search_next(f, &last_find, 1))
    {
        say("\"%s\" is not in this text.", last_find.text);
    }
}

void m_files(FORM *f, CONTROL *c)
{
    char t[50];
    (void)c;
    if (!frm_seek.win)
    {
        if (selection(t, 49))
        {
            ctl_set_text(&seek_text, t);
        }
        if (!*ctl_text(&seek_folder))
        {
            f = cur_doc();
            if (f && *doc_path(f) && strlen(doc_path(f)) < 78)
            {
                char p[140], *q;
                strcpy(p, doc_path(f));
                q = strrchr(p, '\\');
                if (q)
                {
                    q[1] = 0;
                    ctl_set_text(&seek_folder, p);
                }
            }
        }
        suggest(&seek_text);
    }
    form_show(&frm_seek);
}
