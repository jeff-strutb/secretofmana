; The arms of the boss that comes out of the ground: they grow piece by piece towards a character.

; @routine C2:4AFB EnemyArmUpdate
; WHAT IT DOES: Runs one of the boss's two arms.
; HOW: Counts the frame in $BA of the boss. The state picks one of ten routines, which also get the place of
; the arm's sprite list.
; WAITS: no.
; Entry: self, the arm's record. Exit: true when the actor is to go.
    %at($C24AFB, $C24B1F)
EnemyArmUpdate:
    lda.w actor_owner,x
    tax
    inc.w actor_struck_choice,x
    lda.b actor_pieces_now
    sec
    sbc.w #$F800
    tay
    ldx.b actor_now
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyArmStateTable,x)

; @routine C2:4B27 EnemyArmStart
; WHAT IT DOES: First frame of an arm: puts its record in order; it is still under the ground.
; HOW: The status program gives it the values of kind $67 and the colours of kind $1E.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24B27, $C24B4B)
EnemyArmStart:
    ldx.b actor_now
    lda.w #$0001
    sta.w actor_in_use,x
    stz.w actor_feet,x
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    lda.w #$0003
    sta.w actor_state,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    lda.w #$0002
    sta.w actor_body_size,x
    lda.w #$3000
    sta.w actor_first_piece_look,x
    stz.w actor_altitude,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y,x
    sep #$20
    stz.w actor_height+1,x
    stz.w actor_colour_pace,x
    stz.w actor_object_height,x
    lda.b #$01
    sta.w actor_facing,x
    rep #$20
    lda.w #$0067
    jsl EnemyDoorLoadValues
    ldx.b actor_now
    lda.w #$001E
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    clc
    rts

; @routine C2:4B7F EnemyArmComeUp
; WHAT IT DOES: When the arm's tip has come out of the ground, picks a character and begins to grow.
; HOW: The length is 0, the last piece the first of the list, the direction 6 of 8.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24B7F, $C24BA3)
EnemyArmComeUp:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    lda.w #$0004
    sta.w actor_state,x
    lda.w #$0002
    sta.w actor_body_size,x
    stz.w actor_frames,x
    stz.w actor_script_place,x
    stz.w actor_start_routine,x
    stz.w actor_move_choice,x
    tya
    clc
    adc.w #$F803
    sta.w actor_attack_choice,x
    lda.w #$0006
    sta.w actor_struck_choice,x
    stz.w actor_first_script,x
    jsr.w EnemyArmPickHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    stz.w actor_hit_by,x
.L1:
    clc
    rts

; @routine C2:4BC5 EnemyArmGoUnder
; WHAT IT DOES: Waits until the arm is back in the ground.
; HOW: When the animation is over the next state comes, with animation 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24BC5, $C24BE9)
EnemyArmGoUnder:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    stz.w actor_body_size,x
.L1:
    clc
    rts

; @routine C2:4BEC EnemyArmPickHero
; WHAT IT DOES: Finds the character nearest to the arm.
; HOW: The common search.
; WAITS: no.
; Entry: nothing. Exit: the character's number.
    %at($C24BEC, $C24C10)
EnemyArmPickHero:
    jsr.w ActorFindNearestHero
    rts

; @routine C2:4BF0 EnemyArmUnderGround
; WHAT IT DOES: Keeps the arm under the ground for 36 frames, then lets it come up.
; HOW: Animation $77.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24BF0, $C24C14)
EnemyArmUnderGround:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0024
    bcc .L1
    lda.w #$0001
    sta.w actor_state,x
    lda.w #$0077
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    clc
    rts
.L1:
    clc
    rts

; @routine C2:4C0D EnemyArmGrow
; WHAT IT DOES: Adds a piece to the arm every four frames, up to 12.
; HOW: At full length the box of the tip is switched off by a height of 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24C0D, $C24C31)
EnemyArmGrow:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    ldx.b actor_now
    jsr.w EnemyArmCheckHit
    bcs .L1
    lda.w actor_frames,x
    cmp.w #$0004
    bne .L1
    lda.w actor_script_place,x
    cmp.w #$000C
    bcs .L2
    stz.w actor_frames,x
    jsr.w EnemyArmAddPiece
.L1:
    clc
    rts
.L2:
    stz.w actor_strike_box+2,x
    lda.w #$0005
    sta.w actor_state,x
    stz.w actor_frames,x
    clc
    rts

