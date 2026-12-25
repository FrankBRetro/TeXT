/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * VIEW.C - a document in its window: drawing, the cursor, the selection,
 * the keyboard and the mouse, reading and writing the file.
 *
 * The form library looks after the window, its sliders, and which parts of
 * it can be seen. Here everything is in pixels from the top left corner of
 * the document. */
#include "TEDIT.H"
#include <formlow.h>
#include <tos.h>
#include <stdlib.h>
#include <string.h>

#define MARGIN 4                        /* pixels to the left and right of the text */

int  _doc_event(int what, FORM *f, void *p);        /* the library's own */
static long last_id, ids;               /* the document that was in front last */
static int  no_draw;                    /* while a window is moved about in its text */
static int  only_clean;                 /* saving: the file is written already */

/* ---- which document ---- */

int is_doc(FORM *f, long id)
{
    FORM *g;
    for (g = doc_next(NULL); g; g = doc_next(g))
    {
        if (g == f && g->data && ED(g)->id == id)
        {
            return 1;
        }
    }
    return 0;
}

FORM *cur_doc(void)
{
    FORM *f = doc_top();
    if (f && f->data)
    {
        return f;
    }
    for (f = doc_next(NULL); f; f = doc_next(f))
    {
        if (f->data && ED(f)->id == last_id)
        {
            return f;
        }
    }
    return doc_next(NULL);
}

/* ---- the rows ---- */

static void tell_size(FORM *f)
{
    EDIT *e = ED(f);
    long x, y;
    int w, h;
    doc_area(f, &x, &y, &w, &h);
    doc_size(f, e->width ? (long)w : e->widest + 2 * MARGIN + font_w['n'], e->nrow * font_h);
}

static void scroll_to_row(FORM *f, long r)
{
    long x, y;
    int w, h;
    no_draw = 1;                        /* to the end, and back up to where that row is the first */
    doc_area(f, &x, &y, &w, &h);
    doc_show(f, x, ED(f)->nrow * font_h - 1, 1, 1);
    doc_show(f, x, r * font_h, 1, 1);
    no_draw = 0;
}

/* makes the rows if there are none, or if the window has another width */
void view_layout(FORM *f)
{
    EDIT *e = ED(f);
    long x, y, width = 0, top = 0;
    int w, h, had = e->ready;
    doc_area(f, &x, &y, &w, &h);
    if (e->wrap)
    {
        width = w - 2 * MARGIN;
        if (width < 8 * font_w['n'])
        {
            width = 8 * font_w['n'];
        }
    }
    if (e->ready && e->width == width)
    {
        return;
    }
    if (had && e->nrow)
    {
        top = rows_start(e, y / font_h < e->nrow ? y / font_h : e->nrow - 1);
    }
    if (e->len > 20000)
    {
        graf_mouse(BUSYBEE, NULL);
    }
    if (!rows_make(e, width))
    {
        app_say("There is not enough memory to show all of this text.");
    }
    graf_mouse(ARROW, NULL);
    doc_step(f, font_w['n'], font_h);
    no_draw = 1;
    tell_size(f);
    no_draw = 0;
    if (had && y)
    {
        scroll_to_row(f, rows_of(e, top));
    }
}

static void place_of(EDIT *e, long pos, long *x, long *y)
{
    long r = rows_of(e, pos);
    *x = MARGIN + rows_x(e, r, pos);
    *y = r * font_h;
    if (e->width && *x > MARGIN + e->width)         /* spaces at the end of a row may hang over */
    {
        *x = MARGIN + e->width;
    }
}

static void show_cursor(FORM *f)
{
    long x, y;
    place_of(ED(f), ED(f)->cur, &x, &y);
    if (x <= MARGIN)
    {
        doc_show(f, 0, y, 1, font_h);
    }
    else
    {
        doc_show(f, x - 1, y, font_w['n'] < 8 ? 8 : font_w['n'], font_h);
    }
}

