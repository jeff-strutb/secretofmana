; Held pictures made of a chain of pieces, which come out one a frame and are drawn in again.

; @routine C2:AB54 ObjectHeldDoubleTurned
; WHAT IT DOES: Makes a list of the held pieces twice, first turned over both ways, then as
; they are.
; HOW: Copies the pieces two times to $C000 on. In the first copy each place, 112 dots at
; most, is turned to the other side and the flips of the tile are changed.
; WAITS: no.
; Entry: the object's record, the address of its pieces; their number in $02. Exit: twice
; the number in $02; the address of the list and its low byte.
    %at($C2AB54, $C2AB54)
ObjectHeldDoubleTurned:
    rep #$20
    txa
    lsr a
    tax
    phx
    phy
    jsr.w ObjectHeldCopyPieces
    ply
    jsr.w ObjectHeldCopyPieces
    plx
    phx
    sep #$20
    lda.b scratch_c
    asl.b scratch_c
.L1:
    pha
    lda.w object_held_sprites,x
    bmi .L2
    cmp.b #$71
    bcc .L2
    lda.b #$70
.L2:
    clc
    adc.b #$0F
    eor.b #$FF
    sta.w object_held_sprites,x
    lda.w object_held_sprites+1,x
    bmi .L3
    cmp.b #$71
    bcc .L3
    lda.b #$70
.L3:
    clc
    adc.b #$0F
    eor.b #$FF
    sta.w object_held_sprites+1,x
    lda.w object_held_sprites+3,x
    eor.b #$C0
    sta.w object_held_sprites+3,x
    inx
    inx
    inx
    inx
    pla
    dec a
    bne .L1
    rep #$20
    pla
    ora.w #$C000
    tax
    rtl

; @routine C2:ABA9 ObjectHeldCopyPieces
; WHAT IT DOES: Copies pieces of a picture to the list at $C000.
; HOW: Four bytes for each.
; WAITS: no.
; Entry: the place in the list, the address of the pieces; their number in $02, not 0.
; Exit: the place after them.
    %at($C2ABA9, $C2ABA9)
ObjectHeldCopyPieces:
    rep #$20
    lda.b scratch_c
    and.w #$00FF
.L1:
    pha
    lda.w scratch_a,y
    sta.w object_held_sprites,x
    lda.w scratch_c,y
    sta.w held_glide_sums,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    pla
    dec a
    bne .L1
    rts

; @routine C2:ABCA ObjectHeldChainStart
; WHAT IT DOES: Reads the places of a whole chain of pieces and shows the first.
; HOW: The picture begins with the number of pieces, then two bytes for each, down and
; across. Each gets its flips and a tile; ten tiles, two wide and two high, follow each
; other, and the eleventh piece has the first tile again. Every other row of tiles is left
; out, as it holds the lower halves.
; WAITS: no.
; Entry: the object's record, also in $14; the picture in $10, flips in $02, $01 empty,
; bit 6 of $05 for places in single dots, where it is held in $0A and $0B, tile and
; attributes in $0C and $0D. Exit: as the first step of the chain leaves it.
    %at($C2ABCA, $C2ABCA)
ObjectHeldChainStart:
    sep #$20
    lda.b #$0A
    sta.b scratch_e
    rep #$20
    lda.b [work_a]
    inc.b work_a
    and.w #$003F
    sta.w object_held_motion,x
    tay
    txa
    lsr a
    tax
.L1:
    rep #$20
    lda.b [work_a]
    inc.b work_a
    inc.b work_a
    sep #$20
    xba
    asl a
    ror.b scratch_b
    xba
    asl a
    ror.b scratch_b
    cmp.b #$80
    bcc .L3
    bit.b scratch_f
    bvs .L2
    ror a
.L2:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bmi .L5
    bpl .L6
.L3:
    bit.b scratch_f
    bvs .L4
    lsr a
.L4:
    clc
    adc.b scratch_k+1
    bit.b scratch_c
    bpl .L6
.L5:
    clc
    adc.b #$0F
    eor.b #$FF
.L6:
    xba
    bpl .L8
    bit.b scratch_f
    bvs .L7
    sec
    ror a
.L7:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvs .L10
    bvc .L11
.L8:
    bit.b scratch_f
    bvs .L9
    lsr a
