; Doors into the effects' code for the other banks, and the small steps right behind them.

; @routine C1:8000 EventDoorStart
; WHAT IT DOES: Door for other banks to C1:E753, which starts an event or goes through a door by number.
; HOW: A jump.
; WAITS: no.
; Entry: the number and y, handed on. Exit: what C1:E753 hands back.
    %at($C18000, $C18000)
EventDoorStart:
    jmp.w EventStartFromActor

; @routine C1:8003 EffectDoorObjectOrder
; WHAT IT DOES: Door for other banks to C1:CB12, which carries out one order of the animation scripts for
; an object.
; HOW: A jump.
; WAITS: no.
; Entry: the order and the object's record. Exit: what C1:CB12 hands back.
    %at($C18003, $C18003)
EffectDoorObjectOrder:
    jmp.w ObjectColoursOrder

; @routine C1:8009 EffectDoorUnpackTiles
; WHAT IT DOES: Door for other banks to C1:C583, which opens packed sprite tiles out.
; HOW: A jump.
; WAITS: no.
; Entry: a, x and y as C1:C583 takes them. Exit: nothing.
    %at($C18009, $C18009)
EffectDoorUnpackTiles:
    jmp.w ObjectTilesUnpackBySet

; @routine C1:800C EffectDoorHoldAnimation
; WHAT IT DOES: Door for other banks to EffectHoldAnimation. Nothing found uses it.
; HOW: A jump.
; WAITS: no.
; Entry: the animation and the object's record. Exit: nothing.
    %at($C1800C, $C1800C)
EffectDoorHoldAnimation:
    jmp.w EffectHoldAnimation

; @routine C1:800F EffectDoorCastSpell
; WHAT IT DOES: Door for other banks to EffectCastSpell.
; HOW: A jump.
; WAITS: no.
; Entry: the caster's record and y, handed on. Exit: what EffectCastSpell hands back.
    %at($C1800F, $C1800F)
EffectDoorCastSpell:
    jmp.w EffectCastSpell

; @routine C1:8012 EffectDoorScreenCall
; WHAT IT DOES: Door for other banks to EffectScreenCall. Nothing found uses it.
; HOW: A jump.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C18012, $C18012)
EffectDoorScreenCall:
    jmp.w EffectScreenCall

; @routine C1:8015 EffectShowNumber
; WHAT IT DOES: Shows a number over an object's head, for code of other banks.
; HOW: Sets direct page and data bank to those of this code. Does nothing while bit 7 of $F1 is set. Else
; the row of colours goes to the object's record, $E061 of it is set to 1, the number goes to $1E and
; EffectNumberStart does the rest.
; WAITS: for a hero until the vertical blank interrupt has cleared bit 1 of $EC.
; Entry: the row of colours for the number, the object's record, the number. Exit: the
; number itself while halted, else what EffectNumberStart leaves in y; nobody needs it.
    %at($C18015, $C18015)
EffectShowNumber:
    jmp.w .L1
.L1:
    php
    phd
    phb
    sep #$20
    xba
    lda.b #$00
    pha
    pha
    pld
    bit.b hold_marks
    bmi .L2
    lda.b #$7E
    pha
    plb
    xba
    sta.w object_effect_colours,x
    lda.b #$01
    sta.w object_missiles_fly,x
    sty.b work_o
    jsr.w EffectNumberStart
.L2:
    plb
    pld
    plp
    rtl

; @routine C1:803D EffectScreenCall
; WHAT IT DOES: Calls C0:CB8C with direct page and data bank 0, for code that has them elsewhere.
; HOW: Saves both, sets them, calls, and puts them back.
; WAITS: as C0:CB8C does.
; Entry: nothing. Exit: nothing.
    %at($C1803D, $C1803D)
EffectScreenCall:
    php
    phb
    phd
    rep #$20
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    jsl low(MapPictureRedrawFar)
    pld
    plb
    plp
    rtl

; @routine C1:8052 EffectHoldAnimation
; WHAT IT DOES: Stops an object and puts it into an animation it stays in.
; HOW: Sets the animation and stops its speed, lets C1:CA6C end what the object was at, and marks it busy
; with $40 in $E01C and $80 in $E064 of its record. C1:CA6C hands a high byte of A and a Y through that
; have no use here.
; WAITS: no.
; Entry: the animation and the object's record. Exit: nothing.
    %at($C18052, $C18052)
EffectHoldAnimation:
    php
    phy
    sep #$20
    sta.w object_animation,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    jsr.w ObjectBringToRest
    lda.b #$40
    sta.w object_deed,x
    lda.b #$80
    sta.w object_order_done,x
    ply
    plp
    rtl

; @routine C1:806F EffectCastSpell
; WHAT IT DOES: Has an actor cast its spell at once, for code of other banks.
; HOW: Sets data bank and direct page, prepares the spell and lets it go without the time of
; gathering between.
; WAITS: no.
; Entry: the caster's record and y, handed on. Exit: a and y as the last step leaves them, and the low
; byte of the record.
    %at($C1806F, $C1806F)
EffectCastSpell:
    php
    phb
    phd
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0000
    tcd
    jsr.w MagicSpellGather
    jsl low(MagicSpellLetGo)
    pld
    plb
    plp
    rtl