/* the font, or the width of tabs, is another one now */
void view_again(void)
{
    FORM *f;
    for (f = doc_next(NULL); f; f = doc_next(f))
    {
        EDIT *e = ED(f);
        long x, y;
        int w, h;
        if (!e)
        {
            continue;
        }
        e->ready = 0;
        if (!f->win)
        {
            continue;
        }
        view_layout(f);
        doc_area(f, &x, &y, &w, &h);
        show_cursor(f);
        form_redraw(f);
    }
    status_soon();
}

/* ---- drawing ---- */

/* the part of a row between left and right */
static void draw_row(EDIT *e, long r, long left, long right, int ox, int oy)
{
    static char t[514];
    long pos = rows_start(e, r), end = rows_end(e, r), x = 0;
    int tab = tab_size * font_w[' '], y = oy + r * font_h;
    while (pos < end && x < right)
    {
        int n = end - pos > 512 ? 512 : end - pos, i = 0;
        buf_get(e, pos, n, t);
        t[n] = '\t';                    /* stops the loops below */
        while (i < n && x < right)
        {
            int k = i;
            long at = x;
            if (font_fixed)
            {
                while ((k = skip_text(t + k, t + n, '\t') - t) < n && t[k] != '\t')
                {
                    if (!t[k])
                    {
                        t[k] = '.';
                    }
                    k++;
                }
                x += (long)(k - i) * font_fixed;
                if (at < left)
                {
                    long skip = (left - at) / font_fixed;
                    if (skip > k - i)
                    {
                        skip = k - i;
                    }
                    i += skip;
                    at += skip * font_fixed;
                }
                if (k > i && at < right)
                {
                    int m = (right - at) / font_fixed + 1;
                    font_draw(&face, ox + at, y, t + i, m < k - i ? m : k - i);
                }
            }
            else
            {
                while (t[k] != '\t' && x < right)
                {
                    if (!t[k])
                    {
                        t[k] = '.';
                    }
                    x += font_w[(unsigned char)t[k++]];
                    if (x <= left && !face.outline)     /* not to be seen */
                    {
                        i = k;
                        at = x;
                    }
                }
                if (face.outline)       /* whole words: a part of one would be stretched differently */
                {
                    while (t[k] != '\t' && t[k] != ' ')
                    {
                        x += font_w[(unsigned char)t[k++]];
                    }
                }
                if (k > i && x > left && at > -8000)
                {
                    font_draw(&face, ox + at, y, t + i, k - i);
                }
            }
            i = k;
            if (i < n)
            {
                x += tab - x % tab;
                i++;
            }
        }
        pos += n;
    }
}

void main_draw(FORM *f, CONTROL *c)
{
    EDIT *e = ED(f);
    int x, y, w, h, ox, oy;
    long r, last, a, b;
    GRECT clip;
    (void)c;
    if (no_draw || !e || !e->ready)
    {
        return;
    }
    draw_area(&x, &y, &w, &h);
    draw_origin(&ox, &oy);
    clip.x = ox + x;
    clip.y = oy + y;
    clip.w = w;
    clip.h = h;
    r = y / font_h;
    last = (y + h - 1) / font_h;
    if (last >= e->nrow)
    {
        last = e->nrow - 1;
    }
    font_begin(&clip);
    for (; r <= last; r++)
    {
        draw_row(e, r, x - MARGIN, x + w - MARGIN, ox + MARGIN, oy);
    }
    font_end();
    if (view_selected(f, &a, &b))
    {
        long ra = rows_of(e, a), rb = rows_of(e, b);
        for (r = ra > y / font_h ? ra : y / font_h; r <= rb && r <= last; r++)
        {
            long x0 = r == ra ? rows_x(e, r, a) : 0;
            long x1 = r == rb ? rows_x(e, r, b) : rows_x(e, r, rows_end(e, r)) + font_w[' '] / 2;
            draw_invert(MARGIN + x0, r * font_h, x1 - x0, font_h);
        }
    }
    else if (f->in_front)
    {
        long cx, cy;
        place_of(e, e->cur, &cx, &cy);
        draw_invert(cx - 1, cy, 2, font_h);
    }
}

