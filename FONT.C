/* TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
 *
 * FONT.C - the font the text is shown in: the system's, or one from XGDOS,
 * SpeedoGDOS or any other GDOS.
 *
 * The text has a VDI workstation of its own, so nothing set here gets in
 * the way of the form library's. What EdWord had to learn:
 *  - SpeedoGDOS answers vqt_fontinfo with more words than the manuals say:
 *    big_vdi has room for them.
 *  - outline fonts are drawn a word at a time, stretched to the width that
 *    the letters' advances add up to. v_gtext adds them up in its own way,
 *    and the cursor would stand beside the letters. */
#include "TEDIT.H"
#include <formlow.h>
#include <easy.h>
#include <tos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int  gemtrap(void *pb, int which);          /* the library's own way into GEM */
long gdos_kind(void);                       /* LOW.S */

#define KIND_SPEEDO 0x5F46534DL             /* '_FSM': SpeedoGDOS, FSMGDOS, XGDOS */

short big_in[160], big_pin[32], big_out[600], big_pout[300], big_ctl[16];

FONTINFO fonts[MAXFONT];
FACE  face;
int   nfont, tab_size = 8;
static int fv, loaded, listed, speedo;

void big_vdi(int h, int op, int sub, int npts, int nin)
{
    static void *pb[5];
    pb[0] = big_ctl;
    pb[1] = big_in;
    pb[2] = big_pin;
    pb[3] = big_out;
    pb[4] = big_pout;
    big_ctl[0] = op;
    big_ctl[1] = npts;
    big_ctl[2] = 0;
    big_ctl[3] = nin;
    big_ctl[4] = 0;
    big_ctl[5] = sub;
    big_ctl[6] = h;
    gemtrap(pb, 0x73);
}

static int big1(int h, int op, int v)
{
    big_in[0] = v;
    big_vdi(h, op, 0, 0, 1);
    return big_out[0];
}

/* ---- the cookie jar ---- */

static long wanted;

static long look(void)
{
    const long *jar = COOKIE_JAR;
    if (jar)
    {
        for (; jar[0]; jar += 2)
        {
            if (jar[0] == wanted)
            {
                return 1;
            }
        }
    }
    return 0;
}

long cookie(long id)
{
    wanted = id;
    return Supexec(look);
}

int font_xgdos(void)
{
    return vq_gdos() && cookie(0x58474453L);        /* 'XGDS' */
}

/* ---- the fonts there are ---- */

static void add_font(int index)
{
    FONTINFO *f = &fonts[nfont];
    int i;
    if (nfont == MAXFONT)
    {
        return;
    }
    memset(big_out, 0, 40 * sizeof(short));
    f->id = big1(fv, 130, index);                       /* vqt_name */
    f->outline = speedo && big_out[33];
    for (i = 0; i < 32; i++)
    {
        f->name[i] = big_out[i + 1];
    }
    f->name[32] = 0;
    for (i = 31; i >= 0 && (f->name[i] == ' ' || !f->name[i]); i--)
    {
        f->name[i] = 0;
    }
    for (i = 0; i < nfont; i++)
    {
        if (fonts[i].id == f->id)
        {
            return;
        }
    }
    if (f->id == 1 || !f->name[0])
    {
        strcpy(f->name, f->id == 1 ? "System font" : "(no name)");
    }
    nfont++;
}

int font_load(int h)
{
    static short error;
    int n;
    if (!vq_gdos())
    {
        return 0;
    }
    speedo = gdos_kind() == KIND_SPEEDO;
    if (speedo)
    {
        big1(h, 244, 1);                            /* vst_scratch: before the fonts are loaded */
        big_in[0] = 0;                              /* vst_error: errors go here, not on the screen */
#ifdef __LP64__                                 /* the system writes there: it has to be in its own memory */
        {
            unsigned long at = SYSTEM_ADDRESS(Mxalloc(2, 3));
            big_in[1] = (short)(at >> 16);
            big_in[2] = (short)at;
        }
#else
        *(long *)&big_in[1] = (long)&error;
#endif
        big_vdi(h, 245, 0, 0, 3);
    }
    n = big1(h, 119, 0);                            /* vst_load_fonts */
    if (speedo)
    {
        big1(h, 236, 1);                            /* vst_charmap: the Atari's letters */
    }
    return n < 0 ? 0 : n;
}

