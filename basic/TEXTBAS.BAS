' TeXT in BASIC - Copyright (c) 2026 Francis C Bullen. MIT licence, see LICENSE
'
' The editor again, in spcc's BASIC, to compare its speed with the C one. It
' looks and wraps the same, but it is written as one would in BASIC: the text
' is an array of lines. README.md says what it leaves out.

' line$(1) to line$(n%) is the text. fr%(i%) is the first row on the screen
' of line i%, from 0; fr%(n%+1) is how many rows there are.
' cl%,cc%: the cursor's line, and the letters before it. ml%,mc%: where the
' selection starts; ml%=0: there is none.
DOCUMENT line$(),fr%(),n%,room%,cl%,cc%,ml%,mc%,eol%,wrap!,cols%,wide%,want%

GLOBAL b%(),nb%,w%,h%,last$,keep$(),nl$()
DIM b%(4000),nl$(2)
w%=8
h%=16
nl$(0)=CHR$(13)+CHR$(10)
nl$(1)=CHR$(10)
nl$(2)=CHR$(13)

' ---- rows ----

' Where the rows of a line start: b%(0) to b%(nb%-1)
PROCEDURE split(i%)
  LOCAL p%,q%,l%
  b%(0)=0
  nb%=1
  l%=LEN(line$(i%))
  IF wrap!=FALSE OR l%<=cols%
    RETURN
  ENDIF
  WHILE l%-p%>cols% AND nb%<4000
    q%=p%+cols%
    IF MID$(line$(i%),q%+1,1)=" "
      WHILE MID$(line$(i%),q%+1,1)=" "
        INC q%
      WEND
    ELSE
      q%=p%+RINSTR(MID$(line$(i%),p%+1,cols%)," ")
      IF q%=p%
        q%=p%+cols%
      ENDIF
    ENDIF
    EXIT IF q%>=l%
    b%(nb%)=q%
    INC nb%
    p%=q%
  WEND
RETURN

PROCEDURE layout
  LOCAL i%,r%,l%
  wide%=0
  FOR i%=1 TO n%
    fr%(i%)=r%
    l%=LEN(line$(i%))
    IF l%>wide%
      wide%=l%
    ENDIF
    IF wrap! AND l%>cols%
      split(i%)
      ADD r%,nb%
    ELSE
      INC r%
    ENDIF
  NEXT i%
  fr%(n%+1)=r%
  size
RETURN

PROCEDURE size
  FONT 1
  w%=TEXTWIDTH("M")
  h%=TEXTHEIGHT
  DOCSTEP w%,h%
  IF wrap!
    DOCSIZE cols%*w%+8,fr%(n%+1)*h%
  ELSE
    DOCSIZE (wide%+1)*w%+8,fr%(n%+1)*h%
  ENDIF
RETURN

' the line that a row belongs to
FUNCTION line_of%(r%)
  LOCAL a%,z%,m%
  a%=1
  z%=n%
  WHILE a%<z%
    m%=(a%+z%+1) DIV 2
    IF fr%(m%)<=r%
      a%=m%
    ELSE
      z%=m%-1
    ENDIF
  WEND
  RETURN a%
ENDFUNC

' how far right letter c% of line i% is, in a row that starts at p%
FUNCTION across%(i%,p%,c%)
  LOCAL x%,k%
  IF INSTR(line$(i%),CHR$(9))=0
    RETURN c%-p%
  ENDIF
  FOR k%=p%+1 TO c%
    IF MID$(line$(i%),k%,1)=CHR$(9)
      x%=(x% DIV 8+1)*8
    ELSE
      INC x%
    ENDIF
  NEXT k%
  RETURN x%
ENDFUNC

FUNCTION spread$(a$)                  ! spaces in the place of tabs
  LOCAL k%
  k%=INSTR(a$,CHR$(9))
  WHILE k%
    a$=LEFT$(a$,k%-1)+SPACE$(8-(k%-1) MOD 8)+MID$(a$,k%+1)
    k%=INSTR(a$,CHR$(9))
  WEND
  RETURN a$
