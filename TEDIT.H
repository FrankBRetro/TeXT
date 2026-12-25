/* TeXT - a plain text editor for Atari GEM and MultiTOS.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * TEDIT.H - what the source files share.
 *
 * TeXT is a SpIDE project: windows, dialogs, the file selector and the
 * message loop are SpIDE's form library (FORM.H, DOC.H). Every open file is
 * one of its documents, with an EDIT in f->data. */
#ifndef TEDIT_H
#define TEDIT_H

#include "FORMS.H"

/* line endings */
enum { EOL_CRLF, EOL_LF, EOL_CR };

/* one change, so that it can be taken back: `added` letters at `pos` took
 * the place of the `cut` letters kept in `text` */
typedef struct CHANGE
{
    struct CHANGE *next;            /* the one before it */
    long pos, added, cut;
    long group;                     /* changes with one number go together */
    long before;                    /* where the cursor was */
    char text[1];
} CHANGE;

typedef struct EDIT
{
    /* the text, lines ended by \n, with a gap where it was changed last:
     * buf[0..gap) and buf[gap + hole..len + hole) */
    char *buf;
    long  len, gap, hole;

    /* where each row on the screen starts. This has a gap too: rows below it
     * count from the end of the text, so typing leaves them as they are */
    long *row;
    long  nrow, rgap, rhole;

    long  width;                    /* the rows were made for this width; 0: no wrapping */
    long  widest;                   /* the widest row, in pixels */
    int   ready;                    /* the rows are there, for the font in use */

    long  cur, mark;                /* the cursor; where the selection starts, or -1 */
    long  want;                     /* the column up and down try to keep, or -1 */

    long  nline;                    /* lines in the file */
    long  known, knownline;         /* a place whose line number is known */

    CHANGE *undo, *redo;
    long  kept;                     /* bytes in both */
    long  group;
    int   typing;                   /* what the last change was: T_... */

    int   eol, mixed;               /* line endings; there were others too */
    int   wrap;
    int   zeros;                    /* has 0 bytes: probably not a text */
    long  id;                       /* different for every document there ever was */
} EDIT;

#define ED(f) ((EDIT *)(f)->data)

enum { T_NONE, T_TYPE, T_ERASE };

/* ---- LOW.S ---- */
char *skip_text(const char *p, const char *end, int last);      /* to the first letter that is not above last, or end */

/* ---- BUFFER.C: the text ---- */
int   buf_init(EDIT *e);
void  buf_free(EDIT *e);
int   buf_room(EDIT *e, long n);                        /* makes sure that n more letters fit */
int   buf_at(EDIT *e, long i);                          /* a letter, 0-255; -1 outside the text */
void  buf_get(EDIT *e, long pos, long n, char *to);
int   buf_replace(EDIT *e, long pos, long cut, const char *s, long n);  /* no undo, no rows */
void  buf_adopt(EDIT *e, char *b, long len, long size, long lines);      /* a whole new text; b belongs to it now */
long  buf_line(EDIT *e, long pos);                      /* the number of its line, from 1 */
long  buf_goto(EDIT *e, long line);                     /* where a line starts */
long  buf_start(EDIT *e, long pos);                     /* start and end of the line at pos */
long  buf_end(EDIT *e, long pos);
int   undo_note(EDIT *e, long pos, long cut, long added, int kind);     /* before buf_replace */
void  undo_forget(CHANGE **c, EDIT *e);
long  buf_clean(char *b, long n, int *eol, int *mixed, int *zeros, long *lines);        /* all line ends to \n */

/* ---- LAYOUT.C: rows ---- */
int   rows_make(EDIT *e, long width);                   /* all of them; 0: no memory */
long  rows_start(EDIT *e, long r);
long  rows_end(EDIT *e, long r);                        /* without the line end */
long  rows_of(EDIT *e, long pos);
int   rows_change(EDIT *e, long pos, long cut, const char *s, long n, long *first, long *last);
long  rows_x(EDIT *e, long r, long pos);                /* pixels from the left edge */
long  rows_hit(EDIT *e, long r, long x);