/* draws the text from a to b again */
static void again(FORM *f, long a, long b)
{
    EDIT *e = ED(f);
    long x0, y0, x1, y1;
    if (a > b)
    {
        long t = a;
        a = b;
        b = t;
    }
    place_of(e, a, &x0, &y0);
    place_of(e, b, &x1, &y1);
    if (y0 == y1)
    {
        doc_redraw(f, x0 - 1, y0, x1 - x0 + 2, font_h);
    }
    else
    {
        doc_redraw(f, 0, y0, 0x3fffffff, y1 + font_h - y0);
    }
}

int view_selected(FORM *f, long *a, long *b)
{
    EDIT *e = ED(f);
    if (e->mark < 0 || e->mark == e->cur)
    {
        *a = *b = e->cur;
        return 0;
    }
    *a = e->mark < e->cur ? e->mark : e->cur;
    *b = e->mark < e->cur ? e->cur : e->mark;
    return 1;
}

void view_select(FORM *f, long mark, long cur)
{
    EDIT *e = ED(f);
    long a, b, c, d, old = e->cur;
    int was, is;
    if (cur < 0)
    {
        cur = 0;
    }
    if (cur > e->len)
    {
        cur = e->len;
    }
    if (mark == cur)
    {
        mark = -1;
    }
    e->typing = T_NONE;
    if (!e->ready)
    {
        e->mark = mark;
        e->cur = cur;
        return;
    }
    was = view_selected(f, &a, &b);
    if (e->mark == mark && e->cur == cur)
    {
        show_cursor(f);
        return;
    }
    if (was && mark == e->mark)         /* it grows or shrinks at one end */
    {
        e->cur = cur;
        again(f, old, cur);
    }
    else
    {
        e->mark = mark;
        e->cur = cur;
        is = view_selected(f, &c, &d);
        again(f, a, b);
        if (is || c != a)
        {
            again(f, c, d);
        }
        (void)was;
    }
    show_cursor(f);
    status_soon();
}

void view_goto(FORM *f, long line)
{
    EDIT *e = ED(f);
    long pos = buf_goto(e, line);
    view_layout(f);
    view_select(f, buf_end(e, pos), pos);
}

/* ---- changing the text ---- */

static void changed(FORM *f, long pos, long first, long last, long rows)
{
    EDIT *e = ED(f);
    long x = 0;
    if (!e->ready)
    {
        view_layout(f);
        form_redraw(f);
    }
    else
    {
        no_draw = 1;                    /* what the new size may scroll is drawn below */
        tell_size(f);
        no_draw = 0;
        if (e->nrow != rows)
        {
            long ax, ay;
            int w, h;
            doc_area(f, &ax, &ay, &w, &h);
            if (first * font_h < ay)
            {
                doc_redraw(f, 0, ay, 0x3fffffff, h);
            }
            else
            {
                doc_redraw(f, 0, first * font_h, 0x3fffffff, ay + h - first * font_h);
            }
        }
        else
        {
            if (first == last && !face.outline)
            {
                x = rows_x(e, first, pos) + MARGIN - 1;
            }
            doc_redraw(f, x, first * font_h, 0x3fffffff, (last - first + 1) * font_h);
        }
        show_cursor(f);
    }
    status_soon();
}

/* Puts n letters in the place of `cut` others, with undo. The cursor ends
 * up behind them. */