ENDFUNC

' ---- drawing ----

PROCEDURE main_draw
  LOCAL i%,k%,r%,e%,y1%,y2%,p%,q%,l1%,c1%,l2%,c2%,x1%,x2%
  IF n%=0 OR cols%=0
    RETURN
  ENDIF
  FONT 1
  y1%=AREAY
  y2%=(y1%+AREAH-1) DIV h%
  r%=y1% DIV h%
  ordered(l1%,c1%,l2%,c2%)
  i%=line_of%(r%)
  WHILE i%<=n% AND fr%(i%)<=y2%
    split(i%)
    FOR k%=MAX(0,r%-fr%(i%)) TO MIN(nb%-1,y2%-fr%(i%))
      p%=b%(k%)
      IF k%<nb%-1
        q%=b%(k%+1)
      ELSE
        q%=LEN(line$(i%))
      ENDIF
      e%=(fr%(i%)+k%)*h%
      IF INSTR(line$(i%),CHR$(9))
        TEXT 4,e%,spread$(MID$(line$(i%),p%+1,q%-p%))
      ELSE IF nb%=1
        TEXT 4,e%,line$(i%)
      ELSE
        TEXT 4,e%,MID$(line$(i%),p%+1,q%-p%)
      ENDIF
      IF ml%>0 AND i%>=l1% AND i%<=l2%
        x1%=p%
        x2%=q%
        IF i%=l1%
          x1%=MAX(p%,c1%)
        ENDIF
        IF i%=l2%
          x2%=MIN(q%,c2%)
        ENDIF
        IF x2%>=x1%
          x1%=across%(i%,p%,x1%)*w%
          x2%=across%(i%,p%,x2%)*w%
          IF k%=nb%-1 AND i%<l2%
            ADD x2%,w% DIV 2
          ENDIF
          INVERT 4+x1%,e%,x2%-x1%,h%
        ENDIF
      ENDIF
    NEXT k%
    INC i%
  WEND
  IF ml%=0 AND WINFRONT
    place(cl%,cc%,x1%,y1%)
    INVERT x1%-1,y1%,2,h%
  ENDIF
RETURN

' where a letter is, in pixels
PROCEDURE place(i%,c%,VAR x%,VAR y%)
  LOCAL k%
  split(i%)
  k%=nb%-1
  WHILE b%(k%)>c%
    DEC k%
  WEND
  x%=4+across%(i%,b%(k%),c%)*w%
  y%=(fr%(i%)+k%)*h%
  IF wrap!
    x%=MIN(x%,4+cols%*w%)
  ENDIF
RETURN

' and back: which letter is there?
PROCEDURE hit(x%,y%,VAR i%,VAR c%)
  LOCAL k%,e%
  IF y%<0
    i%=1
    c%=0
    RETURN
  ENDIF
  IF y% DIV h%>=fr%(n%+1)
    i%=n%
    c%=LEN(line$(n%))
    RETURN
  ENDIF
  i%=line_of%(y% DIV h%)
  split(i%)
  k%=y% DIV h%-fr%(i%)
  c%=b%(k%)
  e%=LEN(line$(i%))
  IF k%<nb%-1
    e%=b%(k%+1)-1
  ENDIF
  IF INSTR(line$(i%),CHR$(9))
    WHILE c%<e% AND 4+across%(i%,b%(k%),c%+1)*w%-w% DIV 2<x%
      INC c%
    WEND
  ELSE
    c%=MIN(e%,c%+MAX(0,(x%-4+w% DIV 2) DIV w%))
  ENDIF
RETURN

PROCEDURE show_cursor
  LOCAL x%,y%
  place(cl%,cc%,x%,y%)
  IF x%<=4
    DOCSHOW 0,y%,1,h%
  ELSE
    DOCSHOW x%-1,y%,w%,h%
  ENDIF
RETURN

PROCEDURE cell                        ! the cursor's place again
  LOCAL x%,y%
  place(cl%,cc%,x%,y%)
  REDRAW x%-1,y%,3,h%
