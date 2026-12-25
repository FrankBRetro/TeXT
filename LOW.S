; TeXT - Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)
; LOW.S - what C can't do, or not quickly enough
	section	text
	xdef	_gdos_kind
	xdef	_skip_text

; long gdos_kind(void): '_FSM', '_FNT', -2 for none, or anything else
_gdos_kind:
	movem.l	d2/a2,-(sp)
	moveq	#-2,d0
	trap	#2
	movem.l	(sp)+,d2/a2
	rts

; char *skip_text(const char *p, const char *end, int last): the first letter
; from p on that is not above `last`, or end. Line ends and tabs are found
; with two instructions for each letter: all of a text goes through here.
_skip_text:
	move.l	4(sp),a0
	move.l	8(sp),d0
	move.l	12(sp),d1
	sub.l	a0,d0			; how many
	ble.s	.none
	move.l	d2,-(sp)
	move.l	d0,d2
	subq.l	#1,d2
	swap	d2			; dbcc counts 16 bits: the rest in d2
	subq.w	#1,d0
.more:
.loop:	cmp.b	(a0)+,d1
	dbcc	d0,.loop		; until last >= the letter
	bcc.s	.found
	dbra	d2,.more		; d0 is $ffff again: another 65536
	move.l	a0,d0
	move.l	(sp)+,d2
	rts
.found:	subq.l	#1,a0
	move.l	a0,d0
	move.l	(sp)+,d2
	rts
.none:	move.l	8(sp),d0
	rts