int view_change(FORM *f, long pos, long cut, const char *s, long n, int kind)
{
    EDIT *e = ED(f);
    long first, last, rows, a, b;
    if (!cut && !n)
    {
        return 1;
    }
    view_layout(f);
    a = e->typing;
    if ((view_selected(f, &first, &last) && (first != pos || last != pos + cut)) || (e->cur != pos && e->cur != pos + cut))
    {
        view_select(f, -1, pos);
        e->typing = a;
    }
    if (!buf_room(e, n))
    {
        app_say("There is not enough memory for this.");
        return 0;
    }
    undo_note(e, pos, cut, n, kind);
    rows = e->nrow;
    b = rows_change(e, pos, cut, s, n, &first, &last);
    if (!b)
    {
        return 0;
    }
    e->cur = pos + n;
    e->mark = -1;
    e->want = -1;
    doc_changed(f);
    changed(f, pos, first, last, rows);
    return 1;
}

void view_insert(FORM *f, const char *s, long n)
{
    long a, b;
    view_selected(f, &a, &b);
    view_change(f, a, b - a, s, n, n == 1 && *s != '\n' ? T_TYPE : T_NONE);
}

/* Takes back what was done last: all changes with its number. Each one is
 * turned round and goes to the other list. */
void view_undo(FORM *f, int redo)
{
    EDIT *e = ED(f);
    CHANGE **from = redo ? &e->redo : &e->undo, **to = redo ? &e->undo : &e->redo, *c, *n;
    long group, many = 0, a = 0, b = 0;
    if (!*from)
    {
        return;
    }
    view_layout(f);
    group = (*from)->group;
    for (c = *from; c && c->group == group; c = c->next)
    {
        many++;
    }
    if (many > 1)
    {
        graf_mouse(BUSYBEE, NULL);
        e->ready = 0;
    }
    view_select(f, -1, e->cur);
    while ((c = *from) != NULL && c->group == group)
    {
        long first, last, rows = e->nrow;
        n = malloc(sizeof(CHANGE) + c->added);
        if (!n || !buf_room(e, c->cut))
        {
            free(n);
            app_say("There is not enough memory for this.");
            break;
        }
        n->pos = c->pos;
        n->cut = c->added;
        n->added = c->cut;
        n->group = group;
        n->before = e->cur;
        buf_get(e, c->pos, c->added, n->text);
        if (many == 1 && e->cur != c->pos)
        {
            view_select(f, -1, c->pos);
        }
        rows_change(e, c->pos, c->added, c->text, c->cut, &first, &last);
        a = c->pos;
        b = c->pos + c->cut;
        n->next = *to;
        *to = n;
        e->kept += sizeof(CHANGE) + n->cut;
        *from = c->next;
        e->kept -= sizeof(CHANGE) + c->cut;
        free(c);
        e->cur = b;
        if (many == 1)
        {
            changed(f, a, first, last, rows);
        }
    }
    e->typing = T_NONE;
    e->want = -1;
    doc_changed(f);
    if (!e->ready)
    {
        view_fresh(f);
    }
    graf_mouse(ARROW, NULL);
    status_soon();
}

void view_fresh(FORM *f)
{
    view_layout(f);
    show_cursor(f);
    form_redraw(f);
    status_soon();
}

void view_wrap(FORM *f, int on)
{
    ED(f)->wrap = on;
    view_fresh(f);
    menus();
    status_soon();
}

void view_eol(FORM *f, int eol)
{
    EDIT *e = ED(f);
    if (e->eol != eol || e->mixed)
    {
        e->eol = eol;
        e->mixed = 0;
        doc_changed(f);
    }
    menus();
    status_soon();
}

/* ---- moving about ---- */

static long word_left(EDIT *e, long p)
{
    while (p > 0 && !word_char(buf_at(e, p - 1)))
    {
        p--;
    }
    while (p > 0 && word_char(buf_at(e, p - 1)))
    {
        p--;
    }
    return p;
}

static long word_right(EDIT *e, long p)
{
    while (p < e->len && word_char(buf_at(e, p)))
    {
        p++;
    }
    while (p < e->len && !word_char(buf_at(e, p)))
    {
        p++;
    }
    return p;
}