/* Loading them can take a while and some memory: it is not done until
 * somebody wants a font that is not the system's. */
void font_list(void)
{
    int i, n = 0;
    if (listed)
    {
        return;
    }
    listed = 1;
    graf_mouse(BUSYBEE, NULL);
    n = font_load(fv);
    loaded = n > 0;
    nfont = 0;
    if (n)
    {
        for (i = 1; i <= n + 1; i++)
        {
            add_font(i);
        }
    }
    if (!nfont || fonts[0].id != 1)                 /* the system's is always there */
    {
        if (nfont == MAXFONT)
        {
            nfont--;
        }
        memmove(fonts + 1, fonts, nfont * sizeof(FONTINFO));
        memset(fonts, 0, sizeof(FONTINFO));
        fonts[0].id = 1;
        strcpy(fonts[0].name, "System font");
        nfont++;
        for (i = 1; i < nfont; i++)
        {
            if (fonts[i].id == 1)
            {
                memmove(fonts + i, fonts + i + 1, (nfont - i - 1) * sizeof(FONTINFO));
                nfont--;
                break;
            }
        }
    }
    graf_mouse(ARROW, NULL);
}

/* ---- the font in use ---- */

static void measure(FACE *t)
{
    int i, w;
    big_vdi(t->h, 38, 0, 0, 0);                     /* vqt_attributes: the cell */
    w = big_pout[2];
    t->high = big_pout[3];
    t->up = 0;
    if (t->id == 1)
    {
        for (i = 0; i < 256; i++)
        {
            t->w[i] = w;
        }
        t->fixed = w;
        return;
    }
    for (i = 0; i < 256; i++)
    {
        big1(t->h, t->outline ? 247 : 117, i);      /* vqt_advance, vqt_width */
        t->w[i] = big_pout[0];
    }
    if (t->w[' '] <= 0)
    {
        t->w[' '] = w > 0 ? w : 8;
    }
    t->fixed = t->w[' '];
    for (i = 0; i < 256; i++)
    {
        if (t->w[i] <= 0)
        {
            t->w[i] = t->w[' '];
        }
        if (i >= ' ' && t->w[i] != t->fixed)
        {
            t->fixed = 0;
        }
    }
    if (t->fixed)
    {
        for (i = 0; i < ' '; i++)
        {
            t->w[i] = t->fixed;
        }
    }
    memset(big_pout, 0, 10 * sizeof(short));
    big_vdi(t->h, 131, 0, 0, 0);                    /* vqt_fontinfo: how far it goes up and down */
    if (big_pout[9] > 0)
    {
        t->up = big_pout[9];
        t->high = t->up + big_pout[1] + 1;
    }
    if (t->high < 4)
    {
        t->high = 4;
    }
}

/* 0: that font is not there, it is the system's now */
int font_use(FACE *t, int id, int size)
{
    int i, ok = 1;
    t->outline = 0;
    if (id != 1)
    {
        font_list();
        for (i = 0; i < nfont && fonts[i].id != id; i++)
        {
        }
        if (i < nfont && big1(t->h, 21, id) == id)  /* vst_font */
        {
            t->outline = fonts[i].outline;
        }
        else
        {
            id = 1;
            size = 0;
            ok = 0;
        }
    }
    if (id == 1)
    {
        big1(t->h, 21, 1);
    }
    if (size <= 0)
    {
        size = app_ch >= 16 ? 10 : 9;               /* the letters of the menus */
    }
    if (size > 99)
    {
        size = 99;
    }
    big1(t->h, t->outline ? 246 : 107, size);       /* vst_arbpt, vst_point */
    t->id = id;
    t->size = size;
    measure(t);
    vst_alignment(t->h, 0, t->outline && t->up ? 0 : 5);    /* from the base line, or from the top */
    return ok;
}