RETURN

PROCEDURE lines_again(a%,z%)
  IF a%>z%
    SWAP a%,z%
  ENDIF
  REDRAW 0,fr%(a%)*h%,100000,(fr%(z%+1)-fr%(a%))*h%
RETURN

PROCEDURE status
  LOCAL a$
  a$="Line "+STR$(cl%)+" of "+STR$(n%)+"   "
  IF ml%
    a$=a$+"Selected"
  ELSE
    a$=a$+"Column "+STR$(cc%+1)
  ENDIF
  IF eol%=0
    a$=a$+"   CR/LF"
  ELSE IF eol%=1
    a$=a$+"   LF"
  ELSE
    a$=a$+"   CR"
  ENDIF
  IF wrap!
    a$=a$+"   Wrap"
  ENDIF
  IF a$<>main_status.text$
    main_status.text$=a$
  ENDIF
RETURN

' ---- moving ----

PROCEDURE go(i%,c%)                   ! there, without a selection
  LOCAL a%,z%
  i%=MAX(1,MIN(n%,i%))
  c%=MAX(0,MIN(LEN(line$(i%)),c%))
  a%=ml%
  z%=cl%
  ml%=0
  IF a%
    cl%=i%
    cc%=c%
    lines_again(a%,z%)
    cell
  ELSE
    SWAP cl%,i%
    SWAP cc%,c%
    LOCAL x%,y%
    place(i%,c%,x%,y%)
    REDRAW x%-1,y%,3,h%
    cell
  ENDIF
  show_cursor
RETURN

PROCEDURE ordered(VAR l1%,VAR c1%,VAR l2%,VAR c2%)
  l1%=ml%
  c1%=mc%
  l2%=cl%
  c2%=cc%
  IF ml%>cl% OR (ml%=cl% AND mc%>cc%)
    SWAP l1%,l2%
    SWAP c1%,c2%
  ENDIF
RETURN

FUNCTION in_word!(a$)
  RETURN (a$>="0" AND a$<="9") OR (a$>="A" AND a$<="Z") OR (a$>="a" AND a$<="z") OR a$="_" OR a$>=CHR$(128)
ENDFUNC

PROCEDURE main_click
  LOCAL i%,c%,o%
  want%=-1
  hit(MOUSEX,MOUSEY,i%,c%)
  go(i%,c%)
  IF CLICKS=2                         ! the word
    o%=c%
    WHILE o%>0 AND @in_word!(MID$(line$(i%),o%,1))
      DEC o%
    WEND
    WHILE @in_word!(MID$(line$(i%),c%+1,1))
      INC c%
    WEND
    IF c%>o%
      cell
      ml%=i%
      mc%=o%
      cc%=c%
      lines_again(i%,i%)
    ENDIF
    status
    RETURN
  ENDIF
  WHILE DRAGGING
    hit(MOUSEX,MOUSEY,i%,c%)
    IF i%<>cl% OR c%<>cc%
      IF ml%=0
        cell
        ml%=cl%
        mc%=cc%
      ENDIF
      o%=cl%
      cl%=i%
      cc%=c%
      lines_again(o%,i%)
    ENDIF
  WEND
  IF ml%=cl% AND mc%=cc%
    ml%=0
    cell
  ENDIF
  status
RETURN

PROCEDURE move_rows(d%)
  LOCAL x%,y%,i%,c%,o%
  place(cl%,cc%,x%,y%)
  o%=want%
  IF o%<0
    o%=x%
  ENDIF
  y%=y%+d%*h%
  y%=MAX(0,MIN((fr%(n%+1)-1)*h%,y%))
  hit(o%,y%,i%,c%)
  go(i%,c%)
  want%=o%
RETURN

' ---- changing ----

