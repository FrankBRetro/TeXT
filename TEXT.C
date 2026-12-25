/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * TEXT.C - the program: starting, the menus, the preferences, the line that
 * says where the cursor is, and what other programs ask for. */
#include "TEDIT.H"
#include <contact.h>
#include <formlow.h>
#include <easy.h>
#include <folder.h>
#include <toolbar.h>
#include <tos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char *_argv[];                   /* from the start-up code */
void files_show_state(void);            /* FILES.C */

const char *const eol_name[] = { "CR/LF", "LF", "CR" };
int new_wrap = 1, new_eol = EOL_CRLF, auto_indent = 1, soft_tabs;

void say(const char *fmt, const char *what)
{
    char t[200], w[44];
    if (strlen(what) > 40)
    {
        sprintf(w, "...%s", what + strlen(what) - 37);
    }
    else
    {
        strcpy(w, what);
    }
    sprintf(t, fmt, w);
    app_say(t);
}

static CONTROL *fresh;

void suggest(CONTROL *c)
{
    ctl_focus(c);
    fresh = c;
}

void on_first_key(FORM *f, CONTROL *c)
{
    int a = f->keycode & 255;
    c = fresh;
    if (!c || c->form != f)
    {
        return;
    }
    fresh = NULL;
    if (a >= ' ' && a != 127 && f->edit == c->ob && f->idx == strlen(ctl_text(c)))
    {
        ctl_set_text(c, "");
    }
}

/* ---- now and then ----
 * Without something to do TeXT sleeps in evnt_multi and takes no time from
 * other programs. The timer only runs while a search or a print goes on, or
 * the status line is out of date. */

static int   due;                       /* the status line */
static char *asked;                     /* files another program wants to be opened */

void ticks(void)
{
    hook_ms = files_busy() || print_busy() || asked ? 10 : due ? 120 : 0;
}

void status_soon(void)
{
    due = 1;
    ticks();
}

static void status(void)
{
    FORM *f;
    char t[120], b[60];
    due = 0;
    for (f = doc_next(NULL); f; f = doc_next(f))
    {
        EDIT *e = ED(f);
        CONTROL *c = form_control(f, "status");
        long a, z;
        if (!e || !f->win || f->iconified || !c)
        {
            continue;
        }
        if (view_selected(f, &a, &z))
        {
            sprintf(b, "%ld selected", z - a);
        }
        else
        {
            sprintf(b, "Column %ld", e->cur - buf_start(e, e->cur) + 1);
        }
        sprintf(t, "Line %ld of %ld   %s   %s%s%s%s", buf_line(e, e->cur), e->nline, b, eol_name[e->eol],
                e->mixed ? " (mixed)" : "", e->wrap ? "   Wrap" : "", print_busy() ? "   Printing" : "");
        if (strcmp(t, ctl_text(c)))
        {
            ctl_set_text(c, t);
        }
    }
}

static void open_list(const char *p);

static void on_tick(void)
{
    if (asked && !form_waiting())
    {
        char *p = asked;
        asked = NULL;
        open_list(p);
        free(p);
    }
    if (files_busy())
    {
        files_step();
        files_show_state();
    }
    if (print_busy())
    {
        print_step();
    }
    if (due)
    {
        status();
    }
    ticks();
}

/* ---- the menus ---- */