static void move(FORM *f, long to, int select)
{
    EDIT *e = ED(f);
    view_select(f, select ? (e->mark < 0 ? e->cur : e->mark) : -1, to);
}

static void move_rows(FORM *f, long by, int select)
{
    EDIT *e = ED(f);
    long r = rows_of(e, e->cur), want = e->want;
    if (want < 0)
    {
        want = rows_x(e, r, e->cur);
    }
    r += by;
    if (r < 0)
    {
        r = 0;
    }
    if (r >= e->nrow)
    {
        r = e->nrow - 1;
    }
    move(f, rows_hit(e, r, want), select);
    e->want = want;
}

/* Return: with the spaces and tabs the line starts with */
static void new_line(FORM *f)
{
    EDIT *e = ED(f);
    char t[82];
    int n = 1;
    long a, b, p;
    t[0] = '\n';
    view_selected(f, &a, &b);
    if (auto_indent)
    {
        for (p = buf_start(e, a); p < a && n < 81; p++)
        {
            int c = buf_at(e, p);
            if (c != ' ' && c != '\t')
            {
                break;
            }
            t[n++] = c;
        }
    }
    view_change(f, a, b - a, t, n, T_NONE);
}

static void tab_key(FORM *f)
{
    EDIT *e = ED(f);
    long a, b, p;
    int col = 0;
    if (!soft_tabs)
    {
        view_insert(f, "\t", 1);
        return;
    }
    view_selected(f, &a, &b);
    for (p = buf_start(e, a); p < a; p++)
    {
        col += buf_at(e, p) == '\t' ? tab_size - col % tab_size : 1;
    }
    view_change(f, a, b - a, "                ", tab_size - col % tab_size, T_NONE);
}

/* 1: the key was one of ours */
static int key(FORM *f, int code, int ks)
{
    EDIT *e = ED(f);
    int k = code >> 8 & 255, a = code & 255, shift = (ks & (K_LSHIFT | K_RSHIFT)) != 0, ctrl = (ks & K_CTRL) != 0;
    long x, y, p, q;
    int w, h, page;
    char c;
    view_layout(f);
    doc_area(f, &x, &y, &w, &h);
    page = h / font_h - 1;
    if (page < 1)
    {
        page = 1;
    }
    switch (k)
    {
    case 0x48:                          /* up; with Control a page */
        move_rows(f, ctrl ? -page : -1, shift);
        return 1;
    case 0x50:
        move_rows(f, ctrl ? page : 1, shift);
        return 1;
    case 0x49:                          /* the page keys of PC keyboards */
        move_rows(f, -page, shift);
        return 1;
    case 0x51:
        move_rows(f, page, shift);
        return 1;
    }
    e->want = -1;
    switch (k)
    {
    case 0x4B:                          /* left; with Control a word */
    case 0x73:
        if (view_selected(f, &p, &q) && !shift && !ctrl)
        {
            move(f, p, 0);
        }
        else
        {
            move(f, ctrl || k == 0x73 ? word_left(e, e->cur) : e->cur - 1, shift);
        }
        return 1;
    case 0x4D:
    case 0x74:
        if (view_selected(f, &p, &q) && !shift && !ctrl)
        {
            move(f, q, 0);
        }
        else
        {
            move(f, ctrl || k == 0x74 ? word_right(e, e->cur) : e->cur + 1, shift);
        }
        return 1;
    case 0x47:                          /* Clr Home: the start; with Shift the end */
    case 0x77:
        move(f, shift ? e->len : 0, 0);
        return 1;
    case 0x4F:                          /* End, on PC keyboards */
        move(f, rows_hit(e, rows_of(e, e->cur), 0x3fffffff), shift);
        return 1;
    case 0x61:                          /* Undo */
        view_undo(f, shift);
        return 1;
    case 0x3D:                          /* F3, Shift F3 */
    case 0x56:
        if (last_find.len)
        {
            search_next(f, &last_find, k == 0x56 || shift);
        }
        return 1;
    case 0x0E:                          /* Backspace */
        if (view_selected(f, &p, &q))
        {
            view_change(f, p, q - p, NULL, 0, T_NONE);
        }
        else if (p > 0)
        {
            q = ctrl ? word_left(e, p) : p - 1;
            view_change(f, q, p - q, NULL, 0, T_ERASE);
        }
        return 1;
    case 0x53:                          /* Delete */
        if (view_selected(f, &p, &q))
        {
            view_change(f, p, q - p, NULL, 0, T_NONE);
        }
        else if (p < e->len)
        {
            q = ctrl ? word_right(e, p) : p + 1;
            view_change(f, p, q - p, NULL, 0, T_ERASE);
        }
        return 1;
    case 0x0F:
        tab_key(f);
        return 1;
    case 0x1C:                          /* Return, Enter */
    case 0x72:
        new_line(f);
        return 1;
    case 0x01:                          /* Esc */
        move(f, e->cur, 0);
        return 1;
    }
    if (ctrl && (a == 26 || a == 25))   /* ^Z, ^Y, as elsewhere */
    {
        view_undo(f, a == 25);
        return 1;
    }
    if (a >= ' ' && a != 127 && !ctrl)
    {
        c = a;
        view_insert(f, &c, 1);
        return 1;
    }
    return 0;
}