' Line i% is another one now, from letter c% on
PROCEDURE changed_line(i%,c%)
  LOCAL d%,k%,x%,y%
  split(i%)
  d%=nb%-(fr%(i%+1)-fr%(i%))
  IF LEN(line$(i%))>wide%
    wide%=LEN(line$(i%))+20
    IF wrap!=FALSE
      size
    ENDIF
  ENDIF
  IF d%
    FOR k%=i%+1 TO n%+1
      ADD fr%(k%),d%
    NEXT k%
    size
    REDRAW 0,fr%(i%)*h%,100000,100000
  ELSE IF nb%=1
    place(i%,c%,x%,y%)
    REDRAW x%-1,y%,100000,h%
  ELSE
    REDRAW 0,fr%(i%)*h%,100000,nb%*h%
  ENDIF
  CHANGED
RETURN

' BASIC cannot make an array bigger and keep what is in it
PROCEDURE make_room(k%)
  LOCAL i%
  IF k%<room%
    RETURN
  ENDIF
  room%=k%+k% DIV 4+100
  DIM keep$(n%)
  FOR i%=1 TO n%
    SWAP keep$(i%),line$(i%)
  NEXT i%
  ERASE line$()
  ERASE fr%()
  DIM line$(room%),fr%(room%+1)
  FOR i%=1 TO n%
    SWAP keep$(i%),line$(i%)
  NEXT i%
  ERASE keep$()
RETURN

PROCEDURE add_lines(i%,k%)            ! k% empty ones behind line i%
  LOCAL j%
  make_room(n%+k%+1)
  IF k%=1
    INC n%
    INSERT line$(i%+1)=""
    RETURN
  ENDIF
  FOR j%=n% DOWNTO i%+1
    SWAP line$(j%),line$(j%+k%)
  NEXT j%
  ADD n%,k%
RETURN

PROCEDURE cut_lines(i%,k%)            ! k% lines behind line i% go
  LOCAL j%
  IF k%=1
    DEC n%
    DELETE line$(i%+1)
    RETURN
  ENDIF
  FOR j%=i%+1 TO n%-k%
    SWAP line$(j%),line$(j%+k%)
  NEXT j%
  FOR j%=n%-k%+1 TO n%
    line$(j%)=""
  NEXT j%
  SUB n%,k%
RETURN

PROCEDURE all_new
  layout
  CHANGED
  REDRAW
  show_cursor
RETURN

PROCEDURE erase_selection
  LOCAL l1%,c1%,l2%,c2%
  IF ml%=0
    RETURN
  ENDIF
  ordered(l1%,c1%,l2%,c2%)
  line$(l1%)=LEFT$(line$(l1%),c1%)+MID$(line$(l2%),c2%+1)
  cut_lines(l1%,l2%-l1%)
  ml%=0
  cl%=l1%
  cc%=c1%
  all_new
RETURN

