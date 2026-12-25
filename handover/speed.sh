#!/bin/bash
# speed.sh EMU68 - instructions for each job, in the C and the BASIC TeXT, on the simulated Atari
# EMU68 is the one with TeXT's additions: python3 test/run.py ../spasm TEXT.PRG -emulator build/emu68
# First: make, make basic
# Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
EMU=$(realpath "${1:?which emu68?}")
H=$(cd "$(dirname "$0")" && pwd)

run()                                   # PROGRAM SCRIPT: how many instructions it took
{
    local d
    d=$(mktemp -d)
    mkdir "$d/CLIPBRD"
    cp "$H/SPEED.TXT" "$d/"
    cp "$1" "$d/P.PRG"
    printf "$2" > "$d/s"
    (cd "$d" && EMU_STEPS=1 EMU_MULTI=1 "$EMU" -max 30000 -gem s P.PRG 2>&1 | grep instruc | cut -d' ' -f1)
}
job()                                   # NAME SCRIPT-WITHOUT SCRIPT-WITH TIMES
{
    local p a b r=()
    for p in "$H/../TEXT.PRG" "$H/../basic/TEXTBAS.PRG"
    do
        a=$(run "$p" "$2")
        b=$(run "$p" "$3")
        r+=($(( (b - a) / ${4:-1} )))
    done
    printf '%-24s %10d %10d\n' "$1" "${r[0]}" "${r[1]}"
}
O='key ^O\ntype SPEED.TXT\nkey Return\n'
X='key ^Q\n'
Z='key ^Q\nclicktext Discard\n'
R='key Return\n'
D='key Down\n'
printf '%-24s %10s %10s\n' '' C BASIC
job 'load and wrap' "$X" "$O$X"
job 'type a letter (top)' "$O"'type abcdefghij\n'"$Z" "$O"'type abcdefghijabcdefghij\n'"$Z" 10
job 'Return (top)' "$O"'type a\n'"$Z" "$O"'type a\n'"$R$R$R$R$Z" 4
job 'Down' "$O$X" "$O$D$D$D$D$X" 4
job 'redraw the window' "$O$X" "$O"'message 20 0 0 640 400\n'"$X"
job 'wrap off' "$O$X" "$O"'key ^T\n'"$X"
job 'find the last word' "$O"'key ^F\ntype zebra\n'"$X" "$O"'key ^F\ntype zebra\nkey Return\n'"$X"
job 'save' "$O"'type a\n'"$Z" "$O"'type a\nkey ^S\n'"$X"
