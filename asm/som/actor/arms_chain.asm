; The arms of the boss with two arms on chains: speed, the links that trail after the tip, the picture.

; @routine C2:5CF1 EnemyChainArmMoveTip
; WHAT IT DOES: Moves the arm's tip on by its speed.
; HOW: Not while the body's $60 has one of its top three bits on, except $40 alone. Place and speed are in
; 256ths of a dot from the shoulder ($B8, $BA and $BC, $BE); a step that would lead $50 dots away or more
; is left out for that axis.
; WAITS: no.
; Entry: nothing. Exit: the arm's record.
    %at($C25CF1, $C25D09)
EnemyChainArmMoveTip:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_effect,y
    and.w #$00FF
    cmp.w #$0040
    beq .L1
    bit.w #$00E0
    beq .L1
    rts
.L1:
    ldx.b actor_now
    ldy.w #$0002
.L2:
    lda.w actor_first_script,x
    clc
    adc.w actor_attack_choice,x
    sta.b boss_scratch_1
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    cmp.w #$5000
    bcs .L4
    lda.b boss_scratch_1
    sta.w actor_attack_choice,x
.L4:
    inx
    inx
    dey
    bne .L2
    ldx.b actor_now
    rts

; @routine C2:5D2D EnemyChainArmGainSpeed
; WHAT IT DOES: Brings the arm's speed nearer to the one it works up to, then moves the tip.
; HOW: For each axis a 32nd of the difference between $76, $78 and $BC, $BE.
; WAITS: no.
; Entry: nothing. Exit: the arm's record.
    %at($C25D2D, $C25D45)
EnemyChainArmGainSpeed:
    ldx.b actor_now
    ldy.w #$0002
.L1:
    lda.w actor_step_table,x
    sec
    sbc.w actor_first_script,x
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    sta.b boss_scratch_1
    lda.w actor_first_script,x
    clc
    adc.b boss_scratch_1
    sta.w actor_first_script,x
    inx
    inx
    dey
    bne .L1
    jsr.w EnemyChainArmMoveTip
    rts

; @routine C2:5D5C EnemyChainArmFollowBody
; WHAT IT DOES: Puts the arm's shoulder where the body is.
; HOW: Arm 0 is 6 dots to the left, arm 1 as much to the right, both 32 up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25D5C, $C25D74)
EnemyChainArmFollowBody:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_step,x
    bne .L1
    lda.w actor_map_x,y
    sec
    sbc.w #$0006
    sta.w actor_map_x,x
    bra .L2
.L1:
    lda.w actor_map_x,y
    clc
    adc.w #$0006
    sta.w actor_map_x,x
.L2:
    lda.w actor_map_y,y
    sec
    sbc.w #$0020
    sta.w actor_map_y,x
    rts

; @routine C2:5D87 EnemyChainArmTipLook
; WHAT IT DOES: Turns the arm's tip to the nearest character.
; HOW: The record's place is set to the tip's for as long as the character and his direction are looked
; for, then put back. The direction, one of 8, picks the tip's tile word.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25D87, $C25D9F)
EnemyChainArmTipLook:
    ldx.b actor_now
    lda.w actor_map_x,x
    pha
    lda.w actor_map_y,x
    pha
    lda.w actor_attack_choice,x
    php
    xba
    and.w #$00FF
    plp
    bpl .L1
    ora.w #$FF00
.L1:
    clc
    adc.w actor_map_x,x
    sta.w actor_map_x,x
    lda.w actor_struck_choice,x
    php
    xba
    and.w #$00FF
    plp
    bpl .L2
    ora.w #$FF00
.L2:
    clc
    adc.w actor_map_y,x
    sta.w actor_map_y,x
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    asl a
    tax
    lda.l arm_tip_tiles,x
    ldx.b actor_now
    sta.w actor_start_routine,x
    pla
    sta.w actor_map_y,x
    pla
    sta.w actor_map_x,x
    rts

if !JP
; @routine_jp C2:5DF7 EnemyChainArmTipTilesAsCode
; WHAT IT DOES: Nothing the game ever does: these 16 bytes are the table of the tip's tile words.
; HOW: Read as instructions the words make two calls, which jump through $0233 and unpack a picture, and
; run on into the routine after the table. The registers and flags they would pull were never pushed, so
; running them would wreck the stack.
; WAITS: no.
; Entry: value, whatever the accumulator holds. Exit: nothing.
    %at($C25DF7, $C25DF7)
EnemyChainArmTipTilesAsCode:
    plp
    dec a
    bit.b unread_code_operand
    jsr.w ActorSetupJump
    ply
    plp
    ply
    bit.b actor_source+1
    jsr.w EffectUnpackPiece
    dec a
endif

