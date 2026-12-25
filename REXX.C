/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * REXX.C - the STREX port, TEXT.1. The names are EdWord's where both have a
 * command. README.md lists them all; those that every program made with the
 * form library has (MENU, KEY, CLICK, FORMS...) are in the library.
 *
 * The answers: 0 it is done, 5 not possible now or not found, 10 it failed,
 * 20 there is no such command. ERROR gives the reason. */
#include "TEDIT.H"
#include <strex.h>
#include <easy.h>
#include <folder.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define WARN 5

static void *held;                      /* the script that waits for a search in files */

int part_of(char *to, int max, const char **from)
{
    const char *p = *from;
    int n = 0, quote = 0;
    while (*p == ' ')
    {
        p++;
    }
    if (!*p)
    {
        *to = 0;
        *from = p;
        return 0;
    }
    if (*p == '"' || *p == '\'')
    {
        quote = *p++;
    }
    while (*p && (quote ? *p != quote : *p != ' '))
    {
        if (n < max - 1)
        {
            to[n++] = *p;
        }
        p++;
    }
    if (quote && *p)
    {
        p++;
    }
    to[n] = 0;
    *from = p;
    return 1;
}

static long warn(const char *why)
{
    strex_fail(why);
    return WARN;
}

static int word(char *a, const char *w)         /* the first word, in any case */
{
    int n = strlen(w);
    while (n && toupper((unsigned char)*a) == *w)
    {
        a++;
        w++;
        n--;
    }
    return !n && (!*a || *a == ' ');
}

/* "in quotes": what is inside; otherwise all of it */
static char *plain(char *a)
{
    int n = strlen(a);
    if (n > 1 && (*a == '"' || *a == '\'') && a[n - 1] == *a)
    {
        a[n - 1] = 0;
        a++;
    }
    return a;
}

static int onoff(char *a, int now)      /* ON, OFF, or nothing: the other one; -1: neither */
{
    return !*a ? !now : word(a, "ON") ? 1 : word(a, "OFF") ? 0 : -1;
}

static int dirty(FORM *f)
{
    return f->title[0] == '*';
}

/* the changes are given up: closing does not ask then */
static void give_up(FORM *f)
{
    if (dirty(f))
    {
        view_clean(f, *doc_path(f) ? doc_path(f) : "X");
    }
}

static long piece(EDIT *e, long a, long b)      /* a part of the text is the result */
{
    char *t = malloc(b - a + 1);
    if (!t)
    {
        return strex_fail("There is not enough memory.");
    }
    buf_get(e, a, b - a, t);
    t[b - a] = 0;
    strex_result(t);
    free(t);
    return 0;
}

static long number(long n)
{
    char t[14];
    sprintf(t, "%ld", n);
    strex_result(t);
    return 0;
}

static void do_close(char *a)
{
    (void)a;
    m_close(NULL, NULL);
}

static void do_quit(char *a)
{
    (void)a;
    app_quit();
}

static void found(void)
{
    char t[14];
    if (held)
    {
        void *h = held;
        held = NULL;
        sprintf(t, "%ld", files_found());
        strex_answer(h, 0, t);
    }
}

/* FINDTEXT and the like: what the words CASE and WORDS were set to */
static int exact, words;

static long search(FORM *f, int back)
{
    return !last_find.len ? warn("There is nothing to search for yet.") :
           search_next(f, &last_find, back) ? 0 : warn("It is not in this text.");
}

/* REPLACEALL /old/new/ with any sign in the place of / */
static long replace(FORM *f, char *a)
{
    char sign = *a, *b, *c;
    long n;
    b = sign ? strchr(a + 1, sign) : NULL;
    c = b ? strchr(b + 1, sign) : NULL;
    if (!c || b == a + 1)
    {
        return strex_fail("REPLACEALL /old/new/ is expected.");
    }
    *b = *c = 0;
    if (strlen(a + 1) > 63)
    {
        return strex_fail("The text is too long.");
    }
    needle_set(&last_find, a + 1, exact, words);
    n = replace_all(f, &last_find, b + 1);
    return n < 0 ? strex_fail("There is not enough memory.") : number(n);
}