PROCEDURE main_key
  LOCAL k%,a%,s%,o%,a$,page%
  k%=KEYCODE
  a%=k% AND 255
  s%=k% DIV 256
  page%=MAX(1,WINHEIGHT DIV h%-4)
  KEYUSED
  IF s%=&H48
    move_rows(-1)
    status
    RETURN
  ELSE IF s%=&H50
    move_rows(1)
    status
    RETURN
  ELSE IF s%=&H49
    move_rows(-page%)
    status
    RETURN
  ELSE IF s%=&H51
    move_rows(page%)
    status
    RETURN
  ENDIF
  want%=-1
  IF s%=&H4B
    IF cc%>0
      go(cl%,cc%-1)
    ELSE IF cl%>1
      go(cl%-1,LEN(line$(cl%-1)))
    ENDIF
  ELSE IF s%=&H4D
    IF cc%<LEN(line$(cl%))
      go(cl%,cc%+1)
    ELSE IF cl%<n%
      go(cl%+1,0)
    ENDIF
  ELSE IF s%=&H47
    IF a%=0
      go(1,0)
    ELSE
      go(n%,LEN(line$(n%)))
    ENDIF
  ELSE IF s%=&H0E
    IF ml%
      erase_selection
    ELSE IF cc%>0
      line$(cl%)=LEFT$(line$(cl%),cc%-1)+MID$(line$(cl%),cc%+1)
      DEC cc%
      changed_line(cl%,cc%)
      show_cursor
    ELSE IF cl%>1
      o%=LEN(line$(cl%-1))
      line$(cl%-1)=line$(cl%-1)+line$(cl%)
      cut_lines(cl%-1,1)
      DEC cl%
      cc%=o%
      all_new
    ENDIF
  ELSE IF s%=&H53
    IF ml%
      erase_selection
    ELSE IF cc%<LEN(line$(cl%))
      line$(cl%)=LEFT$(line$(cl%),cc%)+MID$(line$(cl%),cc%+2)
      changed_line(cl%,cc%)
      show_cursor
    ELSE IF cl%<n%
      line$(cl%)=line$(cl%)+line$(cl%+1)
      cut_lines(cl%,1)
      all_new
    ENDIF
  ELSE IF a%=13
    erase_selection
    a$=LEFT$(line$(cl%),cc%)
    o%=0
    WHILE MID$(a$,o%+1,1)=" " OR MID$(a$,o%+1,1)=CHR$(9)
      INC o%
    WEND
    add_lines(cl%,1)
    line$(cl%+1)=LEFT$(a$,o%)+MID$(line$(cl%),cc%+1)
    line$(cl%)=a$
    INC cl%
    cc%=o%
    all_new
  ELSE IF a%>=32 OR a%=9
    erase_selection
    line$(cl%)=LEFT$(line$(cl%),cc%)+CHR$(a%)+MID$(line$(cl%),cc%+1)
    INC cc%
    changed_line(cl%,cc%-1)
    show_cursor
  ENDIF
  status
RETURN

' ---- files ----

PROCEDURE main_open
  room%=200
  DIM line$(room%),fr%(room%+1)
  n%=1
  cl%=1
  want%=-1
  wrap!=TRUE
RETURN

' cuts a text into lines, behind line i%; how many it needs is k%
PROCEDURE cut_up(a$,e$,i%)
  LOCAL p%,q%
  p%=1
  q%=INSTR(a$,e$)
  WHILE q%
    line$(i%)=MID$(a$,p%,q%-p%)
    INC i%
    p%=q%+LEN(e$)
    q%=INSTR(a$,e$,p%)
  WEND
  line$(i%)=MID$(a$,p%)
RETURN

FUNCTION how_many%(a$,e$)
  LOCAL q%,k%
  q%=INSTR(a$,e$)
  WHILE q%
    INC k%
    q%=INSTR(a$,e$,q%+LEN(e$))
  WEND
  RETURN k%
ENDFUNC

PROCEDURE main_load
  LOCAL a$,k%,c%
  a$=READFILE$(DOCPATH$)
  eol%=0
  k%=@how_many%(a$,nl$(0))
  IF k%=0
    eol%=1
    k%=@how_many%(a$,nl$(1))
    IF k%=0
      eol%=2
      k%=@how_many%(a$,nl$(2))
      IF k%=0
        eol%=0
      ENDIF
    ENDIF
  ENDIF
  make_room(k%+1)
  n%=k%+1
  cut_up(a$,nl$(eol%),1)
RETURN

PROCEDURE main_save
  LOCAL i%
  OPEN "O",#1,DOCPATH$
  FOR i%=1 TO n%-1
    PRINT #1,line$(i%);nl$(eol%);
  NEXT i%
  PRINT #1,line$(n%);
  CLOSE #1
RETURN

PROCEDURE main_resize
  LOCAL c%
  c%=MAX(8,(WINWIDTH-8) DIV w%)
  IF c%<>cols%
    cols%=c%
    layout
    REDRAW
  ENDIF
  status
RETURN

PROCEDURE main_front
  IF n%>0 AND cols%>0 AND ml%=0
    cell
  ENDIF
RETURN

' ---- the menu ----

PROCEDURE m_wrap
  wrap!=NOT wrap!
  layout
  REDRAW
  show_cursor
  status
RETURN