; @routine C2:4C43 EnemyArmStretched
; WHAT IT DOES: Holds the arm at full length for six frames, then lets it shrink.
; HOW: The address of the last piece's tile is worked out anew from the length.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24C43, $C24C67)
EnemyArmStretched:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    ldx.b actor_now
    jsr.w EnemyArmCheckHit
    bcs .L1
    lda.w actor_frames,x
    cmp.w #$0006
    bne .L1
    stz.w actor_frames,x
    lda.w #$0006
    sta.w actor_state,x
    lda.w actor_script_place,x
    asl a
    asl a
    clc
    adc.w #$0003
    adc.b actor_pieces_now
    sta.w actor_attack_choice,x
.L1:
    clc
    rts

; @routine C2:4C74 EnemyArmShrink
; WHAT IT DOES: Takes a piece off the arm every four frames.
; HOW: The piece before gets the picture of a tip in place of a joint, unless its tile ends in 2 already. The
; first piece is mirrored each time, which makes the arm wriggle. When nothing is left the arm goes into the
; ground if it was hurt ($BC), else it waits for the next try.
; WAITS: no.
; Entry: pieces, the place of the sprite list. Exit: false, the actor stays.
    %at($C24C74, $C24C98)
EnemyArmShrink:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    ldx.b actor_now
    jsr.w EnemyArmCheckHit
    bcs .L2
    lda.w actor_script_place,x
    beq .L3
    lda.w actor_frames,x
    cmp.w #$0004
    bne .L2
    sep #$20
    lda.w actor_piece_lists+4,y
    eor.b #$40
    sta.w actor_piece_lists+4,y
    rep #$20
    lda.w actor_attack_choice,x
    sec
    sbc.w #$0004
    sta.w actor_attack_choice,x
    tay
    lda.w actor_in_use,y
    and.w #$000F
    sep #$20
    cmp.b #$02
    beq .L1
    lsr a
    tax
    lda.l arm_shrunk_tiles,x
    sta.w actor_in_use,y
.L1:
    rep #$20
    ldx.b actor_now
    dec.w actor_script_place,x
    stz.w actor_frames,x
    lda.b actor_now_number
    xba
    lsr a
    tax
    dec.w actor_piece_lists,x
.L2:
    clc
    rts
.L3:
    lda.w actor_first_script,x
    beq .L4
    lda.w #$0078
    jsr.w ActorSetAnimation
    lda.w #$0002
    sta.w actor_state,x
    clc
    rts
.L4:
    lda.w #$0008
    sta.w actor_state,x
    stz.w actor_frames,x
    clc
    rts

; @routine C2:4CEF EnemyArmHurt
; WHAT IT DOES: Waits until a hit is over, then lets the arm shrink; if it was beaten, or its boss ends, it
; falls apart.
; HOW: $BC is set, so that a shrunken arm goes into the ground.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24CEF, $C24D13)
EnemyArmHurt:
    ldx.b actor_now
    jsr.w EnemyMayGoOn
    bcc .L2
    lda.w #$0006
    sta.w actor_state,x
    sta.w actor_first_script,x
    stz.w actor_frames,x
    jsr.w EnemyHasFallen
    bcs .L1
    lda.w actor_owner,x
    tax
    lda.w actor_state,x
    cmp.w #$000F
    bne .L2
.L1:
    ldx.b actor_now
    stz.w actor_frames,x
    lda.w #$0009
    sta.w actor_state,x
.L2:
    clc
    rts

; @routine C2:4D20 EnemyArmWait
; WHAT IT DOES: Lets the shrunken arm wait 32 frames, then turns it to the nearest character again.
; HOW: Original bug: the look for a hit is given the boss's record, not the arm's, so it is a hit on the boss
; that is seen and cleared here.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24D20, $C24D44)
EnemyArmWait:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    inc.w actor_first_script,x
    jsr.w EnemyArmCheckHit
    bcs .L1
    lda.w #$0020
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.b actor_scratch_1
    bcc .L1
    jsr.w EnemyArmPickHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    lda.w #$0001
    sta.w actor_state,x
.L1:
    clc
    rts

; @routine C2:4D4C EnemyArmFallApart
; WHAT IT DOES: Turns all pieces of a beaten arm into the same shrinking puff, then takes the arm away.
; HOW: For seven frames each piece gets the picture of the frame from a table; its tile is loaded and comes
; back as sprite tile $0A with the table's attributes. Then the record is free and bit 7 of $0380 is cleared.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is to go.
    %at($C24D4C, $C24D70)
EnemyArmFallApart:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0007
    bcs .L3
    asl a
    tax
    ldy.b actor_pieces_now
    lda.w actor_in_use,y
    and.w #$00FF
    beq .L2
    sta.b actor_scratch_1
    tya
    clc
    adc.w #$0003
    tay
    phy
    lda.l arm_puff_pictures,x
    sta.b actor_scratch_2
    sep #$10
    and.w #$01FF
    jsr.w ActorAskBlockFirst
    rep #$10
    lda.b actor_scratch_2
    and.w #$FE00
    ora.w #$000A
    sta.b actor_scratch_2
    ply
    ldx.b word_zero