static long insert(FORM *f, char *a)
{
    int eol, mixed, zeros;
    long lines;
    long n;
    a = plain(a);
    n = buf_clean(a, strlen(a), &eol, &mixed, &zeros, &lines);
    if (n)
    {
        long p, q;
        view_selected(f, &p, &q);
        if (!buf_room(ED(f), n))
        {
            return strex_fail("There is not enough memory.");
        }
        view_change(f, p, q - p, a, n, T_NONE);
    }
    return 0;
}

static long search_files(char *a)
{
    char text[64], folder[130], mask[64], opt[12];
    const char *p = a;
    int below = 0;
    if (files_busy() || held)
    {
        return warn("Another search is going on.");
    }
    if (!part_of(text, sizeof text, &p) || !part_of(folder, sizeof folder, &p))
    {
        return strex_fail("FINDFILES text folder [files] [BELOW] is expected.");
    }
    part_of(mask, sizeof mask, &p);
    part_of(opt, sizeof opt, &p);
    if (word(mask, "BELOW") || word(opt, "BELOW"))
    {
        below = 1;
        if (word(mask, "BELOW"))
        {
            strcpy(mask, opt);
        }
    }
    if (!files_start(text, folder, mask, below, exact, words))
    {
        return strex_fail("There is no such folder.");
    }
    held = strex_hold();
    files_done = found;
    return held ? STREX_HELD : 0;
}

