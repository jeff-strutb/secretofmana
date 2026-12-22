; Scrolling the two layers of a map: after the heroes, and by themselves.

; @routine C0:DA6E MapScrollAfterHero
; WHAT IT DOES: Scrolls the map after a hero's step.
; HOW: Nothing while $FF is set or while the map's size in $010E and $010F is 0.
; The layer the hero walks on, by bit 7 of his plane, follows him exactly; the
; other follows it in its own way.
; WAITS: no.
; Entry: the scrolling in $84 and $86, the plane in $1B. Exit: a the last byte
; worked on.
    %at($C0DA6E, $C0DA6E)
MapScrollAfterHero:
    sep #$30
    lda.b leave_state
    beq .L2
.L1:
    rts
.L2:
    lda.w door_number
    ora.w door_number+1
    beq .L1
    lda.b work_l
    bmi MapScrollSecondLeads

; @routine C0:DA81 MapScrollFirstLeads
; WHAT IT DOES: Scrolls the first layer by $84 and $86 and lets the second
; follow.
; HOW: The second layer's steps are made from the first's by its two records at
; $0AA0 and $0AB0; they replace $84 and $86.
; WAITS: no.
; Entry: the steps in $84 and $86; only the high byte of a is handed on. Exit: a
; as the last thing done leaves it.
    %at($C0DA81, $C0DA81)
MapScrollFirstLeads:
    lda.b scroll_step_x
    beq .L1
    jsr.w MapScrollFirstAcross
.L1:
    sep #$30
    lda.b scroll_step_y
    beq .L2
    jsr.w MapScrollFirstDown
.L2:
    sep #$30
    lda.b scroll_step_x
    beq .L3
    ldx.b #$20
    jsr.w MapScrollFollowStep
    bcs .L3
    sta.b scroll_step_x
    jsr.w MapScrollSecondAcross
    sep #$30
.L3:
    lda.b scroll_step_y
    beq .L4
    ldx.b #$30
    jsr.w MapScrollFollowStep
    bcs .L4
    sta.b scroll_step_y
    jsr.w MapScrollSecondDown
.L4:
    rts

; @routine C0:DAB6 MapScrollSecondLeads
; WHAT IT DOES: Scrolls the second layer by $84 and $86 and lets the first
; follow.
; HOW: As the other way round, with the records at $0A80 and $0A90.
; WAITS: no.
; Entry: the steps in $84 and $86. Exit: a the last byte worked on.
    %at($C0DAB6, $C0DAB6)
MapScrollSecondLeads:
    lda.b scroll_step_x
    beq .L1
    jsr.w MapScrollSecondAcross
.L1:
    sep #$30
    lda.b scroll_step_y
    beq .L2
    jsr.w MapScrollSecondDown
    sep #$30
.L2:
    lda.b scroll_step_x
    beq .L3
    ldx.b #$00
    jsr.w MapScrollFollowStep
    bcs .L3
    sta.b scroll_step_x
    jsr.w MapScrollFirstAcross
    sep #$30
.L3:
    lda.b scroll_step_y
    beq .L4
    ldx.b #$10
    jsr.w MapScrollFollowStep
    bcs .L4
    sta.b scroll_step_y
    jsr.w MapScrollFirstDown
.L4:
    rts

; @routine C0:DAEB MapScrollFollowStep
; WHAT IT DOES: Makes the step of the layer that follows from that of the layer
; that leads.
; HOW: The first byte of the record says how: 0 not at all, 1 at half the speed,
; 2 at the same, anything else at twice the speed. At half speed a step of 1
; gives 1 and 0 by turns, by a count in the record's second byte.
; WAITS: no.
; Entry: a the step, bit 7 its sign; x the record's offset from $0A80. Exit: a
; the new step, carry set when the layer stays (a is then 0).
    %at($C0DAEB, $C0DAEB)
MapScrollFollowStep:
    sta.b scratch_a
    lda.w layer_follow_way,x
    bne .L1
    sec
    rts
.L1:
    cmp.b #$01
    bne .L3
    lda.b scratch_a
    and.b #$7F
    lsr a
    bne .L2
    inc.w layer_follow_count,x
    lda.w layer_follow_count,x
    and.b #$01
.L2:
    asl a
    asl.b scratch_a
    ror a
    clc
    rts
.L3:
    cmp.b #$02
    bne .L4
    lda.b scratch_a
    clc
    rts
.L4:
    lda.b scratch_a
    asl a
    asl a
    asl.b scratch_a
    ror a
    clc
    rts

