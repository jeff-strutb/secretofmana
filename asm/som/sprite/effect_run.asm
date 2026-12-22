; Spell effects: a whole effect from its start to its end.
; 
; The record of a running effect is $2E bytes:
; +0 up to four parts of 8 bytes: the target's number, the part's own record, the routine
; that moves the part and the one that ends it; the last is for the pictures
; +32 and +34 place of the start, line and across   +36 direction   +37 which effect
; +38 a flag from the direct page   +39 how many targets   +40 the caster's record
; +42 how many frames at most   +44 not 0 if the effect is to be shown once more

; @routine C1:397D EffectDirection
; WHAT IT DOES: Gives an effect the direction its caster looks in.
; HOW: Bit 6 stands for up and down, bit 7 for up or left.
; WAITS: no.
; Entry: the actor's record. Exit: the two bits.
    %at($C1397D, $C1397D)
EffectDirection:
    phd
    php
    rep #$20
    sep #$20
    lda.w actor_facing,y
    beq .L1
    cmp.b #$01
    beq .L2
    cmp.b #$02
    beq .L3
    lda.b #$80
    bra .L4
.L1:
    lda.b #$C0
    bra .L4
.L2:
    lda.b #$40
    bra .L4
.L3:
    lda.b #$00
.L4:
    plp
    pld
    rts

; @routine C1:39A1 EffectKeepVideoMemory
; WHAT IT DOES: Saves the part of video memory that the effects draw over.
; HOW: Takes $380 bytes and puts six blocks of tiles on the list of transfers, from the table
; at DC:FC6A.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: nothing. Exit: nothing.
    %at($C139A1, $C139A1)
EffectKeepVideoMemory:
    phd
    php
    rep #$20
    ldx.w #$0380
    jsr.w EffectMemoryTake
    stx.w effect_kept_tiles
    ldy.w #$FC6A
    lda.w #$0006
    jsr.w EffectSendPictures
    plp
    pld
    rts

; @routine C1:39BA EffectRestoreVideoMemory
; WHAT IT DOES: Brings back the part of video memory that the effects drew over.
; HOW: The same six blocks of tiles the other way, from the table at DC:FC7C.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: nothing. Exit: nothing.
    %at($C139BA, $C139BA)
EffectRestoreVideoMemory:
    phd
    php
    rep #$20
    ldx.w effect_kept_tiles
    ldy.w #$FC7C
    lda.w #$0006
    jsr.w EffectSendPictures
    plp
    pld
    rts

; @routine C1:39CD EffectOpen
; WHAT IT DOES: Gets everything ready for a spell effect and fills in its record.
; HOW: Opens the work RAM, the picture registers, the palettes, the list of transfers and the
; effects' own vertical blank, and saves video memory. The spell decides which of the seven
; effects it is; for any other the record is given back. Up to three targets are taken over,
; and the effect starts 20 dots in front of the caster.
; WAITS: no.
; Entry: the caster's record. Exit: the effect's record, or 0 if the spell has no effect.
    %at($C139CD, $C139CD)
EffectOpen:
    phd
    php
    rep #$20
    phx
    lda.w #$8438
    sec
    sbc.w #$8200
    tax
    jsr.w EffectMemoryOpen
    jsr.w EffectRegistersOpen
    jsr.w EffectPalettesOpen
    jsr.w EffectQueueOpen
    lda.w #$0002
    jsr.w EffectQueueTakeRecord
    stz.w record_head+4,x
    stz.w record_head+10,x
    rep #$20
    lda.w #$0600
    sta.w record_head+2,x
    lda.w #$0018
    sta.w record_head+5,x
    jsr.w EffectQueueAdd
    jsr.w EffectBlankTake
    jsr.w EffectKeepVideoMemory
    sep #$20
    ldx.w #$002E
    lda.b #$00
    jsr.w EffectMemoryTakeFilled
    lda.l bank0(object_tiles_flip)+1
    and.b #$08
    sta.w effect_palette_flag,x
    ply
    lda.w actor_spell,y
    cmp.b #$0C
    beq .L1
    cmp.b #$0D
    beq .L2
    cmp.b #$24
    beq .L3
    cmp.b #$25
    beq .L4
    cmp.b #$10
    beq .L5
    cmp.b #$1F
    beq .L6
    cmp.b #$28
    beq .L7
    jsr.w EffectMemoryGive
    ldx.w #$0000
    bra .L12
.L1:
    lda.b #$00
    bra .L8
.L2:
    lda.b #$01
    bra .L8
.L3:
    lda.b #$02
    bra .L8
.L4:
    lda.b #$03
    bra .L8
.L5:
    lda.b #$04
    bra .L8
.L6:
    lda.b #$05
    bra .L8
.L7:
    lda.b #$06
    bra .L8