.L9:
    clc
    adc.b scratch_k
    bit.b scratch_c
    bvc .L11
.L10:
    clc
    adc.b #$0F
    eor.b #$FF
.L11:
    rep #$20
    sta.w object_held_sprites,x
    sep #$20
    lda.b scratch_b
    eor.b scratch_c
    and.b #$C0
    ora.b scratch_n
    sta.w object_held_sprites+3,x
    lda.b scratch_m
    sta.w held_glide_sums,x
    clc
    adc.b #$02
    bit.b #$10
    beq .L12
    adc.b #$10
    bcc .L12
    inc.b scratch_n
.L12:
    sta.b scratch_m
    dec.b scratch_e
    bne .L14
    lda.b #$0A
    sta.b scratch_e
    rep #$20
    lda.b scratch_m
    sec
    sbc.w #$0024
    bit.w #$0010
    beq .L13
    sbc.w #$0010
.L13:
    sta.b scratch_m
    sep #$20
.L14:
    inx
    inx
    inx
    inx
    dey
    beq .L15
    brl .L1
.L15:
    ldx.b object_now
    rep #$20
    sep #$20
    stz.w object_weapon_size,x
    stz.w object_weapon_size+1,x
    lda.w object_held_motion,x
    sta.w object_chain_left,x
    stz.w object_chain_next,x
    stz.w object_chain_shown,x
    stz.w second_shot_target,x
    lda.b #$40
    sta.w object_held_motion,x
    jsr.w ObjectHeldChainStep
    rtl

; @routine C2:ACA8 ObjectHeldChainStepFar
; WHAT IT DOES: Moves a chain of pieces on by a frame, for callers in another bank.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the object's record, a value to hand on. Exit: as ObjectHeldChainStep.
    %at($C2ACA8, $C2ACA8)
ObjectHeldChainStepFar:
    jsr.w ObjectHeldChainStep
    rtl

; @routine C2:ACAC ObjectHeldChainStep
; WHAT IT DOES: Lets one more piece of the chain come out, or draws it in by one.
; HOW: While pieces are to come, the next one replaces the oldest of the ten shown. After
; that one is shown less each frame: the last ones that came out are written anew, from
; the first place on. At none the movement and the picture are over.
; WAITS: no.
; Entry: a value whose high byte is handed on, the object's record, a value to hand on.
; Exit: a value whose high byte counts; the place in the waiting pieces, or the value.
    %at($C2ACAC, $C2ACAC)
ObjectHeldChainStep:
    sep #$20
    lda.w object_chain_left,x
    bne .L1
    brl .L4
.L1:
    rep #$20
    txa
    lsr a
    sta.b scratch_a
    lda.w object_chain_next,x
    and.w #$00FF
    ora.b scratch_a
    tay
    phx
    stx.b scratch_a
    lda.w second_shot_target,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w #$00D0
    ora.b scratch_a
    tax
    lda.w object_held_sprites,y
    sta.w object_state,x
    lda.w held_glide_sums,y
    sta.w object_x,x
    plx
    sep #$20
    lda.w object_chain_next,x
    clc
    adc.b #$04
    sta.w object_chain_next,x
    lda.w second_shot_target,x
    inc a
    cmp.b #$0A
    bcc .L2
    lda.b #$00
.L2:
    sta.w second_shot_target,x
    lda.w object_chain_shown,x
    inc a
    cmp.b #$0B
    bcc .L3
    lda.b #$0A
.L3:
    sta.w object_chain_shown,x
    dec.w object_chain_left,x
    rts
.L4:
    lda.w object_chain_shown,x
    dec a
    sta.w object_chain_shown,x
    bne .L5
    stz.w object_held_motion,x
    stz.w object_held_pieces,x
    rts
.L5:
    pha
    stx.b scratch_a
    asl a
    asl a
    sta.b scratch_a
    lda.w object_chain_next,x
    sec
    sbc.b scratch_a
    sta.b scratch_a
    lsr.b scratch_b
    ldy.b scratch_a
    pla
    rep #$20
    and.w #$00FF
    phx
.L6:
    pha
    lda.w object_held_sprites,y
    sta.w object_held_list_made,x
    lda.w held_glide_sums,y
    sta.w object_held_list_made+2,x
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    pla
    dec a
    bne .L6
    plx
    rts