void font_start(void)
{
    short in[11], out[57];
    int i;
    for (i = 0; i < 10; i++)
    {
        in[i] = 1;
    }
    in[10] = 2;
    if (vq_gdos())
    {
        in[0] = Getrez() + 2;                       /* so that a GDOS knows which fonts are for the screen */
    }
    fv = face.h = v_opnvwk(in, out);
    font_use(&face, setting_number("font", 1), setting_number("size", 0));
}

void font_stop(void)
{
    if (fv)
    {
        if (loaded)
        {
            big1(fv, 120, 0);                           /* vst_unload_fonts */
        }
        v_clsvwk(fv);
        fv = 0;
    }
}

/* ---- drawing ---- */

void font_begin(const GRECT *clip)
{
    vs_clip(fv, 1, clip);
    vswr_mode(fv, 2);
    vst_color(fv, 1);
}

void font_end(void)
{
    vs_clip(fv, 0, NULL);
}

static void word_draw(int h, int x, int y, const char *s, int n, int w)
{
    int i;
    big_pin[0] = x;
    big_pin[1] = y;
    if (n == 1)
    {
        big_in[0] = (unsigned char)*s;
        big_vdi(h, 8, 0, 1, 1);
        return;
    }
    big_pin[2] = w;
    big_pin[3] = 0;
    big_in[0] = 0;                                  /* no space between words to stretch, but letters */
    big_in[1] = 1;
    for (i = 0; i < n; i++)
    {
        big_in[i + 2] = (unsigned char)s[i];
    }
    big_vdi(h, 11, 10, 2, n + 2);                   /* v_justified */
}

void font_draw(const FACE *t, int x, int y, const char *s, int n)
{
    while (n > 0)
    {
        int k = 0, w = 0;
        if (t->outline)
        {
            while (k < n && s[k] == ' ')
            {
                x += t->w[' '];
                k++;
            }
            s += k;
            n -= k;
            for (k = 0; k < n && k < 128 && s[k] != ' '; k++)
            {
                w += t->w[(unsigned char)s[k]];
            }
            if (k)
            {
                word_draw(t->h, x, y + t->up, s, k, w);
            }
        }
        else
        {
            if (t->fixed)
            {
                k = n < 128 ? n : 128;
                w = k * t->fixed;
            }
            for (; k < n && k < 128; k++)
            {
                w += t->w[(unsigned char)s[k]];
            }
            v_gtextn(t->h, x, y, s, k);
        }
        x += w;
        s += k;
        n -= k;
    }
}

/* ---- the dialog ---- */

static void font_fill(void)
{
    char *b = malloc(nfont * 36L + 1), *p = b;
    int i, at = 0;
    char t[60];
    if (!b)
    {
        return;
    }
    *p = 0;
    for (i = 0; i < nfont; i++)
    {
        p += sprintf(p, "%s%s", i ? "\n" : "", fonts[i].name);
        if (fonts[i].id == face.id)
        {
            at = i;
        }
    }
    ctl_set_text(&font_names, b);
    free(b);
    ctl_set(&font_names, at);
    sprintf(t, "%d", face.size);
    ctl_set_edit(&font_points, t);
    ctl_set_text(&font_info, !vq_gdos() ? "No GDOS is loaded: only the system font" :
                             font_xgdos() ? "Fonts from XGDOS" :
                             speedo ? "Fonts from SpeedoGDOS" : "Fonts from GDOS");
}

void font_dialog(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!frm_font.win)
    {
        font_list();
        font_fill();
    }
    form_show(&frm_font);
}

void on_font(FORM *f, CONTROL *c)
{
    int i = ctl_value(&font_names), size = atoi(ctl_text(&font_points));
    (void)f;
    (void)c;
    if (i < 0 || i >= nfont)
    {
        return;
    }
    if (size < 4 || size > 99)
    {
        app_say("The size is a number of points from 4 to 99.");
        return;
    }
    font_use(&face, fonts[i].id, size);
    set_setting_number("font", face.id);
    set_setting_number("size", face.size);
    view_again();
}