static long with_text(char *cmd, char *a, FORM *f)
{
    EDIT *e = ED(f);
    long p, q, n;
    int i;
    char t[60];
    static const struct
    {
        const char *name;
        HANDLER run;
    } simple[] =
    {
        { "CUT", m_cut }, { "COPY", m_copy }, { "PASTE", m_paste }, { "UNDO", m_undo },
        { "REDO", m_redo }, { "SELECTALL", m_all }, { NULL, NULL }
    };
    view_layout(f);
    for (i = 0; simple[i].name; i++)
    {
        if (!strcmp(cmd, simple[i].name))
        {
            simple[i].run(NULL, NULL);
            return 0;
        }
    }
    if (!strcmp(cmd, "FILENAME"))
    {
        strex_result(doc_path(f));
        return 0;
    }
    if (!strcmp(cmd, "MODIFIED"))
    {
        return number(dirty(f));
    }
    if (!strcmp(cmd, "SAVE") || !strcmp(cmd, "SAVEAS"))
    {
        char path[140], name[128];
        const char *w = a;
        if (cmd[4])
        {
            if (!part_of(name, sizeof name, &w))
            {
                return strex_fail("A name is expected.");
            }
            whole_path(path, name);
            file_name_fit(path);        /* an 8.3 name if the drive has no others */
        }
        else
        {
            strcpy(path, doc_path(f));
            if (!*path)
            {
                return warn("The text has no name yet: use SAVEAS.");
            }
        }
        if (!view_store(f, path))
        {
            return strex_fail("The file can't be written.");
        }
        view_clean(f, path);
        return 0;
    }
    if (!strcmp(cmd, "CLOSE"))
    {
        if (word(a, "FORCE"))
        {
            give_up(f);
        }
        if (dirty(f))
        {
            strex_later(do_close, "");  /* it asks */
        }
        else
        {
            m_close(NULL, NULL);
        }
        return 0;
    }
    if (!strcmp(cmd, "PRINT"))
    {
        i = print_start(f);
        return i == 1 ? 0 : i == -2 ? warn("Another text is being printed.") : strex_fail(i ? "There is not enough memory." : "There is no printer.");
    }
    if (!strcmp(cmd, "TEXT"))
    {
        return insert(f, a);
    }
    if (!strcmp(cmd, "NEWLINE"))
    {
        view_selected(f, &p, &q);
        view_change(f, p, q - p, "\n", 1, T_NONE);
        return 0;
    }
    if (!strcmp(cmd, "ERASE"))
    {
        if (view_selected(f, &p, &q))
        {
            view_change(f, p, q - p, NULL, 0, T_NONE);
        }
        return 0;
    }
    if (!strcmp(cmd, "FINDTEXT"))
    {
        a = plain(a);
        if (!*a || strlen(a) > 63)
        {
            return strex_fail("The text is missing, or too long.");
        }
        needle_set(&last_find, a, exact, words);
        return search(f, 0);
    }
    if (!strcmp(cmd, "FINDNEXT"))
    {
        return search(f, 0);
    }
    if (!strcmp(cmd, "FINDPREV"))
    {
        return search(f, 1);
    }
    if (!strcmp(cmd, "REPLACEALL"))
    {
        return replace(f, a);
    }
    if (!strcmp(cmd, "CURSOR"))
    {
        e->want = -1;
        if (!*a)                        /* where is it? */
        {
            sprintf(t, "%ld %ld", buf_line(e, e->cur), e->cur - buf_start(e, e->cur) + 1);
            strex_result(t);
            return 0;
        }
        p = word(a, "START") ? 0 : word(a, "END") ? e->len : word(a, "LINESTART") ? buf_start(e, e->cur) :
            word(a, "LINEEND") ? buf_end(e, e->cur) : -1;
        if (p < 0)
        {
            return strex_fail("START, END, LINESTART or LINEEND is expected.");
        }
        view_select(f, -1, p);
        return 0;
    }
    if (!strcmp(cmd, "GOTOLINE"))
    {
        n = atol(a);
        if (n < 1 || n > e->nline)
        {
            return warn("There is no such line.");
        }
        view_select(f, -1, buf_goto(e, n));
        return 0;
    }
    if (!strcmp(cmd, "LINES"))
    {
        return number(e->nline);
    }
    if (!strcmp(cmd, "LINE"))
    {
        n = *a ? atol(a) : buf_line(e, e->cur);
        if (n < 1 || n > e->nline)
        {
            return warn("There is no such line.");
        }
        p = buf_goto(e, n);
        return piece(e, p, buf_end(e, p));
    }
    if (!strcmp(cmd, "SELECTION"))
    {
        view_selected(f, &p, &q);
        return piece(e, p, q);
    }
    if (!strcmp(cmd, "GETTEXT"))
    {
        return piece(e, 0, e->len);
    }
    if (!strcmp(cmd, "EOL"))
    {
        static const char *const names[] = { "CRLF", "LF", "CR" };
        if (!*a)
        {
            strex_result(names[e->eol]);
            return 0;
        }
        for (i = 0; i < 3 && !word(a, names[i]); i++)
        {
        }
        if (i == 3)
        {
            return strex_fail("CRLF, LF or CR is expected.");
        }
        view_eol(f, i);
        return 0;
    }
    if (!strcmp(cmd, "WRAP"))
    {
        i = onoff(a, e->wrap);
        if (i < 0)
        {
            return strex_fail("ON or OFF is expected.");
        }
        view_wrap(f, i);
        return 0;
    }
    if (!strcmp(cmd, "ACTIVATE"))
    {
        form_front(f);
        return 0;
    }
    return STREX_UNKNOWN;
}