; @routine C0:DB1E MapScrollByItself
; WHAT IT DOES: Moves the layers that move by themselves: water, clouds and the
; like.
; HOW: Four records of 16 bytes at $0A80: first layer across and down, second
; layer across and down. The third byte says how: 0 not at all, 2 steadily,
; anything else swaying.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0DB1E, $C0DB1E)
MapScrollByItself:
    sep #$30
    ldx.b #$00
.L1:
    lda.w layer_own_motion,x
    beq .L4
    cmp.b #$01
    bne .L2
    jsr.w MapScrollSway
    bra .L4
.L2:
    cmp.b #$02
    bne .L3
    jsr.w MapScrollSteady
    bra .L4
.L3:
    jsr.w MapScrollSway
.L4:
    sep #$30
    txa
    clc
    adc.b #$10
    tax
    cmp.b #$40
    bcc .L1
    rts

; @routine C0:DB48 MapScrollSway
; WHAT IT DOES: Moves a layer to and fro.
; HOW: The angle at $0A of the record grows by the word at $0E, 1024 to the full
; turn. The sine comes from a quarter wave of 256 words, gone through backwards
; in every second quarter, and is multiplied by the width at $0C with the
; screen's own multiplier. The product's low byte adds up at $06 and carries
; into the step, its middle byte, of which no more than 8 is used. Bit 9 of the
; angle is the direction. Original slip: at the very top of the wave the
; backward index 256 comes out as 0, so that one frame has no swing.
; WAITS: no.
; Entry: x the record's offset from $0A80. Exit: nothing.
    %at($C0DB48, $C0DB48)
MapScrollSway:
    rep #$30
    lda.w layer_wave_speed,x
    clc
    adc.w layer_wave_place,x
    and.w #$03FF
    sta.w layer_wave_place,x
    sta.b scratch_a
    sep #$20
    lsr.b scratch_b
    bcc .L1
    eor.b #$FF
    inc a
.L1:
    rep #$20
    and.w #$00FF
    asl a
    tay
    lda.w quarter_sine,y
    sep #$30
    sta.w M7A
    xba
    sta.w M7A
    lda.w layer_wave_size,x
    sta.w M7B
    lda.w MPYL
    clc
    adc.w layer_drift_speed,x
    sta.w layer_drift_speed,x
    lda.w MPYM
    ldy.w MPYH
    adc.b #$00
    beq .L3
    cmp.b #$09
    bcc .L2
    lda.b #$08
.L2:
    lsr.b scratch_b
    bcc MapScrollStep
    ora.b #$80
    bra MapScrollStep
.L3:
    rts

; @routine C0:DB9E MapScrollSteady
; WHAT IT DOES: Moves a layer on at an even speed.
; HOW: The speed at $06 of the record has 8 bits after the point, added up at
; $04. Bit 7 at $05 is the direction.
; WAITS: no.
; Entry: x the record's offset from $0A80. Exit: nothing.
    %at($C0DB9E, $C0DB9E)
MapScrollSteady:
    lda.w layer_drift_part,x
    rep #$20
    and.w #$00FF
    clc
    adc.w layer_drift_speed,x
    sep #$20
    sta.w layer_drift_part,x
    lda.w layer_drift_back,x
    bpl .L1
    xba
    ora.b #$80
    bra MapScrollStep
.L1:
    xba

; @routine C0:DBBA MapScrollStep
; WHAT IT DOES: Scrolls the layer and direction a record stands for by one step.
; HOW: Puts the step at $84 (across) or $86 (down) and calls one of four.
; WAITS: no.
; Entry: a the step, bit 7 its sign; x the record's offset from $0A80. Exit:
; nothing.
    %at($C0DBBA, $C0DBBA)
MapScrollStep:
    cpx.b #$00
    bne .L1
    sta.b scroll_step_x
    jmp.w MapScrollFirstAcross
.L1:
    cpx.b #$10
    bne .L2
    sta.b scroll_step_y
    jmp.w MapScrollFirstDown
.L2:
    cpx.b #$20
    bne .L3
    sta.b scroll_step_x
    jmp.w MapScrollSecondAcross
.L3:
    sta.b scroll_step_y
    jmp.w MapScrollSecondDown

; @routine C0:DBDA MapScrollFirstAcross
; WHAT IT DOES: Scrolls the first layer to the side.
; HOW: To the right by the low four bits of the step, to the left by seven: the
; other three routines use four bits both ways. The place wraps at the map's
; width, the place in the tile map at 512.
; WAITS: no.
; Entry: the step in $84, bit 7 to the left. Exit: a the word stored last.
    %at($C0DBDA, $C0DBDA)
