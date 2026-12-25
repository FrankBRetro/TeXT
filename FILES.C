/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * FILES.C - find in files. The search goes on in small steps between the
 * other events: one folder is read, or 8 KB of a file, and then everybody
 * else has a turn. A file that is open and has been changed is searched as
 * it is in its window. */
#include "TEDIT.H"
#include <formlow.h>
#include <folder.h>
#include <tos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEEP   16                       /* folders in folders */
#define PIECE  8192
#define MOST   2000                     /* lines found */
#define SHOWN  100                      /* letters of each */

typedef struct HIT
{
    struct HIT *next;
    long line;
    const char *path;
    char text[1];
} HIT;

typedef struct PATH
{
    struct PATH *next;
    char name[1];
} PATH;

typedef struct
{
    FILEINFO *v;
    int n, i, len;                      /* len: of the folder's path */
} LEVEL;

static NEEDLE want;
static LEVEL  level[DEEP];
static int    depth = -1, below;
static char   path[140], masks[64];
static HIT   *hits, **tail = &hits;
static PATH  *paths;
static long   nhit, nfile;
void (*files_done)(void);

static long   fh = -1;                  /* the file being read */
static char  *piece;
static int    held, first, at_end;      /* bytes left over from the last piece; is this the first one? */
static long   line;
static const char *file;                /* its path, kept for the hits */

int files_busy(void)
{
    return depth >= 0;
}

long files_found(void)
{
    return nhit;
}

long files_read(void)
{
    return nfile;
}

static void forget(void)
{
    if (hits_list.form && hits_list.data)
    {
        table_clear(&hits_list);
    }
    while (hits)
    {
        HIT *h = hits;
        hits = h->next;
        free(h);
    }
    tail = &hits;
    while (paths)
    {
        PATH *p = paths;
        paths = p->next;
        free(p);
    }
    nhit = nfile = 0;
}

static void close_file(void)
{
    if (fh >= 0)
    {
        Fclose(fh);
    }
    fh = -1;
    held = 0;
}

static void finish(void)
{
    close_file();
    while (depth >= 0)
    {
        free(level[depth--].v);
    }
    free(piece);
    piece = NULL;
    ticks();
    if (files_done)
    {
        files_done();
    }
}

void files_stop(void)
{
    if (files_busy())
    {
        finish();
    }
}

/* ---- a line that has it ---- */

static const char *keep_path(void)
{
    PATH *p;
    if (file)
    {
        return file;
    }
    p = malloc(sizeof(PATH) + strlen(path));
    if (!p)
    {
        return NULL;
    }
    strcpy(p->name, path);
    p->next = paths;
    paths = p;
    return file = p->name;
}

static int hit(long at, const char *s, long n)
{
    HIT *h;
    char row[SHOWN + 180];
    int i;
    if (nhit >= MOST)
    {
        return 0;
    }
    while (n && (*s == ' ' || *s == '\t'))
    {
        s++;
        n--;
    }
    if (n > SHOWN)
    {
        n = SHOWN;
    }
    h = malloc(sizeof(HIT) + n);
    if (!h || !keep_path())
    {
        free(h);
        return 0;
    }
    h->next = NULL;
    h->line = at;
    h->path = file;
    for (i = 0; i < n; i++)
    {
        h->text[i] = (unsigned char)s[i] < ' ' ? ' ' : s[i];
    }
    h->text[n] = 0;
    *tail = h;
    tail = &h->next;
    nhit++;
    sprintf(row, "%s\t%ld\t%s", file_name(file), at, h->text);
    table_add(&hits_list, row, 0, (long)h);
    return 1;
}

