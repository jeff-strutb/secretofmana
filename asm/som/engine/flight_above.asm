; The flight: the creature seen from straight above, low over the ground.

; @routine C0:9F02 FlightDrawFromAbove
; WHAT IT DOES: Draws the creature seen from straight above.
; HOW: The turn at $7A chooses the row of pictures and the tilt of the wide ones, 1 or
; minus 1. Half of the parts are drawn in even frames and half in odd ones, the
; odd ones hiding the sprites left over.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09F02, $C09F02)
FlightDrawFromAbove:
    sep #$30
    stz.b work_c
    lda.b flight_facing_or_shake_y
    and.b #$04
    beq .L1
    bra .L7
.L1:
    lda.b flight_turn
    beq .L2
    bpl .L4
    bmi .L3
.L2:
    lda.b #$00
    bra .L5
.L3:
    lda.b #$FF
    sta.b work_c
    lda.b #$02
    bra .L5
.L4:
    lda.b #$01
    sta.b work_c
    lda.b #$04
.L5:
    sta.b work_a
    lda.b frame_counter
    lsr a
    bcs .L6
    lda.b #$00
    sta.b sprite_next
    sta.b sprite_next+1
    jsr.w FlightDrawLastFromAbove
    jsr.w FlightDrawFifthFromAbove
    jsr.w FlightDrawFourthFromAbove
    jmp.w FlightDrawThirdFromAbove
.L6:
    jsr.w FlightDrawSecondFromAbove
    jsr.w FlightDrawFirstFromAbove
    jmp.w FlightHideRestOfSprites
.L7:
    lda.b #$06
    bra .L5

; @routine C0:9F4E FlightDrawFirstFromAbove
; WHAT IT DOES: Draws part 0 of the creature, seen from above.
; HOW: The part lies before the middle of the screen, or after it when the
; creature comes towards the viewer.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09F4E, $C09F4E)
FlightDrawFirstFromAbove:
    rep #$20
    lda.w #$E0F8
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$08F8
.L1:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_first_part_above,y
    ldy.b #$00
    brl FlightDrawAbovePart

; @routine C0:9F68 FlightDrawFourthFromAbove
; WHAT IT DOES: Draws part 3 of the creature, seen from above.
; HOW: As for part 0, on the other side of the middle.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09F68, $C09F68)
FlightDrawFourthFromAbove:
    rep #$20
    lda.w #$08FC
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$F0FC
.L1:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_fourth_part_above,y
    ldy.b #$03
    bra FlightDrawAbovePart

; @routine C0:9F81 FlightDrawFifthFromAbove
; WHAT IT DOES: Draws part 4 of the creature, seen from above.
; HOW: Next to part 3, moved by a dot to the side while the creature turns.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09F81, $C09F81)
FlightDrawFifthFromAbove:
    rep #$20
    lda.w #$0CFC
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$ECFC
    bra .L3
.L1:
    ldx.b flight_turn
    beq .L3
    bmi .L2
    inc a
    bra .L3
.L2:
    dec a
.L3:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_fifth_part_above,y
    ldy.b #$04
    bra FlightDrawAbovePart

; @routine C0:9FA6 FlightDrawSecondFromAbove
; WHAT IT DOES: Draws part 1 of the creature, seen from above.
; HOW: Moved by a dot to the side while the creature turns. It has two pictures,
; taken in turn for four frames each.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09FA6, $C09FA6)
FlightDrawSecondFromAbove:
    rep #$20
    lda.w #$00F0
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    beq .L2
    lda.w #$F0F0
    ldx.b flight_turn
    beq .L2
    bmi .L1
    lda.w #$F0F1
    bra .L2
.L1:
    lda.w #$F0EF
.L2:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_second_part_above,y
    ldx.b #$01
    sta.b scratch_a
    lda.b frame_counter
    lsr a
    lsr a
    bra FlightDrawAboveInTurn

; @routine C0:9FD3 FlightDrawThirdFromAbove
; WHAT IT DOES: Draws part 2 of the creature, seen from above.
; HOW: With up or down held it has two pictures, taken in turn for four frames
; each, else the second one stays.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C09FD3, $C09FD3)
FlightDrawThirdFromAbove:
    rep #$20
    lda.w #$FCF0
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$F4F0
.L1:
    sta.b scratch_i
    ldy.b work_a
    lda.w creature_third_part_above,y
    ldx.b #$02
    sta.b scratch_a
    txy
    lda.b pads_held+1
    and.w #$000C
    beq FlightDrawAbovePicture
    lda.b frame_counter
    lsr a
    lsr a

; @routine C0:9FF8 FlightDrawAboveInTurn
; WHAT IT DOES: Draws a part of the creature, seen from above, with one of two pictures.
; HOW: Bit 1 of the count chooses.
; WAITS: no.
; Entry: a a count of frames, x the part, the list of the two pictures at $00.
; Exit: nothing.
    %at($C09FF8, $C09FF8)
FlightDrawAboveInTurn:
    and.w #$0002
    tay

; @routine C0:9FFC FlightDrawAbovePicture
; WHAT IT DOES: Draws a part of the creature, seen from above, with a picture from a list.
; HOW: Reads the picture's pointer from the list.
; WAITS: no.
; Entry: x the part, y the offset in the list at $00. Exit: nothing.
    %at($C09FFC, $C09FFC)
FlightDrawAbovePicture:
    lda.b (scratch_a),y
    txy

; @routine C0:9FFF FlightDrawAbovePart
; WHAT IT DOES: Draws a part of the creature at its place, seen from above.
; HOW: Here the swing moves the part from side to side by a table of 16, the other
; way round in one of the two turns. Its height on the screen is fixed.
; WAITS: no.
; Entry: a the picture in bank 0, y the part, its offset across and down in
; $08 and $09, the tilt in $12. Exit: nothing.
    %at($C09FFF, $C09FFF)
FlightDrawAbovePart:
    sta.b scratch_a
    sep #$20
    ldx.w creature_swings,y
    lda.w creature_part_shifts,x
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    beq .L1
    ldx.b flight_turn
    beq .L1
    bpl .L1
    eor.b #$FF
    inc a
.L1:
    clc
    adc.w creature_places,y
    clc
    adc.b scratch_i
    sta.b scratch_i
    lda.b #$70
    clc
    adc.b scratch_i+1
    sta.b scratch_i+1
    clc
    jmp.w FlightPutSprites

; @routine C0:A02C FlightDrawLastFromAbove
; WHAT IT DOES: Draws part 5 of the creature, seen from above.
; HOW: It has three pictures, chosen by its own swing, and is moved by two dots to
; the side while the creature turns.
; WAITS: no.
; Entry: the row of pictures in $10. Exit: nothing.
    %at($C0A02C, $C0A02C)
FlightDrawLastFromAbove:
    rep #$20
    ldy.b work_a
    lda.w creature_last_part_above,y
    sta.b scratch_a
    ldx.w creature_swings+5
    lda.w creature_last_frames_above,x
    asl a
    and.w #$0007
    tay
    lda.w #$10FC
    ldx.b flight_facing_or_shake_y
    cpx.b #$04
    bne .L1
    lda.w #$E8FC
    bra .L3
.L1:
    ldx.b flight_turn
    beq .L3
    bmi .L2
    inc a
    inc a
    bra .L3
.L2:
    dec a
    dec a
.L3:
    sta.b scratch_i
    lda.b (scratch_a),y
    ldy.b #$05
    bra FlightDrawAbovePart