void menus(void)
{
    FORM *f = cur_doc();
    EDIT *e = f ? ED(f) : NULL;
    CONTROL *c;
    int on = e != NULL, eol = on ? e->eol : -1;
    static MENUITEM *const need[] =
    {
        &menu_m_save, &menu_m_save_as, &menu_m_print, &menu_m_close, &menu_m_undo, &menu_m_redo, &menu_m_cut,
        &menu_m_copy, &menu_m_paste, &menu_m_all, &menu_m_next, &menu_m_prev, &menu_m_goto, &menu_m_wrap,
        &menu_m_crlf, &menu_m_lf, &menu_m_cr, NULL
    };
    int i;
    for (i = 0; need[i]; i++)
    {
        menu_enable(need[i], on);
    }
    for (f = doc_next(NULL); f; f = doc_next(f))
    {
        if (ED(f))
        {
            c = form_control(f, "bar");
            if (toolbar_down(c, 7) != ED(f)->wrap)
            {
                toolbar_press(c, 7, ED(f)->wrap);
            }
        }
    }
    menu_check(&menu_m_wrap, on && e->wrap);
    menu_check(&menu_m_crlf, eol == EOL_CRLF);
    menu_check(&menu_m_lf, eol == EOL_LF);
    menu_check(&menu_m_cr, eol == EOL_CR);
}

/* a whole path, so that a file is not opened twice under two names */
void whole_path(char *to, const char *p)
{
    char dir[130];
    if (p[0] && p[1] == ':')
    {
        sprintf(to, "%.126s", p);
        return;
    }
    dir[0] = 'A' + Dgetdrv();
    dir[1] = ':';
    dir[2] = 0;
    if (*p != '\\')
    {
        Dgetpath(dir + 2, 0);
        if (dir[strlen(dir) - 1] != '\\')
        {
            strcat(dir, "\\");
        }
    }
    sprintf(to, "%.126s", dir);
    strncat(to, p, 126 - strlen(to));
}

int open_file(const char *path)
{
    char p[140];
    FORM *f;
    whole_path(p, path);
    f = doc_open(NULL, p);
    if (!f)
    {
        return 0;
    }
    menus();
    status_soon();
    return 1;
}

static void opened(const char *p)
{
    if (p && open_file(p) && cur_doc() && ED(cur_doc())->zeros)
    {
        app_say("This file has zero bytes in it: it is probably not a text. Saving it could damage it.");
    }
}

void m_new(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    doc_new(NULL);
    menus();
    status_soon();
}

/* where file selectors start: the folder of the text in front */
static void folder_of(FORM *f, char *p, int name)
{
    *p = 0;
    if (f && *doc_path(f))
    {
        strcpy(p, doc_path(f));
        if (!name)
        {
            char *q = strrchr(p, '\\');
            if (q)
            {
                q[1] = 0;
            }
        }
    }
}

void m_open(FORM *f, CONTROL *c)
{
    char p[140];
    (void)f;
    (void)c;
    folder_of(cur_doc(), p, 0);
    file_ask(p, "Open", "*.*", opened);
}

static FORM *target;                    /* the text that is waiting for a name */
static long target_id;

static void named(const char *p)
{
    FORM *f = target;
    char t[90], q[140];
    if (!p || !is_doc(f, target_id))    /* it may have been closed meanwhile */
    {
        return;
    }
    strcpy(q, p);
    if (stricmp(q, doc_path(f)) && file_exists(q))
    {
        sprintf(t, "[2][%.30s|exists already. Replace it?][Replace|Cancel]", file_name(q));
        if (app_alert(2, t) == 2)
        {
            return;
        }
    }
    if (!view_store(f, q))
    {
        say("%s can't be written.", file_name(q));
        return;
    }
    view_clean(f, q);
}

void save_as(FORM *f)
{
    char p[140];
    folder_of(f, p, 1);
    target = f;
    target_id = ED(f)->id;
    file_ask(p, "Save as", "*.*", named);
}

void m_save(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f && !*doc_path(f))
    {
        save_as(f);
    }
    else if (f)
    {
        doc_save(f);
    }
}

void m_save_as(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f)
    {
        save_as(f);
    }
}

void m_close(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f)
    {
        doc_event(DOC_CLOSE, f, NULL);
    }
}

void m_print(FORM *f, CONTROL *c)
{
    static const char *const why[] = { "There is no printer. Printing needs XGDOS or another GDOS with a printer driver.",
                                       "There is not enough memory to print.", "Another text is being printed." };
    int r;
    (void)c;
    f = cur_doc();
    if (f && (r = print_start(f)) < 1)
    {
        app_say(why[-r]);
    }
}

