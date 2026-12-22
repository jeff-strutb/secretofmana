; What a hero holds, moved smoothly: its pieces glide from one picture to the next.

; @routine C2:A407 ObjectHeldGlideStep
; WHAT IT DOES: Moves each piece of the held picture one frame on towards its next place.
; HOW: Adds the whole dots, then gathers the parts of a dot in a sum; when the sum
; reaches the number of frames, that is taken off and the piece moves one dot more.
; WAITS: no.
; Entry: the object's record. Exit: half its offset, plus 4 for each piece.
    %at($C2A407, $C2A407)
ObjectHeldGlideStep:
    rep #$20
    phx
    txa
    lsr a
    tay
    lda.w object_shot_lists,y
    sta.b scratch_i
    sep #$20
    lda.b scratch_i
    bne .L1
    plx
    rtl
.L1:
    lda.w object_held_sprites,y
    clc
    adc.w object_held_list_made,x
    sta.w object_held_list_made,x
    lda.w object_held_sprites+1,y
    clc
    adc.w object_held_list_made+1,x
    sta.w object_held_list_made+1,x
    lda.w held_glide_sums,y
    clc
    adc.w held_glide_parts,y
    cmp.b scratch_i+1
    bcc .L3
    sbc.b scratch_i+1
    sta.w held_glide_sums,y
    lda.w held_glide_ways,y
    bmi .L2
    inc.w object_held_list_made,x
    bra .L4
.L2:
    dec.w object_held_list_made,x
    bra .L4
.L3:
    sta.w held_glide_sums,y
.L4:
    lda.w object_held_sprites+3,y
    clc
    adc.w object_held_sprites+51,y
    cmp.b scratch_i+1
    bcc .L6
    sbc.b scratch_i+1
    sta.w object_held_sprites+3,y
    lda.w object_held_sprites+49,y
    bmi .L5
    inc.w object_held_list_made+1,x
    bra .L7
.L5:
    dec.w object_held_list_made+1,x
    bra .L7
.L6:
    sta.w object_held_sprites+3,y
.L7:
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    dec.b scratch_i
    bne .L1
    plx
    rtl

; @routine C2:A480 ObjectHeldStart
; WHAT IT DOES: Begins the movement of a held picture to the next step of its animation.
; HOW: Where $E110 of the record is below 5 a glide is worked out. Else the picture is a
; chain of pieces: it begins to draw itself in, from four pieces less than it has.
; WAITS: no.
; Entry: a value whose high byte is handed on, another to hand on; the object's record in
; $14. Exit: a value whose high byte counts, the record, the other value.
    %at($C2A480, $C2A480)
ObjectHeldStart:
    ldx.b object_now
    lda.w shot_kind,x
    cmp.b #$05
    bcs .L1
    jsr.w ObjectHeldPlanGlide
    ldx.b object_now
    rtl
.L1:
    stz.w object_frame_time,x
    lda.b #$40
    sta.w object_held_motion,x
    lda.w object_held_pieces,x
    sec
    sbc.b #$04
    bpl .L2
    lda.b #$00
.L2:
    sta.w object_chain_shown,x
    rtl

; @routine C2:A4A5 ObjectHeldPlanGlide
; WHAT IT DOES: Looks up where the pieces of a held picture stand in the next step of the
; animation, and plans how they glide there.
; HOW: Reads the script in bank $D1 past its orders to the next step, finds the picture
; for it and steps over its tiles to the places. These first go to $C000 on; then each
; way is divided by the frames of the step, five for each and five more. If the picture
; now held has more pieces than the next, the next one's places are matched to the last
; of them, and the first ones are given the place they have. An original bug: the ways
; are still worked out for the first pieces, as many as the smaller number, so the last
; ones keep places where ways should be. And with no piece held the loop runs 256 times.
; At the end of the script it ends at once, through the routine that looks at the order.
; WAITS: no.
; Entry: the object's record, a value to hand on. Exit: a value whose high byte counts,
; and one that nobody needs.
    %at($C2A4A5, $C2A4A5)
ObjectHeldPlanGlide:
    rep #$20
    lda.w #$00D1
    sta.b scratch_c
    lda.w object_effect_script,x
    sta.b scratch_a
.L1:
    sep #$20
    lda.b [scratch_a]
    bpl .L2
    jsr.w ObjectHeldScriptSkip
    bra .L1
.L2:
    rep #$20
    lda.b [scratch_a]
    sep #$20
    asl a
    sta.b scratch_i
    xba
    rep #$20
    and.w #$00FF
    asl a
    adc.w object_held_list,x
    sta.b work_a
    lda.b [work_a]
    sta.b work_a
    sep #$20
    stz.b scratch_b
    lda.b [work_a]
    sta.b scratch_e
    asl a
    asl a
    sta.b scratch_f
    lda.b scratch_e
    and.b #$0F
    sta.b scratch_k
    bne .L3
    rts
.L3:
    asl a
    asl a
    rep #$20
    and.w #$00FF
    tax
    inc.b work_a
.L4:
    lda.b [work_a]
    bit.w #$0080
    bne .L5
    inc.b work_a
    dex
    bne .L4
    beq .L9
.L5:
    inc.b work_a
    inc.b work_a
    bit.w #$0040
    beq .L7
    and.w #$003F
    tay
.L6:
    dex
    beq .L9
    dey
    bmi .L4
    bra .L6
.L7:
    and.w #$003F
    tay
.L8:
    dex
    beq .L9
    dey
    bpl .L8
    bmi .L4