/* an open document that has been changed: what is in the window counts */
static int in_window(void)
{
    FORM *f;
    char t[SHOWN + 70];
    for (f = doc_next(NULL); f; f = doc_next(f))
    {
        if (ED(f) && f->title[0] == '*' && !stricmp(doc_path(f), path))
        {
            EDIT *e = ED(f);
            long p = 0, a, b, n;
            while ((p = find_from(e, &want, p, 0)) >= 0)
            {
                a = buf_start(e, p);
                b = buf_end(e, p);
                n = b - a > SHOWN + 60 ? SHOWN + 60 : b - a;
                buf_get(e, a, n, t);
                if (!hit(buf_line(e, p), t, n))
                {
                    break;
                }
                p = b;
            }
            nfile++;
            return 1;
        }
    }
    return 0;
}

/* 8 KB of the file. 0: there is no more, or no more is wanted */
static int read_piece(void)
{
    long n;
    char *p = piece, *end, *q;
    n = Fread(fh, PIECE - held, piece + held);
    if (n < 0)
    {
        return 0;
    }
    at_end = n < PIECE - held;
    end = piece + held + n;
    if (first)
    {
        first = 0;
        for (q = p; q < end; q++)
        {
            if (!*q)                    /* a program or a picture */
            {
                return 0;
            }
        }
        nfile++;
    }
    for (;;)
    {
        for (q = p; q < end && *q != '\n' && *q != '\r'; q++)
        {
        }
        if (q == end || (*q == '\r' && q + 1 == end && !at_end))
        {
            break;                      /* the rest of this line comes with the next piece */
        }
        if (needle_in(&want, p, q - p, 0) >= 0 && !hit(line, p, q - p))
        {
            return 0;
        }
        line++;
        p = q + (*q == '\r' && q + 1 < end && q[1] == '\n' ? 2 : 1);
    }
    held = end - p;
    if (at_end)
    {
        if (held && needle_in(&want, p, held, 0) >= 0)
        {
            hit(line, p, held);
        }
        return 0;
    }
    if (held > PIECE - 512)             /* a line longer than that is searched in parts */
    {
        if (needle_in(&want, p, held, 0) >= 0 && !hit(line, p, held))
        {
            return 0;
        }
        p = end - want.len;
        held = want.len;
    }
    memmove(piece, p, held);
    return 1;
}

/* ---- the folders ---- */

static int enter(void)                  /* the folder in path, which ends with a \ */
{
    LEVEL *l;
    if (depth + 1 >= DEEP || strlen(path) > 122)
    {
        return 0;
    }
    l = &level[depth + 1];
    l->len = strlen(path);
    strcat(path, "*.*");
    l->n = folder_read(path, &l->v);
    path[l->len] = 0;
    l->i = 0;
    if (l->n < 0)
    {
        return 0;
    }
    depth++;
    return 1;
}

static int fits(const char *name)
{
    const char *p = masks;
    char m[64];
    while (*p)
    {
        int n = strcspn(p, " ;,");
        if (n)
        {
            memcpy(m, p, n);
            m[n] = 0;
            if (_fits(m, name))
            {
                return 1;
            }
        }
        p += n;
        while (*p == ' ' || *p == ';' || *p == ',')
        {
            p++;
        }
    }
    return 0;
}

int files_start(const char *text, const char *folder, const char *mask, int below_, int exact, int words)
{
    int n;
    files_stop();
    forget();
    needle_set(&want, text, exact, words);
    n = strlen(folder);
    if (!want.len || !n || n > 120)
    {
        return 0;
    }
    strcpy(path, folder);
    if (path[n - 1] != '\\')
    {
        strcat(path, "\\");
    }
    if (!file_is_folder(path))
    {
        return 0;
    }
    sprintf(masks, "%.63s", *mask ? mask : "*.*");
    below = below_;
    piece = malloc(PIECE);
    if (!piece || !enter())
    {
        free(piece);
        piece = NULL;
        return 0;
    }
    ticks();
    return 1;
}