void m_undo(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f)
    {
        view_undo(f, 0);
    }
}

void m_redo(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f)
    {
        view_undo(f, 1);
    }
}

void m_copy(FORM *f, CONTROL *c)
{
    long a, b;
    (void)c;
    f = cur_doc();
    if (f && view_selected(f, &a, &b))
    {
        text_to_clip(ED(f), a, b);
    }
}

void m_cut(FORM *f, CONTROL *c)
{
    long a, b;
    (void)c;
    f = cur_doc();
    if (f && view_selected(f, &a, &b) && text_to_clip(ED(f), a, b))
    {
        view_change(f, a, b - a, NULL, 0, T_NONE);
    }
}

void m_paste(FORM *f, CONTROL *c)
{
    char *t;
    long n, a, b;
    (void)c;
    f = cur_doc();
    if (f && (t = text_from_clip(&n)) != NULL)
    {
        view_selected(f, &a, &b);
        view_change(f, a, b - a, t, n, T_NONE);
        free(t);
    }
}

/* one from FContact, where the cursor is */
void m_address(FORM *f, CONTROL *c)
{
    char *t;
    long a, b;
    (void)c;
    f = cur_doc();
    if (f && (t = contact_address()) != NULL)
    {
        view_selected(f, &a, &b);
        view_change(f, a, b - a, t, strlen(t), T_NONE);
        free(t);
    }
}

void m_all(FORM *f, CONTROL *c)
{
    long x, y, a, b;
    int w, h;
    (void)c;
    f = cur_doc();
    if (f)
    {
        EDIT *e = ED(f);
        view_layout(f);
        doc_area(f, &x, &y, &w, &h);    /* the window stays where it is */
        view_selected(f, &a, &b);
        e->mark = 0;
        e->cur = e->len;
        e->typing = T_NONE;
        form_redraw(f);
        status_soon();
    }
}

void m_wrap(FORM *f, CONTROL *c)
{
    (void)c;
    f = cur_doc();
    if (f)
    {
        view_wrap(f, !ED(f)->wrap);
    }
}

void m_crlf(FORM *f, CONTROL *c)
{
    (void)c;
    if ((f = cur_doc()) != NULL)
    {
        view_eol(f, EOL_CRLF);
    }
}

void m_lf(FORM *f, CONTROL *c)
{
    (void)c;
    if ((f = cur_doc()) != NULL)
    {
        view_eol(f, EOL_LF);
    }
}

void m_cr(FORM *f, CONTROL *c)
{
    (void)c;
    if ((f = cur_doc()) != NULL)
    {
        view_eol(f, EOL_CR);
    }
}

void m_goto(FORM *f, CONTROL *c)
{
    char t[14];
    (void)c;
    f = cur_doc();
    if (f)
    {
        sprintf(t, "%ld", buf_line(ED(f), ED(f)->cur));
        ctl_set_text(&goto_line, t);
        suggest(&goto_line);
        form_show(&frm_goto);
    }
}

void on_goto(FORM *f, CONTROL *c)
{
    FORM *d = cur_doc();
    long n = atol(ctl_text(&goto_line));
    (void)c;
    if (d && n > 0)
    {
        form_close(f);
        view_goto(d, n);
    }
}

/* ---- preferences ---- */

static int tab_ok(int n)
{
    return n >= 1 && n <= 16 ? n : 8;
}

static int new_bar = 1;

/* new windows are copies of frm_main: they have the toolbar, or the status
 * line moves up to where it was */
static void bar_place(void)
{
    if (new_bar)
    {
        main_bar.flags &= ~CF_HIDDEN;
        main_bar.h = 24;
        main_status.y = 28;
    }
    else
    {
        main_bar.flags |= CF_HIDDEN;
        main_bar.h = 16;
        main_status.y = 4;
    }
}