.L9:
    rep #$30
    ldx.b object_now
    lda.w object_held_pieces,x
    and.w #$000F
    pha
    lda.b scratch_k
    and.w #$000F
    tay
    sta.b scratch_g
    lda.b scratch_i
    and.w #$00C0
    sta.b scratch_c
    txa
    lsr a
    tax
    pla
    sep #$20
    cmp.b scratch_k
    beq .L11
    bcc .L11
    sbc.b scratch_k
.L10:
    inx
    inx
    inx
    inx
    dec a
    bne .L10
.L11:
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
    bcc .L13
    bit.b scratch_f
    bvs .L12
    ror a
.L12:
    clc
    bit.b scratch_c
    bmi .L15
    bpl .L16
.L13:
    bit.b scratch_f
    bvs .L14
    lsr a
.L14:
    clc
    bit.b scratch_c
    bpl .L16
.L15:
    clc
    adc.b #$0F
    eor.b #$FF
.L16:
    xba
    bpl .L18
    bit.b scratch_f
    bvs .L17
    sec
    ror a
.L17:
    clc
    bit.b scratch_c
    bvs .L20
    bvc .L21
.L18:
    bit.b scratch_f
    bvs .L19
    lsr a
.L19:
    clc
    bit.b scratch_c
    bvc .L21
.L20:
    clc
    adc.b #$0F
    eor.b #$FF
.L21:
    rep #$20
    sta.w object_held_sprites,x
    inx
    inx
    inx
    inx
    dey
    bne .L11
    ldx.b object_now
    txa
    lsr a
    tay
    sep #$20
    lda.w object_held_pieces,x
    and.b #$0F
    cmp.b scratch_k
    beq .L22
    bcs .L22
    sta.b scratch_k
.L22:
    sta.w object_shot_lists,y
    lda.w object_frame_time,x
    sta.b scratch_a
    asl a
    asl a
    adc.b scratch_a
    adc.b #$05
    sta.b scratch_i
    sta.w held_glide_frames,y
    lda.b #$80
    sta.w object_held_motion,x
    lda.w object_shot_lists,y
    cmp.b scratch_k
    beq .L24
    bcc .L24
    sbc.b scratch_k
    sta.b scratch_a
    phx
    phy
.L23:
    lda.w object_held_list_made,x
    sta.w object_held_sprites,y
    lda.w object_held_list_made+1,x
    sta.w object_held_sprites+1,y
    inx
    inx
    inx
    inx
    iny
    iny
    iny
    iny
    dec.b scratch_a
    bne .L23
    ply
    plx
.L24:
    rep #$20
    lda.w object_held_list_made,x
    sta.b scratch_a
    lda.w object_held_sprites,y
    jsr.w ObjectHeldDivideWay
    rep #$20
    sta.w object_held_sprites,y
    lda.b scratch_c
    sta.w held_glide_sums,y
    sta.w held_glide_parts,y
    lda.b scratch_a
    sta.w held_glide_ways,y
    sep #$20
    iny
    iny
    iny
    iny
    inx
    inx
    inx
    inx
    dec.b scratch_k
    bne .L24
    rts

; @routine C2:A631 ObjectHeldDivideWay
; WHAT IT DOES: Divides the way of one piece, across and down, by the frames of the glide.
; HOW: The dividing unit does both, the second while the first result gets its sign.
; WAITS: no; the instructions between are long enough for the dividing unit.
; Entry: where the piece goes, down in the high byte; where it is in $00 and $01, the
; frames in $08. Exit: whole dots a frame with their signs; the ways in $00 and $01, what
; is left over in $02 and $03.
    %at($C2A631, $C2A631)
ObjectHeldDivideWay:
    sep #$20
    sec
    sbc.b scratch_a
    sta.b scratch_a
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b scratch_i
    sta.l WRDIVB
    xba
    sec
    sbc.b scratch_b
    sta.b scratch_b
    bpl .L2
    eor.b #$FF
    inc a
.L2:
    pha
    nop
    nop
    lda.l RDDIVL
    sta.b scratch_e
    lda.l RDMPYL
    sta.b scratch_c
    pla
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH
    lda.b scratch_i
    sta.l WRDIVB
    lda.b scratch_e
    bit.b scratch_a
    bpl .L3
    eor.b #$FF
    inc a
.L3:
    xba
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    sta.b scratch_d
    lda.l RDDIVL
    bit.b scratch_b
    bpl .L4
    eor.b #$FF
    inc a
.L4:
    xba
    rts

; @routine C2:A699 ObjectHeldScriptEnd
; WHAT IT DOES: Ends the planning of a glide where the script ends.
; HOW: The original takes its caller's return address off the stack, so that the planning
; itself returns; the address is left over as a value.
; WAITS: no.
; Entry: the address taken off. Exit: its low byte.
    %at($C2A699, $C2A699)
ObjectHeldScriptEnd:
    ply
    sec
    rts

; @routine C2:A69C ObjectHeldScriptSkip
; WHAT IT DOES: Steps over an order in the script of an animation.
; HOW: The number of the order tells its length: 1 byte below $B0, 2 below $F0, 3 below
; $F8, else 4. $FF is the end: then the caller has to return at once.
; WAITS: no.
; Entry: the order, a value to hand on; the place in the script in $00. Exit: the value, or
; at the end what the stack held; true at the end.
    %at($C2A69C, $C2A69C)
ObjectHeldScriptSkip:
    cmp.b #$FF
    beq ObjectHeldScriptEnd
    cmp.b #$B0
    bcs .L1
    lda.b #$01
    bra .L4
.L1:
    cmp.b #$F0
    bcs .L2
    lda.b #$02
    bra .L4
.L2:
    cmp.b #$F8
    bcs .L3
    lda.b #$03
    bra .L4
.L3:
    lda.b #$04
.L4:
    rep #$20
    and.w #$0007
    clc
    adc.b scratch_a
    sta.b scratch_a
    rts
