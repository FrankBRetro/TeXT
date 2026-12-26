#!/usr/bin/env python3
"""Tests for TeXT.   run.py SPASM-FOLDER TEXT.PRG [test names]
Only the simulator they run on:  run.py SPASM-FOLDER TEXT.PRG -emulator FILE
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)

TeXT runs on the simulated Atari from the spasm project (tests/emu), driven
by scripts. With EMU_MULTI the simulator stops any program that would hold
up the others: with form_do, form_alert, the system's file selector, or by
waiting with the screen locked. A few things are added to a copy of it here:
a GDOS with two outline fonts and a printer, and shel_read."""
import os, random, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
WORK = tempfile.mkdtemp(prefix='text')
EMU = os.path.join(WORK, 'emu68')


def build_emulator():
    d = os.path.join(WORK, 'emu')
    shutil.copytree(os.path.join(SPASM, 'tests', 'emu'), d)
    p = os.path.join(d, 'gem.c')
    s = open(p).read()

    def put(old, new):
        nonlocal s
        assert s.count(old) == 1, (s.count(old), old)
        s = s.replace(old, new)
    # a face is its number (1 proportional, 2 fixed) and ten times its size
    put('static int cwid(int f, int c) {', 'static int cwid(int f, int c) { if (f >= 10) { int z = f / 10, w = f % 10 == 2 ? 8 : c && strchr("il.,:;\'!| ", c) ? 4 : c == \'m\' || c == \'W\' || c == \'M\' || c == \'w\' ? 11 : 7; return (w * z + 5) / 10; }')
    put('static int chei(int f) {', 'static int chei(int f) { if (f >= 10) return f / 10 * 8 / 5;')
    put('((v)->tiny && (v)->fid != 2 ?', '((v)->fid >= 5000 ? (v)->h * 10 + (v)->fid - 5000 : (v)->tiny && (v)->fid != 2 ?')
    put('if (v->va == 0) y -= 12;', 'if (h == 15) { printf("PRINT %d %d %.*s\\n", x, y, n, s); break; } if (v->va == 0) y -= v->fid >= 5000 ? chei(f) * 13 / 16 : 12;')
    put('case 21: if (i0 == 1 ||', 'case 21: if (getenv("EMU_GDOS") && (i0 == 5001 || i0 == 5002)) v->fid = i0; else if (i0 == 1 ||')
    put('case 119: so(0, 1); break;', 'case 119: so(0, getenv("EMU_GDOS") ? 2 : 1); break;')
    put('case 102: so(4,', 'case 102: if (h == 15) goto paper; so(4,')
    put('case 114: { Rc r = { pt(0) <', 'case 114: { if (h == 15) break; Rc r = { pt(0) <')
    put('    switch (op) {\n    case 100: {', '''    int own_ = 1; switch (op) {              /* those of a GDOS, instead of what the simulator has by itself */
    case 1: if (i0 != 21 || !getenv("EMU_GDOS")) { wr(cb + 12, 0, 2); break; } memset(&vw[15], 0, sizeof *vw); vw[15].fid = 1; vw[15].h = 10; vw[15].big = 1; wr(cb + 12, 15, 2); so(0, W - 1); so(1, H - 1); so(3, 85); so(4, 85); printf("PRINTER OPEN\\n"); break;
    case 2: printf("PRINTER CLOSED\\n"); break; case 3: break; case 4: printf("PAGE OUT\\n"); break;
    case 1102: paper: own_ = 1; so(0, 2399); so(1, 3299); so(3, 85); so(4, 85); break;
    case 107: case 246: v->h = i0; PO(2, 8); PO(3, chei(VF(v))); if (v->fid == 1) v->big = i0 >= 10; so(0, i0); break;
    case 117: case 247: PO(0, cwid(VF(v), i0 & 255)); PO(1, 0); PO(2, 0); break;
    case 130: { static const char *const nm[] = { "", "6x6 system font", "Swiss Test", "Mono Test" }; int k = i0 < 1 || i0 > 3 ? 1 : i0; so(0, k == 1 ? 1 : 4999 + k); for (int i = 0; i < 32; i++) so(1 + i, i < (int)strlen(nm[k]) ? nm[k][i] : 0); so(33, k > 1); break; }
    case 131: { int q = chei(VF(v)), a = q * 13 / 16; PO(0, 11); PO(1, q - a - 1); PO(9, a); for (int i = 10; i < 24; i++) PO(i, 77); break; }
    case 236: case 244: case 245: break;
    default: own_ = 0; }
    if (own_) return;
    switch (op) {
    case 100: {''')
    put('    case 11: { int sub = (int)rd(cb + 10, 2);', '''    case 11: { int sub = (int)rd(cb + 10, 2); if (sub == 10) { char s[132]; int n = nin - 2; for (int i = 0; i < n; i++) s[i] = (char)gi(i + 2); int f = VF(v), tw = twid(f, s, n); if (tw != pt(2)) stop("v_justified: not the width of its letters"); if (h == 15) { printf("PRINT %d %d %.*s\\n", pt(0), pt(1), n, s); break; } text(pt(0), pt(1) - chei(f) * 13 / 16, s, n, v->tc, v->mode, v->te, f); break; }''')
    put('if (w == 0xfffe) { if (prop)', 'if (w == 0xfffe) { if (getenv("EMU_GDOS")) R[0] = 0x5F46534D; else if (prop)')
    put('case 124: { FILE *f = NULL;', 'case 120: { const char *c = "C:\\\\TEXT.PRG"; for (int i = 0; i <= (int)strlen(c); i++) wr(t + (unsigned)i, (uint8_t)c[i], 1); break; } case 124: { FILE *f = NULL;')
    open(p, 'w').write(s)
    r = subprocess.run(['cc', '-std=gnu99', '-O2', '-w', '-o', EMU] + [os.path.join(d, f) for f in os.listdir(d) if f.endswith('.c')] + ['-lm'])
    if r.returncode:
        sys.exit('the simulator cannot be built')