void files_step(void)
{
    LEVEL *l;
    FILEINFO *v;
    int tries;
    if (fh >= 0)
    {
        if (!read_piece())
        {
            close_file();
            if (nhit >= MOST)
            {
                finish();
            }
        }
        return;
    }
    for (tries = 0; tries < 50; tries++)        /* names that do not fit cost next to nothing */
    {
        if (depth < 0)
        {
            return;
        }
        l = &level[depth];
        if (l->i >= l->n)
        {
            free(l->v);
            depth--;
            if (depth < 0)
            {
                finish();
                return;
            }
            continue;
        }
        v = &l->v[l->i++];
        if (l->len + strlen(v->name) > 124)
        {
            continue;
        }
        strcpy(path + l->len, v->name);
        if (v->folder)
        {
            if (below)
            {
                strcat(path, "\\");
                enter();
                return;
            }
            continue;
        }
        if (!fits(v->name))
        {
            continue;
        }
        file = NULL;
        if (in_window())
        {
            return;
        }
        fh = Fopen(path, 0);
        if (fh >= 0)
        {
            first = 1;
            held = 0;
            line = 1;
        }
        return;
    }
}

char *files_report(void)
{
    HIT *h;
    long n = 1;
    char *b, *p;
    for (h = hits; h; h = h->next)
    {
        n += strlen(h->path) + strlen(h->text) + 14;
    }
    b = malloc(n);
    if (!b)
    {
        return NULL;
    }
    *b = 0;
    for (p = b, h = hits; h; h = h->next)
    {
        p += sprintf(p, "%s%s:%ld:%s", h == hits ? "" : "\n", h->path, h->line, h->text);
    }
    return b;
}

/* ---- the windows ---- */

static void told(void)
{
    char t[100];
    sprintf(t, "%ld line%s in %ld file%s%s", nhit, nhit == 1 ? "" : "s", nfile, nfile == 1 ? "" : "s",
            files_busy() ? "..." : nhit >= MOST ? ", then stopped" : "");
    ctl_set_text(&hits_told, t);
}

/* from the timer, after a step */
void files_show_state(void)
{
    static long shown, seen;
    if (!frm_hits.win)
    {
        shown = 0;
        return;
    }
    if (nhit != shown)
    {
        ctl_redraw(&hits_list);
    }
    if (nhit != shown || nfile >= seen + 10 || nfile < seen || !files_busy())
    {
        told();
        seen = nfile;
    }
    shown = nhit;
    if (!files_busy())
    {
        ctl_enable(&hits_stop, 0);
    }
}

static void chosen(const char *p)
{
    char t[140], *q;
    if (!p)
    {
        return;
    }
    strcpy(t, p);
    q = strrchr(t, '\\');
    if (q)
    {
        q[1] = 0;
        ctl_set_text(&seek_folder, t);
    }
}

void on_browse(FORM *f, CONTROL *c)
{
    char p[140];
    (void)f;
    (void)c;
    sprintf(p, "%s", ctl_text(&seek_folder));
    file_ask(p, "Any file in that folder", "*.*", chosen);
}

void on_search(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!*ctl_text(&seek_text))
    {
        ctl_set_text(&seek_told, "What should be searched for?");
        ctl_focus(&seek_text);
        return;
    }
    ctl_set_text(&seek_told, "");
    if (!files_start(ctl_text(&seek_text), ctl_text(&seek_folder), ctl_text(&seek_mask),
                     ctl_value(&seek_below), ctl_value(&seek_exact), ctl_value(&seek_words)))
    {
        ctl_set_text(&seek_told, "There is no such folder.");
        ctl_focus(&seek_folder);
        return;
    }
    form_show(&frm_hits);
    ctl_enable(&hits_stop, 1);
    ctl_redraw(&hits_list);
    told();
}

void on_hits_stop(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    files_stop();
    files_show_state();
}

void on_hit(FORM *f, CONTROL *c)
{
    HIT *h = (HIT *)table_tag(c, ctl_value(c));
    long at;
    (void)f;
    if (!h)
    {
        return;
    }
    at = h->line;
    if (open_file(h->path) && cur_doc())
    {
        view_goto(cur_doc(), at);
    }
}

void m_hits(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    form_show(&frm_hits);
    ctl_enable(&hits_stop, files_busy());
    told();
}