/* ---- the mouse ---- */

static long hit(FORM *f)
{
    if (f->y < 0)
    {
        return 0;
    }
    return rows_hit(ED(f), f->y / font_h, f->x - MARGIN);
}

static void click(FORM *f)
{
    EDIT *e = ED(f);
    long p, a, b;
    view_layout(f);
    e->want = -1;
    p = hit(f);
    if (f->clicks > 1)                  /* the word */
    {
        for (a = p; a > 0 && word_char(buf_at(e, a - 1)); a--)
        {
        }
        for (b = p; b < e->len && word_char(buf_at(e, b)); b++)
        {
        }
        view_select(f, a, b);
        return;
    }
    if (_form_shift & (K_LSHIFT | K_RSHIFT))
    {
        move(f, p, 1);
    }
    else
    {
        view_select(f, -1, p);
    }
    a = e->mark < 0 ? e->cur : e->mark;
    wind_update(BEG_MCTRL);
    while (form_drag(f))
    {
        p = hit(f);
        if (p != e->cur)
        {
            view_select(f, a, p);
        }
    }
    wind_update(END_MCTRL);
}

/* ---- what the library tells us ---- */

int doc_event(int what, FORM *f, void *p)
{
    int r;
    if (what == DOC_KEY && f->data)
    {
        return key(f, f->keycode, *(int *)p);
    }
    if (what == DOC_CLICK && f->data)
    {
        _doc_event(what, f, p);         /* it only works out where that is in the text */
        click(f);
        return 1;
    }
    r = _doc_event(what, f, p);
    if (what == DOC_CLOSE || what == DOC_NEW)
    {
        menus();
        status_soon();
    }
    return r;
}

void main_open(FORM *f, CONTROL *c)
{
    EDIT *e = malloc(sizeof(EDIT));
    (void)c;
    if (!e || !buf_init(e))
    {
        free(e);
        doc_error(f, "There is not enough memory.");
        return;
    }
    f->data = e;
    e->id = ++ids;
    e->wrap = new_wrap;
    e->eol = new_eol;
}

void main_close(FORM *f, CONTROL *c)
{
    (void)c;
    if (ED(f))
    {
        buf_free(ED(f));
        free(f->data);
        f->data = NULL;
    }
    status_soon();
}

void main_resize(FORM *f, CONTROL *c)
{
    EDIT *e = ED(f);
    long was = e->width;
    int had = e->ready;
    (void)c;
    view_layout(f);
    if (e->width != was || !had)
    {
        form_redraw(f);
    }
}

