#!/usr/bin/env python3
"""Runs those of TeXT's tests that apply to the BASIC version.   run_basic.py SPASM-FOLDER TEXTBAS.PRG
Changed for it: no selecting with the keyboard, Clr Home with Shift is End, no toolbar and no outline fonts.
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)"""
import os, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(HERE, 'run.py')).read()
for old, new in (
        ("{'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}, {'EMU_GDOS': 1}", "{'EMU_FONT': '10x20'}"),
        ('key ShiftHome', 'key End'),
        ('TOP = 102', 'TOP = 78'),
        ("m = rnd.randrange(1, 60)\n                    s += 'key ShiftRight\\n' * m + 'key Delete\\n'", 'm = 0')):
    if old not in s:
        sys.exit('run.py has changed: ' + old)
    s = s.replace(old, new)
p = os.path.join(tempfile.mkdtemp(prefix='text'), 'run_basic_tests.py')
with open(p, 'w') as f:
    f.write(s)
names = 'type_and_save single_tasking no_line_end_is_added wrap wrap_follows_the_window mouse long_line several_windows clipboard unsaved_changes big_file random_editing'
sys.exit(subprocess.call([sys.executable, '-W', 'ignore', p, sys.argv[1], sys.argv[2]] + ['test_' + n for n in names.split()]))