static void prefs_read(void)
{
    new_wrap = setting_number("wrap", 1) != 0;
    new_eol = setting_number("eol", EOL_CRLF);
    if (new_eol < 0 || new_eol > EOL_CR)
    {
        new_eol = EOL_CRLF;
    }
    tab_size = tab_ok(setting_number("tab", 8));
    soft_tabs = setting_number("softtabs", 0) != 0;
    auto_indent = setting_number("indent", 1) != 0;
    new_bar = setting_number("toolbar", 1) != 0;
    bar_place();
}

void m_prefs(FORM *f, CONTROL *c)
{
    char t[8];
    (void)f;
    (void)c;
    if (!frm_prefs.win)
    {
        ctl_set(&prefs_wrap, new_wrap);
        ctl_set(new_eol == EOL_LF ? &prefs_lf : new_eol == EOL_CR ? &prefs_cr : &prefs_crlf, 1);
        sprintf(t, "%d", tab_size);
        ctl_set_edit(&prefs_tab, t);
        ctl_set(&prefs_soft, soft_tabs);
        ctl_set(&prefs_indent, auto_indent);
        ctl_set(&prefs_bar, new_bar);
    }
    form_show(&frm_prefs);
}

void on_prefs(FORM *f, CONTROL *c)
{
    int tab = atoi(ctl_text(&prefs_tab));
    (void)c;
    if (tab < 1 || tab > 16)
    {
        app_say("A tab is 1 to 16 spaces wide.");
        return;
    }
    new_wrap = ctl_value(&prefs_wrap) != 0;
    new_eol = ctl_value(&prefs_lf) ? EOL_LF : ctl_value(&prefs_cr) ? EOL_CR : EOL_CRLF;
    soft_tabs = ctl_value(&prefs_soft) != 0;
    auto_indent = ctl_value(&prefs_indent) != 0;
    new_bar = ctl_value(&prefs_bar) != 0;
    bar_place();
    set_setting_number("wrap", new_wrap);
    set_setting_number("eol", new_eol);
    set_setting_number("tab", tab);
    set_setting_number("softtabs", soft_tabs);
    set_setting_number("indent", auto_indent);
    set_setting_number("toolbar", new_bar);
    form_close(f);
    if (tab != tab_size)
    {
        tab_size = tab;
        view_again();
    }
}

/* ---- the desktop: files dropped on our icon or windows ----
 * The AV/VA protocol, as in EdWord: Thing, Jinnee, Gemini, MagiC's desktop
 * and others send VA_START and VA_DRAGACCWIND. */

enum { AV_PROTOKOLL = 0x4700, VA_START = 0x4711, VA_DRAGACCWIND = 0x4725, AV_EXIT = 0x4736, AV_STARTED = 0x4738 };
static int av_server = -1;
static int (*next_first)(short *msg);
static void (*next_end)(void);

static void av_send(int to, short *m)
{
    m[1] = aes_info(2);
    m[2] = 0;
    appl_write(to, 16, m);
}

static void av_start(void)
{
    static const char *const servers[] = { "AVSERVER", "THING   ", "JINNEE  ", "GEMINI  ", "MAGXDESK", "TERADESK", "EASE    ", NULL };
    short m[8];
    char *name;
    int i;
    if (aes_count == 1)
    {
        return;
    }
    for (i = 0; servers[i] && av_server < 0; i++)
    {
        av_server = appl_find(servers[i]);
    }
    if (av_server < 0)
    {
        return;
    }
    name = Mxalloc(10, 0x23);           /* others have to be able to read it */
    if ((long)name == -32)
    {
        name = Malloc(10);
    }
    if ((long)name <= 0)
    {
        return;
    }
    strcpy(name, "TEXT    ");
    memset(m, 0, sizeof m);
    m[0] = AV_PROTOKOLL;
    m[3] = 0x0002 | 0x0004 | 0x0010;    /* VA_START, AV_STARTED, names in quotes */
    m[6] = (long)name >> 16;
    m[7] = (long)name;
    av_send(av_server, m);
}