MapScrollFirstAcross:
    sep #$30
    lda.b scroll_step_x
    bmi .L2
    rep #$20
    and.w #$000F
    pha
    clc
    adc.b map_scroll_x
    cmp.b map_wrap_width
    bcc .L1
    sbc.b map_wrap_width
.L1:
    sta.b map_scroll_x
    pla
    clc
    adc.b layer_1_shown_x
    and.w #$01FF
    sta.b layer_1_shown_x
    rts
.L2:
    rep #$20
    and.w #$007F
    sta.b scratch_a
    lda.b layer_1_shown_x
    sec
    sbc.b scratch_a
    and.w #$01FF
    sta.b layer_1_shown_x
    lda.b map_scroll_x
    sec
    sbc.b scratch_a
    bcs .L3
    adc.b map_wrap_width
.L3:
    sta.b map_scroll_x
    rts

; @routine C0:DC18 MapScrollFirstDown
; WHAT IT DOES: Scrolls the first layer up or down.
; HOW: By the low four bits of the step.
; WAITS: no.
; Entry: the step in $86, bit 7 upwards. Exit: a the word stored last.
    %at($C0DC18, $C0DC18)
MapScrollFirstDown:
    sep #$30
    lda.b scroll_step_y
    bmi .L2
    rep #$20
    and.w #$000F
    pha
    clc
    adc.b map_scroll_y
    cmp.b map_wrap_height
    bcc .L1
    sbc.b map_wrap_height
.L1:
    sta.b map_scroll_y
    pla
    clc
    adc.b layer_1_shown_y
    and.w #$01FF
    sta.b layer_1_shown_y
    rts
.L2:
    rep #$20
    and.w #$000F
    sta.b scratch_a
    lda.b layer_1_shown_y
    sec
    sbc.b scratch_a
    and.w #$01FF
    sta.b layer_1_shown_y
    lda.b map_scroll_y
    sec
    sbc.b scratch_a
    bcs .L3
    adc.b map_wrap_height
.L3:
    sta.b map_scroll_y
    rts

; @routine C0:DC56 MapScrollSecondAcross
; WHAT IT DOES: Scrolls the second layer to the side.
; HOW: Only when $B9 says there is one. By the low four bits of the step.
; WAITS: no.
; Entry: the step in $84, bit 7 to the left; only the high byte of a is handed
; back. Exit: a the word stored last.
    %at($C0DC56, $C0DC56)
MapScrollSecondAcross:
    sep #$30
    lda.b layer_2_scrolls
    bne .L1
    rts
.L1:
    lda.b scroll_step_x
    bmi .L3
    rep #$20
    and.w #$000F
    pha
    clc
    adc.b map_second_scroll_x
    cmp.b map_second_wrap_width
    bcc .L2
    sbc.b map_second_wrap_width
.L2:
    sta.b map_second_scroll_x
    pla
    clc
    adc.b layer_2_shown_x
    and.w #$01FF
    sta.b layer_2_shown_x
    rts
.L3:
    rep #$20
    and.w #$000F
    sta.b scratch_a
    lda.b layer_2_shown_x
    sec
    sbc.b scratch_a
    and.w #$01FF
    sta.b layer_2_shown_x
    lda.b map_second_scroll_x
    sec
    sbc.b scratch_a
    bcs .L4
    adc.b map_second_wrap_width
.L4:
    sta.b map_second_scroll_x
    rts

; @routine C0:DC99 MapScrollSecondDown
; WHAT IT DOES: Scrolls the second layer up or down.
; HOW: Only when $B9 says there is one. By the low four bits of the step.
; WAITS: no.
; Entry: the step in $86, bit 7 upwards; only the high byte of a is handed back.
; Exit: a the word stored last.
    %at($C0DC99, $C0DC99)
MapScrollSecondDown:
    sep #$30
    lda.b layer_2_scrolls
    bne .L1
    rts
.L1:
    lda.b scroll_step_y
    bmi .L3
    rep #$20
    and.w #$000F
    pha
    clc
    adc.b map_second_scroll_y
    cmp.b second_wrap_or_hover_drift
    bcc .L2
    sbc.b second_wrap_or_hover_drift
.L2:
    sta.b map_second_scroll_y
    pla
    clc
    adc.b layer_2_shown_y
    and.w #$01FF
    sta.b layer_2_shown_y
    rts
.L3:
    rep #$20
    and.w #$000F
    sta.b scratch_a
    lda.b layer_2_shown_y
    sec
    sbc.b scratch_a
    and.w #$01FF
    sta.b layer_2_shown_y
    lda.b map_second_scroll_y
    sec
    sbc.b scratch_a
    bcs .L4
    adc.b second_wrap_or_hover_drift
.L4:
    sta.b map_second_scroll_y
    rts