void main_front(FORM *f, CONTROL *c)
{
    EDIT *e = ED(f);
    (void)c;
    if (f->in_front)
    {
        last_id = e->id;
    }
    if (e->ready && (e->mark < 0 || e->mark == e->cur))
    {
        again(f, e->cur, e->cur);       /* the cursor is only shown in front */
    }
    menus();
    status_soon();
}

/* ---- files ---- */

void main_load(FORM *f, CONTROL *c)
{
    EDIT *e = ED(f);
    long h, n, lines;
    char *b;
    (void)c;
    h = Fopen(doc_path(f), 0);
    if (h < 0)
    {
        doc_error(f, "The file can't be opened.");
        return;
    }
    n = Fseek(0, h, 2);
    Fseek(0, h, 0);
    b = n < 0 ? NULL : malloc(n + 2048);
    if (!b)
    {
        Fclose(h);
        doc_error(f, "There is not enough memory for this file.");
        return;
    }
    if (n && Fread(h, n, b) != n)
    {
        Fclose(h);
        free(b);
        doc_error(f, "The file can't be read.");
        return;
    }
    Fclose(h);
    h = buf_clean(b, n, &e->eol, &e->mixed, &e->zeros, &lines);
    buf_adopt(e, b, h, n + 2048, lines);
}

/* The old file goes when the new one is complete. */
int view_store(FORM *f, const char *path)
{
    static char b[4100];
    static const char *const end[] = { "\r\n", "\n", "\r" };
    EDIT *e = ED(f);
    char temp[140];
    const char *q, *leaf = path;
    long h, i;
    int n = 0, ok = 1;
    if (strlen(path) > 126)
    {
        return 0;
    }
    for (q = path; *q; q++)
    {
        if (*q == '\\' || *q == ':' || *q == '/')
        {
            leaf = q + 1;
        }
    }
    if (!*leaf)
    {
        return 0;
    }
    memcpy(temp, path, leaf - path);
    strcpy(temp + (leaf - path), "TEXTSAVE.$$$");
    h = Fcreate(temp, 0);
    if (h < 0)
    {
        return 0;
    }
    for (i = 0; i < e->len && ok; )
    {
        /* a piece without a line end, or the line end itself */
        const char *p = e->buf + i + (i < e->gap ? 0 : e->hole);
        long most = i < e->gap ? e->gap - i : e->len - i, k;
        if (most > 4096 - n)
        {
            most = 4096 - n;
        }
        k = skip_text(p, p + most, '\n') - p;
        if (k < most && p[k] != '\n')
        {
            k++;                        /* a tab, say */
        }
        memcpy(b + n, p, k);
        n += k;
        i += k;
        if (k < most && p[k] == '\n')
        {
            for (q = end[e->eol]; *q; q++)
            {
                b[n++] = *q;
            }
            i++;
        }
        if (n >= 4096)
        {
            ok = Fwrite(h, n, b) == n;
            n = 0;
        }
    }
    if (ok && n)
    {
        ok = Fwrite(h, n, b) == n;
    }
    if (Fclose(h) < 0)
    {
        ok = 0;
    }
    if (ok && Fattrib(path, 0, 0) >= 0 && Fdelete(path) < 0)
    {
        ok = 0;
    }
    if (ok)
    {
        return Frename(0, temp, path) >= 0;         /* if not, it is at least there under the other name */
    }
    Fdelete(temp);
    return 0;
}

void main_save(FORM *f, CONTROL *c)
{
    (void)c;
    if (!only_clean && !view_store(f, doc_path(f)))
    {
        doc_error(f, "The file can't be written.");
        return;
    }
    ED(f)->mixed = 0;
    ED(f)->typing = T_NONE;
    status_soon();
}

/* the library keeps the name and the * in the title */
void view_clean(FORM *f, const char *path)
{
    strcpy((char *)doc_path(f), path);
    only_clean = 1;
    doc_save(f);
    only_clean = 0;
}