/* names with spaces between them; 'in quotes' if they have spaces inside */
static void open_list(const char *p)
{
    char t[140];
    while (*p)
    {
        int n = 0, quoted;
        while (*p == ' ')
        {
            p++;
        }
        quoted = *p == '\'';
        p += quoted;
        while (*p && (quoted || *p != ' '))
        {
            if (quoted && *p == '\'')
            {
                p++;
                if (*p != '\'')
                {
                    break;
                }
            }
            if (n < 126)
            {
                t[n++] = *p;
            }
            p++;
        }
        t[n] = 0;
        if (n)
        {
            opened(t);
        }
    }
}

static int message(short *m)
{
    const char *list;
    short r[8];
    if (next_first && next_first(m))
    {
        return 1;
    }
    if (m[0] != VA_START && m[0] != VA_DRAGACCWIND)
    {
        return 0;
    }
    list = m[0] == VA_START ? *(char **)(m + 3) : *(char **)(m + 6);
    if (list && !asked)                 /* opened from the timer: a dialog may be waiting now */
    {
        asked = strdup(list);
        ticks();
    }
    if (m[0] == VA_START)
    {
        memset(r, 0, sizeof r);
        r[0] = AV_STARTED;
        r[3] = m[3];
        r[4] = m[4];
        av_send(m[1], r);
    }
    return 1;
}

static void the_end(void)
{
    short m[8];
    files_stop();
    while (print_busy())                /* what was begun is finished */
    {
        print_step();
    }
    if (next_end)
    {
        next_end();
    }
    if (av_server >= 0)
    {
        memset(m, 0, sizeof m);
        m[0] = AV_EXIT;
        m[3] = aes_info(2);
        av_send(av_server, m);
    }
    font_stop();
}

/* ---- the start ---- */

/* TEXT.INF is beside the program. The current folder can be another one, if
 * a script or another program has started us. */
static void settings_here(void)
{
    static char cmd[256], tail[256];
    char dir[130], *q;
    void *a[2];
    int drive = Dgetdrv();
    a[0] = cmd;
    a[1] = tail;
    dir[0] = 0;
    Dgetpath(dir, 0);
    aes_call(120, NULL, 0, a, 2, NULL, 0);          /* shel_read */
    q = strrchr(cmd, '\\');
    if (cmd[0] && cmd[1] == ':' && q && Fattrib(cmd, 0, 0) >= 0)
    {
        *q = 0;
        Dsetdrv((cmd[0] & 0xdf) - 'A');
        Dsetpath(cmd[2] ? cmd + 2 : "\\");
        prefs_read();                               /* this finds the file, once and for all */
        Dsetdrv(drive);
        Dsetpath(*dir ? dir : "\\");
    }
    else
    {
        prefs_read();
    }
}

void text_start(void)
{
    int i, n = 0;
    doc_hook = doc_event;
    settings_here();
    font_start();
    hook_timer = on_tick;
    rexx_start();                       /* it wants to be the first to see messages, and it is */
    next_first = hook_first;
    hook_first = message;
    next_end = hook_end;
    hook_end = the_end;
    av_start();
    for (i = 1; _argv[i]; i++)
    {
        n += open_file(_argv[i]);
    }
    if (!n)
    {
        doc_new(NULL);
    }
    menus();
    status_soon();
}

/* Click of main_bar (toolbar): when a button is pressed
   f: the form it belongs to
   c: the toolbar, here &main_bar
   ctl_value(c) is the button, from 0; toolbar_choice(c) the entry of its menu */
void main_bar_click(FORM *f, CONTROL *c)
{
    switch (ctl_value(c))
    {
        case 0:
            m_new(NULL, NULL);
            break;
        case 1:
            m_open(NULL, NULL);
            break;
        case 2:
            m_save(NULL, NULL);
            break;
        case 4:
            m_find(NULL, NULL);
            break;
        case 5:
            m_files(NULL, NULL);
            break;
        case 7:
            m_wrap(NULL, NULL);
            break;
    }
}