.L1:
    lda.b actor_scratch_2
    sta.w actor_in_use,y
    tya
    clc
    adc.w #$0004
    tay
    inx
    cpx.b actor_scratch_1
    bcc .L1
.L2:
    clc
    rts
.L3:
    stz.w actor_in_use,x
    sep #$20
    lda.w rules_flags
    and.b #$7F
    sta.w rules_flags
    rep #$20
    sec
    rts

; @routine C2:4DB9 EnemyArmCheckHit
; WHAT IT DOES: Goes to the state for a hit when the arm was hit, or when its boss ends.
; HOW: The first of two signals of a hit is only cleared, the second decides; the boss ends in its state 15.
; WAITS: no.
; Entry: actor, the record that is looked at. Exit: the running actor's record; true if it was so.
    %at($C24DB9, $C24DDD)
EnemyArmCheckHit:
    jsr.w ActorTakeSecondMark
    jsr.w ActorWasStruck
    bcs .L1
    lda.w actor_owner,x
    tax
    lda.w actor_state,x
    cmp.w #$000F
    bne .L2
.L1:
    ldx.b actor_now
    lda.w #$0007
    sta.w actor_state,x
    stz.w actor_frames,x
    sec
    rts
.L2:
    ldx.b actor_now
    clc
    rts

; @routine C2:4DDE EnemyArmAddPiece
; WHAT IT DOES: Adds one piece at the tip, one step nearer to the character.
; HOW: The old tip becomes a joint, the place of the tip goes on, and the new piece's place, tile and
; attributes are worked out in $0295 to $0299 and put at the end of the list. The first piece is mirrored
; each time. $C0 to $C3 is the box of the tip that hits: across, down, width 2, height 2.
; WAITS: no.
; Entry: self, the arm's record. Exit: nothing.
    %at($C24DDE, $C24E02)
EnemyArmAddPiece:
    ldy.w actor_attack_choice,x
    jsr.w EnemyArmTipToJoint
    jsr.w EnemyArmStepOn
    phy
    jsr.w EnemyArmAimPiece
    ply
    lda.b actor_now_number
    xba
    lsr a
    tax
    inc.w actor_piece_lists,x
    sep #$20
    lda.w actor_piece_lists+4,x
    eor.b #$40
    sta.w actor_piece_lists+4,x
    lda.b actor_scratch_2
    sta.w hero_x,y
    lda.b actor_scratch_3
    sta.w hero_x+1,y
    ldx.b actor_now
    lda.b actor_scratch_2
    clc
    adc.b #$08
    sta.w actor_strike_box,x
    lda.b actor_scratch_3
    clc
    adc.b #$08
    sta.w actor_strike_box+1,x
    lda.b #$02
    sta.w actor_strike_box+2,x
    sta.w actor_strike_box+3,x
    rep #$20
    lda.b actor_scratch_1
    sta.w hero_y,y
    tya
    clc
    adc.w #$0004
    sta.w actor_attack_choice,x
    inc.w actor_script_place,x
    rts

; @routine C2:4E35 EnemyArmTipToJoint
; WHAT IT DOES: Gives the old tip the picture of a joint, unless it is the first piece.
; HOW: Half the low digit of its tile picks the new tile from a table. The high byte of the length goes along
; into the index; it is 0, as the length is at most 12.
; WAITS: no.
; Entry: self, the arm's record; last, the address of the last piece's tile. Exit: nothing.
    %at($C24E35, $C24E59)
EnemyArmTipToJoint:
    lda.w actor_script_place,x
    beq .L1
    sep #$20
    lda.w actor_in_use,y
    and.b #$0F
    lsr a
    tax
    lda.l arm_joint_tiles,x
    sta.w actor_in_use,y
    rep #$20
    ldx.b actor_now
.L1:
    rts

; @routine C2:4E4F EnemyArmStepOn
; WHAT IT DOES: Moves the arm's end on by the length of the last piece.
; HOW: The low digit of its tile picks a step across and down from a table; the mirror bits of the attributes
; turn the signs. The sums are in $B4 and $B6.
; WAITS: no.
; Entry: last, the address of the last piece's tile. Exit: the actor's record.
    %at($C24E4F, $C24E73)