/* ---- FONT.C ---- */
#define MAXFONT 200
typedef struct
{
    short id, outline;
    char  name[34];
} FONTINFO;
extern FONTINFO fonts[];
extern int  nfont;
/* a font at one size, on the screen or the printer */
typedef struct
{
    int   h;                        /* the VDI workstation */
    int   id, size, outline;
    int   up;                       /* pixels above the base line */
    int   high;                     /* the height of a row */
    int   fixed;                    /* all letters are that wide; 0: they differ */
    short w[256];
} FACE;
extern FACE face;                   /* the one in the windows */
#define font_h     face.high
#define font_w     face.w
#define font_fixed face.fixed
extern int  tab_size;
void  font_start(void);
void  font_stop(void);
void  font_list(void);                                  /* loads GDOS's fonts, once */
int   font_use(FACE *t, int id, int size);              /* t->h is set already */
int   font_load(int h);                                 /* for a workstation: how many more there are */
int   font_xgdos(void);
void  font_begin(const GRECT *clip);
void  font_draw(const FACE *t, int x, int y, const char *s, int n);     /* no tabs; y: the top */
void  font_end(void);
void  font_dialog(FORM *f, CONTROL *c);
/* a VDI call with room for all that SpeedoGDOS answers */
extern short big_in[], big_pin[], big_out[], big_pout[], big_ctl[];
void  big_vdi(int h, int op, int sub, int npts, int nin);
long  cookie(long id);                                  /* 1 if it is there */

/* ---- VIEW.C: a document's window ---- */
FORM *cur_doc(void);                                    /* the one that menus and dialogs work on */
int   is_doc(FORM *f, long id);
void  view_layout(FORM *f);                             /* rows, if they are not there */
void  view_again(void);                                 /* the font or tabs changed: all windows */
int   view_change(FORM *f, long pos, long cut, const char *s, long n, int kind);
void  view_select(FORM *f, long mark, long cur);        /* mark -1: just the cursor */
int   view_selected(FORM *f, long *a, long *b);
void  view_goto(FORM *f, long line);
void  view_fresh(FORM *f);                              /* rows, cursor and window, after a change behind its back */
void  view_undo(FORM *f, int redo);
void  view_wrap(FORM *f, int on);
void  view_eol(FORM *f, int eol);
void  view_insert(FORM *f, const char *s, long n);
int   view_store(FORM *f, const char *path);            /* writes it; 0: not possible */
void  view_clean(FORM *f, const char *path);            /* it is saved now, under that name */
int   doc_event(int what, FORM *f, void *p);

/* ---- TEXT.C ---- */
extern int  new_wrap, new_eol, auto_indent, soft_tabs;
extern const char *const eol_name[];
void  status_soon(void);
void  menus(void);
void  ticks(void);                                      /* sets how often we want to be called */
void  whole_path(char *to, const char *p);              /* to: 140 letters */
int   open_file(const char *path);                      /* 1: it is open, in front */
void  save_as(FORM *f);
void  suggest(CONTROL *c);                             /* what is typed first replaces what is in this field */
void  say(const char *fmt, const char *what);           /* what: a name, shortened if need be */

/* the menu's routines that others call too: they work on cur_doc() */
void  m_new(FORM *f, CONTROL *c);
void  m_close(FORM *f, CONTROL *c);
void  m_undo(FORM *f, CONTROL *c);
void  m_redo(FORM *f, CONTROL *c);
void  m_cut(FORM *f, CONTROL *c);
void  m_copy(FORM *f, CONTROL *c);
void  m_paste(FORM *f, CONTROL *c);
void  m_open(FORM *f, CONTROL *c);
void  m_save(FORM *f, CONTROL *c);
void  m_find(FORM *f, CONTROL *c);
void  m_files(FORM *f, CONTROL *c);
void  m_wrap(FORM *f, CONTROL *c);
void  m_all(FORM *f, CONTROL *c);

/* ---- SEARCH.C ---- */
typedef struct
{
    char text[64];
    int  len, exact, words;
} NEEDLE;
void  needle_set(NEEDLE *n, const char *text, int exact, int words);
int   needle_in(const NEEDLE *n, const char *s, long len, long from);   /* where, or -1 */
long  find_from(EDIT *e, const NEEDLE *n, long from, int back);         /* where, or -1 */
int   search_next(FORM *f, const NEEDLE *n, int back);  /* selects it; goes round. 2: it did */
long  replace_all(FORM *f, const NEEDLE *n, const char *with);          /* how many; -1: no memory */
extern NEEDLE last_find;
int   word_char(int c);
int   part_of(char *to, int max, const char **from);    /* the next word of a line, or "what is in quotes" */

/* ---- FILES.C: search in files ---- */
int   files_busy(void);
int   files_start(const char *text, const char *folder, const char *mask, int below, int exact, int words);
void  files_step(void);
void  files_stop(void);
long  files_found(void);
long  files_read(void);                                 /* how many files were looked at */
char *files_report(void);                               /* a line for each; free() it */
extern void (*files_done)(void);

/* ---- CLIP.C ---- */
int   text_to_clip(EDIT *e, long a, long b);
char *text_from_clip(long *n);

/* ---- PRINT.C ---- */
int   print_start(FORM *f);                             /* 1 begun, 0 no printer, -1 no memory, -2 busy */
int   print_busy(void);
void  print_step(void);                                 /* one page */

/* ---- REXX.C ---- */
void  rexx_start(void);

#endif