; @routine C2:5DEF EnemyChainArmChooseSway
; WHAT IT DOES: Chooses the speed the arm works up to while it sways: roughly toward its place of rest.
; HOW: The angle from the tip to the place of rest, times 4, with a random part of $40 either way. The
; cosine twice over goes to $76, the sine plus a random 0 to $7F to $78.
; WAITS: no.
; Entry: nothing. Exit: the arm's record.
    %at($C25DEF, $C25E07)
EnemyChainArmChooseSway:
    lda.w #$007F
    jsr.w ActorRandom
    sec
    sbc.w #$0040
    sta.b boss_scratch_1
    ldy.b actor_now
    lda.w actor_step,y
    asl a
    asl a
    tax
    lda.l arm_rest_places,x
    sta.b multiply_a
    lda.l arm_rest_places+2,x
    sta.b multiply_b
    lda.w actor_attack_choice,y
    sta.b product_low
    lda.w actor_struck_choice,y
    sta.b remainder
    jsr.w ActorDirectionOf256
    asl a
    asl a
    clc
    adc.b boss_scratch_1
    ldx.b actor_now
    sta.b boss_scratch_1
    jsr.w ActorCosine
    asl a
    ldx.b actor_now
    sta.w actor_step_table,x
    lda.b boss_scratch_1
    jsr.w ActorSine
    sta.b boss_scratch_1
    lda.w #$007F
    jsr.w ActorRandom
    clc
    adc.b boss_scratch_1
    ldx.b actor_now
    sta.w actor_vanish_routine,x
    rts

; @routine C2:5E44 EnemyChainArmCarryOn
; WHAT IT DOES: What every movement but the strike has in common: orders, shoulder, links, picture.
; HOW: The history goes on to its next frame of 16, then the four steps in turn.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25E44, $C25E5C)
EnemyChainArmCarryOn:
    ldx.b actor_now
    lda.w actor_move_choice,x
    inc a
    and.w #$000F
    sta.w actor_move_choice,x
    jsr.w EnemyChainArmTakeOrder
    jsr.w EnemyChainArmFollowBody
    jsr.w EnemyChainArmTrailLinks
    jsr.w EnemyChainArmPicture
    rts

; @routine C2:5E5D EnemyChainArmHitHeroes
; WHAT IT DOES: Lets the arm's tip hit a character.
; HOW: The hit box is 16 by 16 at the tip's whole dots; the common routine marks who was hit.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25E5D, $C25E75)
EnemyChainArmHitHeroes:
    ldx.b actor_now
    sep #$20
    lda.w actor_attack_choice+1,x
    sta.w actor_strike_box,x
    lda.w actor_struck_choice+1,x
    sta.w actor_strike_box+1,x
    lda.b #$10
    sta.w actor_strike_box+2,x
    sta.w actor_strike_box+3,x
    rep #$20
    jsr.w ActorOwnerHitsHero
    rts

; @routine C2:5E7B EnemyChainArmTipOpen
; WHAT IT DOES: Shows the tip in its other picture, for a strike or a wave.
; HOW: Sets bit 6 of the tile word of the sixth piece.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25E7B, $C25E93)
EnemyChainArmTipOpen:
    lda.b actor_pieces_now
    clc
    adc.w #$0015
    tay
    lda.w hero_x,y
    ora.w #$0040
    sta.w hero_x,y
    rts

; @routine C2:5E8C EnemyChainArmTipClosed
; WHAT IT DOES: Shows the tip in its usual picture again.
; HOW: Clears bit 6 of the tile word of the sixth piece.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25E8C, $C25EA4)
EnemyChainArmTipClosed:
    lda.b actor_pieces_now
    clc
    adc.w #$0015
    tay
    lda.w hero_x,y
    and.w #$FFBF
    sta.w hero_x,y
    rts

; @routine C2:5E9D EnemyChainArmTakeOrder
; WHAT IT DOES: Takes up an order the body has put into the arm's $81.
; HOW: The hit box and the movement go off, the order is cleared, and its number picks the arm's new
; routine, which is written to $94 as well. The tip closes.
; WAITS: no.
; Entry: self, the arm's record. Exit: self if there was no order, else the order's number times 2, which
; is what the original has left in the register.
    %at($C25E9D, $C25EB5)
EnemyChainArmTakeOrder:
    ldy.b actor_now
    lda.w actor_spell_waits+1,y
    bne .L1
    clc
    rts
.L1:
    stz.w actor_strike_box+2,x
    stz.w actor_move_routine,x
    asl a
    tax
    lda.w #$0000
    sta.w actor_spell_waits+1,y
    lda.l arm_order_routines,x
    sta.w actor_routine,y
    sta.w actor_state,y
    jsr.w EnemyChainArmTipClosed
    clc
    rts

; @routine C2:5EC3 EnemyChainArmHalve
; WHAT IT DOES: Halves a number with a sign.
; HOW: Rotates the sign into the carry and back in from above. The carry it is entered with goes round once
; and has no effect.
; WAITS: no.
; Entry: value. Exit: half of it, rounded down, and the bit that fell out.
    %at($C25EC3, $C25EDB)
