#!/usr/bin/env python3
"""Runs a REXX script with STREX's own interpreter (its host build) against
TeXT on the simulated Atari. This program plays REXXD and passes the
commands on, as tests/strex/bridge.py of the spasm project does for SpIDE.
    bridge.py EMU68 TEXT.PRG RX SCRIPT.REX FOLDER [arguments]
FOLDER is the Atari's C:. EMU68: run.py SPASM-FOLDER TEXT.PRG -emulator EMU68
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)"""
import os, re, shutil, socket, subprocess, sys, tempfile, threading
EMU, PRG, RX, SCRIPT, C = [os.path.abspath(a) for a in sys.argv[1:6]]
S = tempfile.mkdtemp(prefix='strex')
shutil.copy(PRG, os.path.join(C, 'TEXT.PRG'))
os.makedirs(os.path.join(C, 'CLIPBRD'), exist_ok=True)
fifo = os.path.join(S, 'in')
os.mkfifo(fifo)
atari = subprocess.Popen([EMU, '-max', '60000', '-gem', fifo, 'TEXT.PRG'], cwd=C, stdout=subprocess.PIPE, env=dict(os.environ, EMU_MULTI='1', EMU_REXX='1'))
to = open(fifo, 'wb', buffering=0)


def send(cmd):
    to.write(b'rexxany ' + cmd.replace(b'\n', b'\\n') + b'\n')
    while True:
        l = atari.stdout.readline()
        if not l:
            return 20, b''
        m = re.search(rb'\x01RC (-?\d+) (\d+)\n$', l)
        if m:
            return int(m[1]), atari.stdout.read(int(m[2]))


def text(c):
    f = c.makefile('rwb')
    l = f.readline().split()
    if len(l) == 3:
        rc, res = send(f.read(int(l[2])))
        give = l[1] == b'1' and not rc
        f.write(b'RC %d %d\n' % (rc, len(res) if give else -1) + (res if give else b''))
        f.flush()
    f.close()
    c.close()


def rexxd(c):
    f = c.makefile('rwb')
    l = f.readline().split()
    f.write(b'OK\n' if l[:2] == [b'LOOK', b'TEXT.1'] else b'NO\n')
    f.flush()
    f.close()
    c.close()


def serve(name, client):
    s = socket.socket(socket.AF_UNIX)
    s.bind(os.path.join(S, name))
    s.listen(8)

    def loop():
        while True:
            client(s.accept()[0])
    threading.Thread(target=loop, daemon=True).start()


serve('REXXD', rexxd)
serve('TEXT.1', text)
r = subprocess.run([RX, SCRIPT] + sys.argv[6:], cwd=C, env=dict(os.environ, STREX_DIR=S)).returncode
if os.environ.get('SHOW'):              # what TeXT holds in the end
    send(b'GETTEXT')
    print(send(b'GETTEXT')[1].decode('latin-1'))
atari.kill()
shutil.rmtree(S, True)
sys.exit(r)