EnemyArmStepOn:
    lda.w actor_in_use,y
    and.w #$000F
    asl a
    tax
    lda.l arm_steps,x
    sta.b actor_scratch_1
    lda.l arm_steps+2,x
    sta.b actor_scratch_2
    lda.w actor_in_use,y
    bit.w #$4000
    beq .L1
    lda.b actor_scratch_1
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_1
.L1:
    lda.w actor_in_use,y
    bit.w #$8000
    beq .L2
    lda.b actor_scratch_2
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_2
.L2:
    ldx.b actor_now
    lda.w actor_start_routine,x
    clc
    adc.b actor_scratch_1
    sta.w actor_start_routine,x
    lda.w actor_move_choice,x
    clc
    adc.b actor_scratch_2
    sta.w actor_move_choice,x
    rts

; @routine C2:4E98 EnemyArmAimPiece
; WHAT IT DOES: Works out the new piece: turned at most one eighth towards the character.
; HOW: The direction from the arm's end to the character, 0 to 7, goes through EnemyArmTurn. Tables
; give the tile, the mirror bits and the corner of the piece; for a mirrored piece it is -16 less the corner.
; Tile and attributes are left in $0295, the place in $0297 and $0299. The high byte of the new direction, 0
; for a real one, stays in the index into the table of corners.
; WAITS: no.
; Entry: self, the arm's record. Exit: nothing.
    %at($C24E98, $C24EBC)
EnemyArmAimPiece:
    lda.w actor_map_x,x
    clc
    adc.w actor_start_routine,x
    sta.b product_low
    lda.w actor_map_y,x
    clc
    adc.w actor_move_choice,x
    sta.b remainder
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b multiply_a
    lda.w hero_y,x
    sta.b multiply_b
    jsr.w ActorDirectionOf8
    jsr.w EnemyArmTurn
    sta.w actor_struck_choice,x
    tax
    sep #$20
    lda.l arm_tip_tile_numbers,x
    sta.b actor_scratch_1
    lda.l arm_tip_mirrors,x
    sta.b actor_scratch_1+1
    lda.b actor_scratch_1
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l arm_corners,x
    sta.b actor_scratch_2
    lda.l arm_corners+2,x
    sta.b actor_scratch_3
    lda.b actor_scratch_1
    bit.w #$4000
    beq .L1
    lda.w #$FFF0
    sec
    sbc.b actor_scratch_2
    sta.b actor_scratch_2
.L1:
    lda.b actor_scratch_1
    bit.w #$8000
    beq .L2
    lda.w #$FFF0
    sec
    sbc.b actor_scratch_3
    sta.b actor_scratch_3
.L2:
    lda.b actor_scratch_1
    ora.w #$1C00
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.b actor_scratch_2
    clc
    adc.w actor_start_routine,x
    sta.b actor_scratch_2
    lda.b actor_scratch_3
    clc
    adc.w actor_move_choice,x
    sta.b actor_scratch_3
    rts

; @routine C2:4F22 EnemyArmTurn
; WHAT IT DOES: Turns the arm's direction by one eighth, the shorter way round, towards the wanted one.
; HOW: The smaller number gets 8 added when they are more than half a turn apart. Exactly half a turn apart
; it goes either way by chance.
; WAITS: no.
; Entry: wanted, the direction of the character, 0 to 7. Exit: the new direction and the arm's record.
    %at($C24F22, $C24F46)
EnemyArmTurn:
    ldx.b actor_now
    sta.b actor_scratch_1
    lda.w actor_struck_choice,x
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    sec
    sbc.b actor_scratch_2
    beq .L3
    bmi .L1
    cmp.w #$0004
    beq .L4
    bcc .L2
    lda.b actor_scratch_2
    clc
    adc.w #$0008
    sta.b actor_scratch_2
    bra .L2
.L1:
    cmp.w #$FFFC
    beq .L4
    bcs .L2
    lda.b actor_scratch_1
    clc
    adc.w #$0008
    sta.b actor_scratch_1
.L2:
    lda.b actor_scratch_1
    sec
    sbc.b actor_scratch_2
    bmi .L5
    bra .L6
.L3:
    lda.w actor_struck_choice,x
    rts
.L4:
    lda.w #$0001
    jsr.w ActorRandom
    beq .L6
.L5:
    ldx.b actor_now
    lda.w actor_struck_choice,x
    dec a
    and.w #$0007
    rts
.L6:
    ldx.b actor_now
    lda.w actor_struck_choice,x
    inc a
    and.w #$0007
    rts

; The jump table of EnemyArmUpdate.
    %at($C24B13, $C24B37)
EnemyArmStateTable:
    dw lo16(EnemyArmStart)
    dw lo16(EnemyArmComeUp)
    dw lo16(EnemyArmGoUnder)
    dw lo16(EnemyArmUnderGround)
    dw lo16(EnemyArmGrow)
    dw lo16(EnemyArmStretched)
    dw lo16(EnemyArmShrink)
    dw lo16(EnemyArmHurt)
    dw lo16(EnemyArmWait)
    dw lo16(EnemyArmFallApart)