/* FONT name [points]: the start of a name is enough; SYSTEM is the system's */
static long font(char *a)
{
    char name[40], size[8], t[60];
    const char *p = a;
    int i, k, n = face.size;
    if (!part_of(name, sizeof name, &p))
    {
        for (i = 0; i < nfont && fonts[i].id != face.id; i++)
        {
        }
        sprintf(t, "\"%s\" %d", i < nfont ? fonts[i].name : "System font", face.size);
        strex_result(t);
        return 0;
    }
    if (part_of(size, sizeof size, &p))
    {
        n = atoi(size);
        if (n < 4 || n > 99)
        {
            return strex_fail("The size is 4 to 99 points.");
        }
    }
    font_list();
    k = strlen(name);
    for (i = 0; i < nfont; i++)
    {
        int j;
        for (j = 0; j < k && toupper((unsigned char)name[j]) == toupper((unsigned char)fonts[i].name[j]); j++)
        {
        }
        if (j == k)
        {
            font_use(&face, fonts[i].id, n);
            set_setting_number("font", face.id);
            set_setting_number("size", face.size);
            view_again();
            return 0;
        }
    }
    return warn("There is no such font.");
}

static long command(char *cmd, char *a)
{
    FORM *f, *d;
    char t[140];
    const char *p = a;
    static const char *const calm[] = { "VERSION", "ERROR", "FORMS", "CONTROLS", "GET", "SET", "CLICK", "KEY", "TYPE", "MENU", NULL };
    int i;
    if (!strcmp(cmd, "VERSION"))
    {
        strex_result("TeXT " APP_VERSION);
        return 0;
    }
    for (i = 0; calm[i]; i++)
    {
        if (!strcmp(cmd, calm[i]))
        {
            return STREX_UNKNOWN;       /* the library's */
        }
    }
    if (form_waiting())
    {
        return warn("A dialog is waiting for an answer.");
    }
    if (!strcmp(cmd, "NEW"))
    {
        m_new(NULL, NULL);
        return 0;
    }
    if (!strcmp(cmd, "OPEN"))
    {
        if (!part_of(t, 128, &p))
        {
            return strex_fail("A name is expected.");
        }
        if (!file_exists(t))
        {
            return strex_fail("There is no such file.");
        }
        return open_file(t) ? 0 : strex_fail("The file can't be opened.");
    }
    if (!strcmp(cmd, "TEXTS"))          /* the open ones, a line for each */
    {
        char b[1000];
        b[0] = 0;
        for (f = doc_next(NULL); f; f = doc_next(f))
        {
            if (strlen(b) < 850)
            {
                sprintf(b + strlen(b), "%s%s", *b ? "\n" : "", *doc_path(f) ? doc_path(f) : "Untitled");
            }
        }
        strex_result(b);
        return 0;
    }
    if (!strcmp(cmd, "USE"))            /* that text is the one the commands are for */
    {
        part_of(t, 128, &p);
        for (f = doc_next(NULL); f; f = doc_next(f))
        {
            if (!stricmp(doc_path(f), t) || (*doc_path(f) && !stricmp(file_name(doc_path(f)), t)))
            {
                form_front(f);
                return 0;
            }
        }
        return warn("That text is not open.");
    }
    if (!strcmp(cmd, "QUIT"))
    {
        if (word(a, "FORCE"))
        {
            for (d = doc_next(NULL); d; d = doc_next(d))
            {
                give_up(d);
            }
        }
        strex_later(do_quit, "");
        return 0;
    }
    if (!strcmp(cmd, "MATCHCASE") || !strcmp(cmd, "WHOLEWORDS"))
    {
        int *what = *cmd == 'M' ? &exact : &words;
        i = onoff(a, *what);
        if (i < 0)
        {
            return strex_fail("ON or OFF is expected.");
        }
        *what = i;
        return 0;
    }
    if (!strcmp(cmd, "FINDFILES"))
    {
        return search_files(a);
    }
    if (!strcmp(cmd, "FOUND"))
    {
        char *b = files_report();
        if (!b)
        {
            return strex_fail("There is not enough memory.");
        }
        strex_result(b);
        free(b);
        return 0;
    }
    if (!strcmp(cmd, "FONT"))
    {
        return font(a);
    }
    f = cur_doc();
    if (!f)
    {
        return warn("No text is open.");
    }
    return with_text(cmd, a, f);
}

void rexx_start(void)
{
    strex_open("TEXT", command);
}
