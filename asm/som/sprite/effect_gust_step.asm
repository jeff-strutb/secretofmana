; Spell effects: one frame of the pieces that fly past the target from the right. Their record
; is described where it is made.

; @routine D3:FE71 EffectGustMove
; WHAT IT DOES: Moves and draws all pieces that are under way.
; HOW: A piece shows its four pictures in turn, four frames each, from DC:FE82. Its place across
; is a word with a fraction. One that is 8 dots past the left edge is taken out; its sprite stays
; where it was drawn last, off the screen.
; WAITS: no.
; Entry: the record of the pieces. Exit: how many are under way.
    %at($D3FE71, $D3FE71)
EffectGustMove:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stz.b fp+3
    lda.w #$0014
    sta.b fp+1
.L1:
    lda.w record_head+12,x
    inc a
    beq .L6
    dec.w record_head+14,x
    bne .L3
    cmp.w #$0004
    bcc .L2
    lda.w #$0000
.L2:
    sta.w record_head+12,x
    lda.w #$0004
    sta.w record_head+14,x
.L3:
    lda.w record_head+12,x
    asl a
    and.w #$00FF
    clc
    adc.w #$FE82
    sec
    sbc.w #$F800
    txy
    phx
    tax
    lda.w record_head+2,y
    pha
    sep #$20
    lda.w record_head+10,y
    clc
    adc.w record_head+6,y
    sta.w record_head+6,y
    rep #$20
    lda.w record_head+4,y
    adc.w record_head+8,y
    pha
    sta.w record_head+4,y
    clc
    adc.w #$0008
    bpl .L4
    lda.w #$FFFF
    sta.w record_head+12,y
    bra .L5
.L4:
    inc.b fp+3
    jsl EffectDoorPieceDraw
.L5:
    ply
    ply
    plx
.L6:
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+1
    bne .L1
    lda.b fp+3
    sep #$20
    sta.b 4,s
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:FEFB EffectGustSend
; WHAT IT DOES: Sends the next piece out from the right edge of the screen.
; HOW: The pieces are used in turn; if the next is still under way nothing is sent. It starts 16
; dots off the screen, up to 32 dots above or below the target, 1 to 2 dots a frame to the left.
; The random number for the whole part of the speed has the limit 1, so it is always 0. The
; next follows in 4 to 35 frames. The last of the 20 starts further off by a distance that is
; 16 times as long for each target that comes to its last piece, and flies at 2 dots a frame.
; WAITS: no.
; Entry: the record of the pieces. Exit: the same record.
    %at($D3FEFB, $D3FEFB)
EffectGustSend:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    stx.b fp+1
    lda.w actor_script_pos,x
    inc a
    cmp.w #$0014
    bcc .L1
    lda.w #$0000
.L1:
    sta.w actor_script_pos,x
    sep #$20
    xba
    lda.b #$10
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    clc
    adc.b fp+1
    tay
    lda.w record_head+12,y
    inc a
    bne .L2
    sta.w record_head+12,y
    lda.w #$0110
    sta.w record_head+4,y
    lda.w #$0001
    sta.w record_head+14,y
    sty.b fp+3
    sep #$20
    lda.b #$00
    jsl EffectDoorRandomBelow
    ldy.b fp+3
    sta.w record_head+10,y
    lda.b #$01
    jsl EffectDoorRandomBelow
    rep #$20
    ldy.b fp+3
    clc
    adc.w #$0001
    eor.w #$FFFF
    sta.w record_head+8,y
    lda.w #$0040
    jsl EffectDoorRandomBelow
    sec
    sbc.w #$0020
    ldx.b fp+1
    ldy.b fp+3
    clc
    adc.w actor_order,x
    sta.w record_head+2,y
    lda.w #$0020
    jsl EffectDoorRandomBelow
    clc
    adc.w #$0004
    ldx.b fp+1
    sta.w actor_kept_x,x
    dec.w actor_script_counters,x
    bne .L2
    stz.w actor_kept_x,x
    ldy.b fp+3
    lda.w gust_last_distance
    clc
    adc.w #$0110
    sta.w record_head+4,y
    lda.w gust_last_distance
    asl a
    asl a
    asl a
    asl a
    sta.w gust_last_distance
    lda.w #$0000
    sta.w record_head+10,y
.L2:
    ldx.b fp+1
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:FFB9 EffectGustStepFar
; WHAT IT DOES: Far door to one frame of the pieces that fly past.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the record of the pieces. Exit: 0 when all is over, else $FFFF.
    %at($D3FFB9, $D3FFB9)
EffectGustStepFar:
    jsr.w EffectGustStep
    rtl

; @routine D3:FFBD EffectGustStep
; WHAT IT DOES: One frame of the pieces that fly past a target.
; HOW: When the wait has run out the next one is sent; if it cannot be, that is tried again in the
; next frame. Then all are moved. It is over when none is left to send and none is under way.
; WAITS: no.
; Entry: the record of the pieces. Exit: 0 when all is over, else $FFFF.
    %at($D3FFBD, $D3FFBD)
EffectGustStep:
    phd
    php
    rep #$20
    dec.w actor_kept_x,x
    bne .L1
    lda.w #$0001
    sta.w actor_kept_x,x
    jsr.w EffectGustSend
.L1:
    phx
    jsr.w EffectGustMove
    plx
    clc
    adc.w actor_script_counters,x
    beq .L2
    lda.w #$FFFF
.L2:
    plp
    pld
    rts