PROCEDURE m_crlf
  eol%=0
  CHANGED
  status
RETURN

PROCEDURE m_lf
  eol%=1
  CHANGED
  status
RETURN

PROCEDURE m_cr
  eol%=2
  CHANGED
  status
RETURN

FUNCTION selected$
  LOCAL l1%,c1%,l2%,c2%,i%,a$
  IF ml%=0
    RETURN ""
  ENDIF
  ordered(l1%,c1%,l2%,c2%)
  IF l1%=l2%
    RETURN MID$(line$(l1%),c1%+1,c2%-c1%)
  ENDIF
  a$=MID$(line$(l1%),c1%+1)
  FOR i%=l1%+1 TO l2%-1
    a$=a$+nl$(0)+line$(i%)
  NEXT i%
  RETURN a$+nl$(0)+LEFT$(line$(l2%),c2%)
ENDFUNC

PROCEDURE m_copy
  IF ml%
    WRITEFILE "C:\CLIPBRD\SCRAP.TXT",@selected$
  ENDIF
RETURN

PROCEDURE m_cut
  m_copy
  erase_selection
  status
RETURN

PROCEDURE m_paste
  LOCAL a$,z$,k%
  IF NOT EXIST("C:\CLIPBRD\SCRAP.TXT")
    RETURN
  ENDIF
  a$=READFILE$("C:\CLIPBRD\SCRAP.TXT")
  erase_selection
  k%=@how_many%(a$,nl$(0))
  z$=MID$(line$(cl%),cc%+1)
  a$=LEFT$(line$(cl%),cc%)+a$
  add_lines(cl%,k%)
  cut_up(a$,nl$(0),cl%)
  ADD cl%,k%
  cc%=LEN(line$(cl%))
  line$(cl%)=line$(cl%)+z$
  all_new
  status
RETURN

PROCEDURE m_all
  ml%=1
  mc%=0
  cl%=n%
  cc%=LEN(line$(n%))
  IF n%=1 AND cc%=0
    ml%=0
  ENDIF
  REDRAW
  status
RETURN

PROCEDURE find_it
  LOCAL i%,k%,p%,a$
  a$=UPPER$(last$)
  p%=cc%+1
  i%=cl%
  FOR k%=0 TO n%
    p%=INSTR(UPPER$(line$(i%)),a$,p%)
    IF p%
      go(i%,p%-1)
      ml%=i%
      mc%=p%-1
      cc%=p%-1+LEN(a$)
      show_cursor
      lines_again(i%,i%)
      status
      RETURN
    ENDIF
    p%=1
    INC i%
    IF i%>n%
      i%=1
    ENDIF
  NEXT k%
  SAY last$+" is not in this text."
RETURN

PROCEDURE replace_all(b$)
  LOCAL i%,p%,k%,a$
  a$=UPPER$(last$)
  FOR i%=1 TO n%
    p%=INSTR(UPPER$(line$(i%)),a$)
    WHILE p%
      line$(i%)=LEFT$(line$(i%),p%-1)+b$+MID$(line$(i%),p%+LEN(a$))
      INC k%
      p%=INSTR(UPPER$(line$(i%)),a$,p%+LEN(b$))
    WEND
  NEXT i%
  ml%=0
  cc%=0
  IF k%
    all_new
  ENDIF
  status
  SAY STR$(k%)+" replaced"
RETURN

PROCEDURE m_find
  LOCAL r%
  r%=find.ask
  IF r%=0 OR find_text.text$=""
    RETURN
  ENDIF
  last$=find_text.text$
  IF r%=5
    find_it
  ELSE
    replace_all(find_with.text$)
  ENDIF
RETURN

PROCEDURE m_next
  IF last$=""
    m_find
  ELSE
    find_it
  ENDIF
RETURN

PROCEDURE m_goto
  LOCAL a$
  a$=ASKTEXT$("Go to line:",STR$(cl%))
  IF VAL(a$)>0
    go(VAL(a$),0)
    status
  ENDIF
RETURN