.L8:
    sta.w effect_number,x
    jsr.w EffectDirection
    sta.w effect_heading,x
    lda.w actor_spell_target_1,y
    dec a
    sta.w record_head,x
    inc.w effect_target_count,x
    lda.w actor_spell_target_2,y
    beq .L9
    dec a
    sta.w record_head+8,x
    inc.w effect_target_count,x
    lda.w actor_spell_target_3,y
    beq .L9
    dec a
    sta.w actor_facing,x
    inc.w effect_target_count,x
.L9:
    rep #$20
    lda.w actor_x,y
    sta.w actor_y,x
    lda.w actor_y,y
    sta.w actor_x,x
    tya
    sta.w effect_caster,x
    ldy.w #$0014
    lda.w effect_heading,x
    bit.w #$0080
    beq .L10
    ldy.w #$FFEC
.L10:
    bit.w #$0040
    beq .L11
    tya
    clc
    adc.w actor_x,x
    sta.w actor_x,x
    bra .L12
.L11:
    tya
    clc
    adc.w actor_y,x
    sta.w actor_y,x
.L12:
    plp
    pld
    rts

; @routine C1:3AC5 EffectClose
; WHAT IT DOES: Ends a showing of a spell effect, and the effect with it unless it is to be
; shown once more.
; HOW: Calls the routine that ends each of the four parts and clears the part. If the effect
; asks for another showing its record is kept. Else the record is given back, video memory is
; brought back and the vertical blank goes to the game again. The routines are reached with
; a return to their address in the effect's record.
; WAITS: for a vertical blank or two at the end of the effect, and as the parts' ends do.
; Entry: the effect's record, or 0 if there was no effect. Exit: the record for another
; showing, or 0.
    %at($C13AC5, $C13AC5)
EffectClose:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    cpx.w #$0000
    beq .L3
    stx.b fp+3
    lda.w #$0004
    sta.b fp+1
    clc
    txa
    adc.w #$0000
    tax
.L1:
    stx.b fp+5
    lda.w record_head+6,x
    beq .L2
    pea.w $3AF4
    txy
    ldx.w record_head+2,y
    ldy.b fp+3
    dec a
    pha
    rts
.L2:
    ldx.b fp+5
    stz.w record_head+4,x
    stz.w record_head+2,x
    stz.w record_head+6,x
    clc
    txa
    adc.w #$0008
    tax
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    lda.w effect_once_more,x
    bne .L4
    ldx.b fp+3
    jsr.w EffectMemoryGive
    jsr.w EffectWaitBlank
.L3:
    jsr.w EffectRestoreVideoMemory
    jsr.w EffectWaitBlank
    jsr.w EffectBlankGive
    ldx.w #$0000
.L4:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:3B3C EffectRun
; WHAT IT DOES: Shows a whole spell effect, from the opening to the end; the game stands still
; meanwhile.
; HOW: The effect's own start fills in the four parts of the record. Each frame the parts are
; moved on; a part answers with a low byte of $FF while it has more to show and 0 when it is
; over. It ends when all are, or after as many frames as the start asked for, 0 meaning
; 65536. An effect that asks for it is started once more. For a spell without an effect all
; that was opened is closed at once.
; WAITS: for a vertical blank each frame.
; Entry: the caster's record, of which bits 9 to 12 count. Exit: nothing.
    %at($C13B3C, $C13B3C)
EffectRun:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$000A
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    and.w #$1E00
    clc
    adc.w #$E000
    tax
    jsr.w EffectOpen
    cpx.w #$0000
    beq .L6
    stx.b fp+3
.L1:
    jsr.w EffectWaitBlank
    ldx.b fp+3
    lda.w effect_number,x
    and.w #$00FF
    asl a
    txy
    tax
    jsr.w (EffectDoorOpenTable,x)
    ldx.b fp+3
    lda.w effect_frames_most,x
    sta.b fp+1
    jsr.w EffectWaitBlank
.L2:
    ldx.b fp+3
    lda.w #$00FF
    sta.b fp+9
    lda.w #$0004
    sta.b fp+7
    txa
    clc
    adc.w #$0000
.L3:
    sta.b fp+5
    tay
    lda.w record_head+4,y
    beq .L4
    pea.w $3B9F
    ldx.w record_head+2,y
    dec a
    pha
    rts
.L4:
    eor.w #$00FF
    and.b fp+9
    sta.b fp+9
    lda.b fp+5
    clc
    adc.w #$0008
    dec.b fp+7
    bne .L3
    jsr.w EffectWaitBlank
    lda.b fp+9
    and.w #$00FF
    bne .L5
    dec.b fp+1
    bne .L2
.L5:
    ldx.b fp+3
.L6:
    jsr.w EffectClose
    cpx.w #$0000
    bne .L1
    plb
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; The jump table of EffectRun.
    %at($C13B2E, $C13B2E)
EffectDoorOpenTable:
    dw lo16(EffectDoorKind0Open)
    dw lo16(EffectDoorStarOpen)
    dw lo16(EffectDoorKind2Open)
    dw lo16(EffectDoorKind3Open)
    dw lo16(EffectDoorKind4Open)
    dw lo16(EffectDoorStarOpen)
    dw lo16(EffectDoorKind6Open)