EnemyChainArmHalve:
    rol a
    php
    ror a
    plp
    ror a
    rts

; @routine C2:5EC9 EnemyChainArmTrailLinks
; WHAT IT DOES: Works out where the arm's four links are in this frame, so that they trail after the tip.
; HOW: Each link goes halfway between two places of the frame before: that of its neighbour toward the tip
; (for the first link the tip as it is now) and that of its neighbour toward the shoulder. For the last one
; the second place is the shoulder itself, 0. The history at $7E:F500 has $200 bytes an arm, $40 a link, 4
; a frame: across and down in 256ths of a dot.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25EC9, $C25EE1)
EnemyChainArmTrailLinks:
    ldx.b actor_now
    lda.w actor_step,x
    xba
    asl a
    sta.b arm_history_start
    lda.w actor_move_choice,x
    dec a
    bpl .L1
    lda.w #$000F
.L1:
    asl a
    asl a
    sta.b arm_history_scratch
    lda.w actor_attack_choice,x
    sta.b boss_scratch_1
    lda.w actor_struck_choice,x
    sta.b boss_scratch_2
    stz.b arm_link_now
    bra .L3
.L2:
    lda.b arm_link_now
    dec a
    xba
    lsr a
    lsr a
    clc
    adc.b arm_history_start
    adc.b arm_history_scratch
    tay
    lda.w arm_link_history,y
    sta.b boss_scratch_1
    lda.w arm_link_history+2,y
    sta.b boss_scratch_2
.L3:
    lda.b arm_link_now
    inc a
    cmp.w #$0004
    bne .L4
    lda.b boss_scratch_1
    jsr.w EnemyChainArmHalve
    sta.b boss_scratch_1
    lda.b boss_scratch_2
    jsr.w EnemyChainArmHalve
    sta.b boss_scratch_2
    bra .L5
.L4:
    xba
    lsr a
    lsr a
    clc
    adc.b arm_history_start
    adc.b arm_history_scratch
    tay
    lda.w arm_link_history,y
    clc
    adc.b boss_scratch_1
    jsr.w EnemyChainArmHalve
    sta.b boss_scratch_1
    lda.w arm_link_history+2,y
    clc
    adc.b boss_scratch_2
    jsr.w EnemyChainArmHalve
    sta.b boss_scratch_2
.L5:
    lda.b arm_link_now
    xba
    lsr a
    lsr a
    sta.b arm_history_part
    lda.w actor_move_choice,x
    asl a
    asl a
    clc
    adc.b arm_history_part
    adc.b arm_history_start
    tay
    lda.b boss_scratch_1
    sta.w arm_link_history,y
    lda.b boss_scratch_2
    sta.w arm_link_history+2,y
    inc.b arm_link_now
    lda.b arm_link_now
    cmp.w #$0004
    bne .L2
    rts

; @routine C2:5F60 EnemyChainArmPicture
; WHAT IT DOES: Makes the arm's picture: shoulder, four links, tip.
; HOW: The list at the address in $0289 starts with the number of pieces, 6, in one byte; four bytes a
; piece follow: across, down, tile word. The shoulder is 8 dots up and left, the links come from the
; history, the one nearest the shoulder first, the tip is twice as big and has its tile word in $B4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25F60, $C25F78)
EnemyChainArmPicture:
    ldy.b actor_now
    lda.w actor_step,y
    xba
    asl a
    sta.b arm_history_start
    ldx.b actor_pieces_now
    lda.w #$0006
    sta.w actor_in_use,x
    inx
    lda.w #$F7F8
    sta.w actor_in_use,x
    lda.w #$1AA0
    sta.w hero_x,x
    inx
    inx
    inx
    inx
    lda.w #$0003
    sta.b arm_history_scratch
.L1:
    ldy.b actor_now
    lda.w actor_move_choice,y
    asl a
    asl a
    sta.b arm_history_part
    lda.b arm_history_scratch
    xba
    lsr a
    lsr a
    clc
    adc.b arm_history_part
    adc.b arm_history_start
    tay
    sep #$20
    lda.w arm_link_history+1,y
    sec
    sbc.b #$08
    sta.w actor_in_use,x
    lda.w arm_link_history+3,y
    sec
    sbc.b #$08
    sta.w actor_in_use+1,x
    rep #$20
    lda.w #$1AA0
    sta.w hero_x,x
    inx
    inx
    inx
    inx
    dec.b arm_history_scratch
    bpl .L1
    ldy.b actor_now
    sep #$20
    lda.w actor_attack_choice+1,y
    sec
    sbc.b #$10
    sta.w actor_in_use,x
    lda.w actor_struck_choice+1,y
    sec
    sbc.b #$10
    sta.w actor_in_use+1,x
    rep #$20
    lda.w actor_start_routine,y
    sta.w hero_x,x
    ldx.b actor_now
    rts