TOP = 94                                       # the middle of the first row of the text; the BASIC version has no toolbar above it


class Text(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        shutil.copy(PRG, os.path.join(self.d, 'TEXT.PRG'))
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))

    def put(self, name, data):
        p = os.path.join(self.d, name)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, 'wb').write(data if isinstance(data, bytes) else data.encode('latin-1'))

    def get(self, name):
        return open(os.path.join(self.d, name), 'rb').read()

    def run_(self, script, *args, ok=0, multi=True, limit=2000, arg0=0, **env):
        self.put('script', script)
        e = dict(os.environ, **{k: str(v) for k, v in env.items()})
        if multi:
            e['EMU_MULTI'] = '1'
        r = subprocess.run([EMU, '-max', str(limit), '-gem', 'script', 'TEXT.PRG', *(['"%s"' % a for a in args] if arg0 else args)], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        if r.returncode != ok and os.path.exists(os.path.join(self.d, 'fail.ppm')) and os.environ.get('KEEP'):
            shutil.copy(os.path.join(self.d, 'fail.ppm'), os.environ['KEEP'])
        self.assertEqual(r.returncode, ok, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}, {'EMU_GDOS': 1}

    def test_type_and_save(self):
        for env in self.MODES:
            self.run_('idle 2\nexpect Line 1 of 1\ntype Hello there\nkey Return\ntype  indented\nkey Return\ntype again\nidle 2\nexpect Line 3 of 3\nexpect *Untitled\n'
                      'key ^S\ntype A.TXT\nkey Return\nexpect  A.TXT\nkey ^Q\n', **env)
            self.assertEqual(self.get('A.TXT'), b'Hello there\r\n indented\r\n again')
            os.remove(os.path.join(self.d, 'A.TXT'))

    def test_single_tasking(self):
        self.put('F.TXT', 'One\r\nTwo\r\n')
        self.run_('expect Two\ntype Zero \nkey ^S\nkey ^Q\n', 'F.TXT', multi=False)
        self.assertEqual(self.get('F.TXT'), b'Zero One\r\nTwo\r\n')

    def test_line_ends(self):
        for name, nl, shown in ('CRLF', b'\r\n', 'CR/LF'), ('LF', b'\n', '   LF'), ('CR', b'\r', '   CR '):
            data = nl.join([b'one', b'', b'two', b'three']) + nl
            self.put('F.TXT', data)
            self.run_('idle 2\nexpect of 5\nexpect %s\ntype x\nkey Backspace\nkey ^S\nkey ^Q\n' % shown, 'F.TXT')
            self.assertEqual(self.get('F.TXT'), data, name)
        self.put('F.TXT', b'a\r\nb\nc\nd')
        self.run_('idle 2\nexpect LF (mixed)\nmenu Format|CR/LF\nidle 2\nabsent mixed\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'a\r\nb\r\nc\r\nd')
        self.run_('menu Format|CR (old\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'a\rb\rc\rd')

    def test_no_line_end_is_added(self):
        for data in b'', b'x', b'\n', b'x\n', b'\r\n\r\n':
            self.put('F.TXT', data)
            self.run_('type a\nkey ^S\nkey ^Q\n', 'F.TXT')
            self.assertEqual(self.get('F.TXT'), b'a' + data)

    def test_wrap(self):
        text = ' '.join('word%03d' % i for i in range(60))
        self.put('F.TXT', text)
        for env in self.MODES:
            self.run_('expect word000\nexpect word059\nkey ^T\nabsent word059\nkey ^T\nexpect word059\nclose\n', 'F.TXT', **env)

    def test_wrap_follows_the_window(self):
        # after each new size the window must look as if the file had just been opened in it
        self.put('F.TXT', '\r\n'.join(' '.join('w%d' % (i * j % 977) for i in range(1, 40)) for j in range(1, 8)))
        out = self.run_('shot a.ppm\ndrag 630 390 400 300\nshot b.ppm\nkey ^T\nkey ^T\nshot c.ppm\ndrag 395 295 620 380\nshot d.ppm\nkey ^T\nkey ^T\nshot e.ppm\n', 'F.TXT')
        self.assertNotEqual(self.get('a.ppm'), self.get('b.ppm'))
        self.assertEqual(self.get('b.ppm'), self.get('c.ppm'))
        self.assertEqual(self.get('d.ppm'), self.get('e.ppm'))

    def test_random_editing(self):
        """the text against a model, and the window against a complete new drawing"""
        words = ['a', 'be', 'cat ', 'door ', 'a_very_long_word_that_goes_on_and_on ', '    ', 'x']
        for seed in range(12):
            rnd = random.Random(seed)
            env = self.MODES[seed % len(self.MODES)]
            t = '\n'.join(' '.join(rnd.choice(words).strip() or 'z' for _ in range(rnd.randrange(30))) for _ in range(rnd.randrange(1, 40)))
            self.put('F.TXT', t.encode())
            cur, s, n = 0, 'shot x.ppm\n', 0
            if seed & 1:
                s += 'key ^T\n'
            shots = []
            for step in range(60):
                k = rnd.randrange(9)
                if k < 3:
                    w = rnd.choice(words)
                    s += 'type %s\n' % w if w.strip() else 'key Space\n' * len(w)
                    t = t[:cur] + w + t[cur:]
                    cur += len(w)
                elif k == 3:
                    s += 'key Return\n'
                    a = t.rfind('\n', 0, cur) + 1
                    ind = ''
                    while a + len(ind) < cur and t[a + len(ind)] == ' ' and len(ind) < 80:
                        ind += ' '
                    t = t[:cur] + '\n' + ind + t[cur:]
                    cur += 1 + len(ind)
                elif k == 4:
                    for _ in range(rnd.randrange(1, 6)):
                        s += 'key Backspace\n'
                        if cur:
                            t = t[:cur - 1] + t[cur:]
                            cur -= 1
                elif k == 5:
                    for _ in range(rnd.randrange(1, 6)):
                        s += 'key Delete\n'
                        t = t[:cur] + t[cur + 1:]
                elif k == 6:
                    m = rnd.randrange(1, 12)
                    s += 'key Left\n' * m
                    cur = max(0, cur - m)
                elif k == 7:
                    m = rnd.randrange(1, 40)
                    s += 'key Right\n' * m
                    cur = min(len(t), cur + m)
                else:
                    m = rnd.randrange(1, 60)
                    s += 'key ShiftRight\n' * m + 'key Delete\n'
                    if cur == len(t):
                        pass
                    t = t[:cur] + t[cur + m:]
                if step % 10 == 9:
                    s += 'idle 2\nshot %da.ppm\nmessage 20 0 0 640 400\nshot %db.ppm\n' % (n, n)
                    shots.append(n)
                    n += 1
            s += 'key ^S\nkey ^Q\n'
            self.run_(s, 'F.TXT', **env)
            self.assertEqual(self.get('F.TXT').decode(), t, seed)
            for i in shots:
                self.assertEqual(self.get('%da.ppm' % i), self.get('%db.ppm' % i), (seed, i, env))

    def test_undo(self):
        self.put('F.TXT', 'one two three\r\ntwo\r\n')
        self.run_('type Hello\nkey Undo\nidle 2\nabsent Hello\nkey ShiftUndo\nexpect Hello\nkey Undo\nabsent Hello\n'
                  'key Delete\nkey Delete\nexpect e two\nkey Undo\nexpect one two\n'
                  'key ^A\nkey Delete\nabsent two\nkey ^Z\nexpect one two\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'one two three\r\ntwo\r\n')

    def test_find_and_replace(self):
        self.put('F.TXT', 'Cat dog cat\r\nconcat CAT\r\nend')
        self.run_('key ^F\nexpect Replace:\ntype cat\nkey Return\nkey Return\nclicktext Replace all\nexpect 4 replaced\nclicktext Close\n'
                  'key Undo\nexpect concat CAT\nkey ShiftUndo\nabsent concat\nkey Undo\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'Cat dog cat\r\nconcat CAT\r\nend')
        self.run_('key ^F\ntype cat\nkey Tab\ntype bird\nclicktext Match case\nclicktext Whole words\nclicktext Replace all\nexpect 1 replaced\nclicktext Close\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'Cat dog bird\r\nconcat CAT\r\nend')
        self.run_('key ^F\ntype zebra\nkey Return\nexpect Not found\nkey ^Q\n', 'F.TXT')

    def test_dialogs_do_not_block(self):
        # typing goes on in the text while Find, Go to, Font, Preferences and the file selector are open
        self.put('F.TXT', 'Some text\r\n')
        for how in 'key ^F', 'key ^L', 'key ^K', 'menu File|Preferences', 'key ^E', 'key ^O', 'menu File|Save as', 'menu TEXT|TeXT...':
            self.run_('%s\nmessage 33\ntype More \nmessage 20 0 0 640 400\nexpect More Some\nkey Undo\n' % how, 'F.TXT')

    def tree(self):
        self.put('P/A.TXT', 'nothing\r\nThe Needle here\r\nneedles\r\n')
        self.put('P/B.C', 'int needle;\n\n\nneedle = 1;')
        self.put('P/C.PRG', b'\0\1needle')
        self.put('P/SUB/D.TXT', 'x\r' * 3000 + 'a needle at the end of the second piece')
        self.put('P/SUB/DEEP/E.TXT', ('y' * 9000) + 'needle' + 'z' * 9000 + '\r\nneedle')

    def test_find_in_files(self):
        self.tree()
        self.run_('key ^E\ntype needle\nkey Tab\ntype C:\\P\nkey Return\nuntil 7 lines in 4 files\nabsent C.PRG\nexpect The Needle here\n'
                  'clicktext needles 2\nexpect P\\A.TXT\nidle 2\n' .replace('expect P\\A.TXT\n', 'expect  A.TXT\n') + 'expect Line 3 of 4\n', limit=6000)

    def test_font(self):
        self.put('F.TXT', 'Proportional letters: iiiii WWWWW\r\n\tand a tab')
        self.run_('key ^K\nexpect Fonts from SpeedoGDOS\nclicktext Swiss Test\nclicktext Use\nclicktext Close\nexpect Proportional\nshot font.ppm\nkey ^Q\n', 'F.TXT', EMU_GDOS=1)
        self.assertIn(b'font=5001', self.get('TEXT.INF'))
        self.run_('type Again: \nexpect Again:\nkey ^S\nkey ^Q\n', 'F.TXT', EMU_GDOS=1)
        self.run_('expect Again: Prop\nkey ^K\nexpect No GDOS\nkey ^Q\n', 'F.TXT')

    def test_random_editing_outline(self):
        self.put('TEXT.INF', 'font=5001\r\nsize=12\r\n')
        self.MODES = ({'EMU_GDOS': 1},)
        self.test_random_editing()

    def test_print(self):
        self.put('F.TXT', ''.join('Line %d\r\n' % i for i in range(1, 400)))
        out = self.run_('key ^P\nidle 10\nkey ^Q\n', 'F.TXT', EMU_GDOS=1)
        self.assertEqual(out.count('PAGE OUT'), 3)
        self.assertEqual(out.count('PRINTER OPEN'), out.count('PRINTER CLOSED'))
        for i in range(1, 400):
            self.assertIn(' Line %d\n' % i, out)
        self.run_('key ^P\nexpect There is no printer\nclicktext OK\nkey ^Q\n', 'F.TXT')

    def test_clipboard(self):
        self.put('F.TXT', 'one\r\ntwo\r\n')
        self.run_('key ^A\nkey ^X\nabsent one\nkey ^V\nkey ^V\nexpect two\nkey ^S\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('CLIPBRD/SCRAP.TXT'), b'one\r\ntwo\r\n')
        self.assertEqual(self.get('F.TXT'), b'one\r\ntwo\r\none\r\ntwo\r\n')

    def test_unsaved_changes(self):
        self.put('F.TXT', 'old')
        self.run_('type new \nclose\nexpect Save the changes\nclicktext Cancel\nmessage 20 0 0 640 400\nexpect new old\nkey ^Q\nclicktext Discard\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'old')
        self.run_('type new \nkey ^Q\nclicktext Save\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'new old')

    def test_save_as_asks(self):
        self.put('F.TXT', 'F')
        self.put('G.TXT', 'G')
        self.run_('key ^M\nkey Esc\ntype G.TXT\nkey Return\nexpect exists already\nclicktext Cancel\nkey ^M\nkey Esc\ntype G.TXT\nkey Return\nclicktext Replace\nexpect  G.TXT\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('G.TXT'), b'F')

    def test_big_file(self):
        self.put('F.TXT', ''.join('This is line number %d of a file that is rather long, longer than its window is wide\r\n' % i for i in range(1, 6001)))
        self.run_('key ShiftHome\nidle 2\nexpect of 6001\nexpect number 6000 of\ntype The end\nkey ^L\ntype 3000\nkey Return\nidle 2\nexpect number 3000 of\nkey ^S\nkey ^Q\n'.replace('key ^L\n', 'key ^L\nkey Esc\n'), 'F.TXT', limit=20000)
        self.assertTrue(self.get('F.TXT').endswith(b'wide\r\nThe end'))

    def test_several_windows(self):
        self.put('A.TXT', 'first')
        self.put('B.TXT', 'second')
        self.run_('expect second\nkey ^W\nexpect first\nmenu Window|Tile\nexpect first\nexpect second\nkey ^U\nkey ^U\nkey ^N\nexpect Untitled\nkey ^Q\n', 'A.TXT', 'B.TXT')

    def test_strex(self):
        self.tree()
        self.put('F.TXT', 'alpha\r\nbeta\r\n')
        s = r'''rexx 0 VERSION
result =TeXT 1.0
rexx 10 OPEN NOSUCH.TXT
rexx 0 OPEN F.TXT
rexx 0 FILENAME
result F.TXT
rexx 0 LINES
result =3
rexx 0 LINE 2
result =beta
rexx 5 LINE 9
rexx 0 GOTOLINE 2
rexx 0 CURSOR
result =2 1
rexx 0 TEXT "  gamma "
rexx 0 NEWLINE
rexx 0 LINE 2
result =  gamma 
rexx 0 FINDTEXT BETA
rexx 0 SELECTION
result =beta
rexx 5 FINDTEXT omega
rexx 0 MATCHCASE ON
rexx 5 FINDTEXT BETA
rexx 0 MATCHCASE OFF
rexx 0 REPLACEALL /a/AA/
result =5
rexx 0 GETTEXT
result lphAA
rexx 0 UNDO
rexx 0 GETTEXT
result alpha
rexx 0 EOL LF
rexx 0 EOL
result =LF
rexx 0 MODIFIED
result =1
rexx 0 SAVEAS G.TXT
rexx 0 MODIFIED
result =0
rexx 0 WRAP OFF
rexx 0 FINDFILES needle C:\P *.TXT;*.C BELOW
result =7
rexx 0 FOUND
result A.TXT:2:The Needle here
rexx 0 FINDFILES needle C:\P *.C
result =2
rexx 10 FINDFILES needle C:\NOSUCH
rexx 0 NEW
rexx 0 TEXT Unsaved
rexx 0 TEXTS
result Untitled
rexx 0 USE G.TXT
rexx 0 FILENAME
result G.TXT
rexx 0 SELECTALL
rexx 0 ERASE
rexx 0 GETTEXT
result =
rexx 5 FONT Nothing
rexx 20 DANCE
rexx 0 FORMS
result main
rexx 0 QUIT FORCE
'''
        self.run_(s, EMU_REXX=1, limit=8000)
        self.assertEqual(self.get('G.TXT'), b'alpha\n  gamma \nbeta\n')

    def test_mouse(self):
        self.put('F.TXT', 'zero one two\r\nthree\r\n')
        self.run_('drag 5 %d 45 %d\nkey ^X\nmessage 20 0 0 640 400\nexpect one two\nabsent zero\nclicktext three 2\nkey ^C\nclick 5 %d\nkey ^V\nkey ^S\nkey ^Q\n' % (TOP, TOP, TOP), 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'threeone two\r\nthree\r\n')

    def test_toolbar(self):
        text = ' '.join('word%03d' % i for i in range(60))
        self.put('F.TXT', text)
        for env in self.MODES:
            w, h = (int(v) for v in env.get('EMU_FONT', '8x16').split('x'))
            y = {16: 50, 8: 127, 20: 61}[h]     # the middles of the buttons, in the second window for Open
            new, open_, save, find, wrap = ('click %d %d' % (x, y) for x in (16, 46, 76, 108 + w, 170 + 2 * w))
            open_ = 'click 46 %d' % (y + {16: 0, 8: 8, 20: 0}[h])
            # Wrap stays in step with the menu; the others do what their menu entries do
            self.run_('shot a.ppm\nkey ^T\nabsent word059\nshot b.ppm\n' + wrap + '\nexpect word059\nshot c.ppm\n' + wrap + '\nabsent word059\nkey ^T\nexpect word059\nshot d.ppm\ntype new \n' + save + '\n'
                      + find + '\nexpect Find and replace\nkey Undo\n' + new + '\nexpect Untitled\n' + open_ + '\nexpect Mask:\nkey Undo\nclose\nkey ^Q\n', 'F.TXT', **env)
            self.assertEqual(self.get('F.TXT'), ('new ' + text).encode())
            a, b, c, d = (self.get(n + '.ppm') for n in 'abcd')
            self.assertEqual(a, c, env)
            self.assertEqual(a, d, env)
            self.assertNotEqual(a, b, env)
            self.put('F.TXT', text)

    def test_address(self):                     # from FContact, or what stands for it
        self.put('PEER.TXT', b'FIND ann\t0\t2 Ann Smith|5 Joanna Bell\nADDRESS 5\t0\tJoanna Bell|1 Low Road|Leith\n')
        self.put('F.TXT', b'To:\r\n')
        self.run_('key Down\nmenu Edit|Address\ntype ann\nkey Return\nkey Down\nkey Return\nexpect Joanna Bell\nexpect Leith\nkey ^S\nkey ^Q\n', 'F.TXT', EMU_REXX=1, EMU_PEER='FCONTACT')
        self.assertEqual(self.get('F.TXT'), b'To:\r\nJoanna Bell\r\n1 Low Road\r\nLeith')

    def test_no_toolbar(self):                  # a preference, for windows that are opened from then on
        self.put('F.TXT', 'zero one\r\n')
        self.run_('menu File|Preferences\nclicktext New windows have\nclicktext OK\nkey ^N\nexpect Untitled\nshot a.ppm\nkey ^Q\n', 'F.TXT')
        for env in self.MODES:
            self.run_('expect zero\nabsent Wrap\nidle 2\nexpect Line 1 of\nmenu File|Preferences\nkey Undo\nkey ^T\nkey ^T\nkey ^Q\n', 'F.TXT', **env)
        self.run_('drag 5 78 45 78\nkey ^X\nkey ^S\nshot a.ppm\nkey ^Q\n', 'F.TXT')
        self.assertEqual(self.get('F.TXT'), b'one\r\n')

    def test_little_memory(self):               # it says so, and the file on the disk stays as it was
        data = b'0123456789abcdef\r\n' * 12000
        self.put('F.TXT', data)
        self.run_('expect not enough memory\nclicktext OK\nkey ^N\ntype still here\nmessage 20 0 0 640 400\nexpect still here\nkey ^Q\nclicktext Discard\n', 'F.TXT', EMU_KB=500)
        self.assertEqual(self.get('F.TXT'), data)

    def test_long_line(self):                   # one line of 200000 letters, wrapped and not
        self.put('F.TXT', b'abcdefghi ' * 20000)
        self.run_('key ShiftHome\ntype END\nmessage 20 0 0 640 400\nexpect END\nkey ^T\nmessage 20 0 0 640 400\nexpect END\nkey Home\ntype BEGIN\nkey ^S\nkey ^Q\n', 'F.TXT', limit=20000)
        self.assertEqual(self.get('F.TXT'), b'BEGIN' + b'abcdefghi ' * 20000 + b'END')

    def test_long_names(self):
        a = 'My first long file name.txt'
        self.put(a, 'first')
        self.put('Two words/another.long name.text', 'needle in it')
        # given at the start, saved, saved under another long name, and found in a folder with a space
        self.run_('expect first\nexpect My first long file name\ntype The \nkey ^S\nkey ^M\nkey Esc\ntype Another name here.text\nkey Return\nidle 2\nexpect Another name here\nkey ^Q\n', a, EMU_LONG=1, EMU_MINT=1, arg0=1)
        self.assertEqual(self.get(a), b'The first')
        self.assertEqual(self.get('Another name here.text'), b'The first')
        self.run_('key ^E\nkey Esc\ntype needle\nkey Tab\nkey Esc\ntype C:\\Two words\nkey Return\nidle 9\nexpect another.long name.text\nexpect 1 line in 1 file\nclicktext needle in 2\nidle 2\nexpect another.long name.text\n', EMU_LONG=1, EMU_MINT=1)
        s = 'rexx 0 OPEN "C:\\Two words\\another.long name.text"\nrexx 0 SAVEAS "C:\\Two words\\from a script.txt"\nrexx 0 FILENAME\nresult from a script.txt\nrexx 0 FINDFILES needle "C:\\Two words"\nresult =2\nrexx 0 QUIT FORCE\n'
        self.run_(s, EMU_REXX=1, EMU_LONG=1, EMU_MINT=1)
        self.assertEqual(self.get('Two words/from a script.txt'), b'needle in it')
        # a drive that has 8.3 names only: the title shows what the file is really called
        self.run_('rexx 0 NEW\nrexx 0 TEXT short\nrexx 0 SAVEAS "C:\\My first letter.text"\nrexx 0 FILENAME\nresult Myfirstl.tex\nrexx 0 QUIT FORCE\n', EMU_REXX=1)
        self.assertEqual(self.get('Myfirstl.tex'), b'short')

    def test_program_opens_files(self):     # the pieces of a VA_START that can be tested here: names given at the start
        self.put('A.TXT', 'first')
        self.run_('expect first\nkey ^O\nkey Esc\ntype A.TXT\nkey Return\nexpect first\nkey ^U\nabsent first\nkey ^Q\n', 'A.TXT')


if __name__ == '__main__':
    build_emulator()
    if len(sys.argv) == 5 and sys.argv[3] == '-emulator':       # only the simulator, for bridge.py and handover/speed.sh
        shutil.copy(EMU, sys.argv[4])
        sys.exit(0)
    try:
        unittest.main(argv=[sys.argv[0]] + ['Text.' + n if not n.startswith('-') else n for n in sys.argv[3:]])
    finally:
        shutil.rmtree(WORK, True)
