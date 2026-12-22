; The arms of the boss with two arms on chains: what an arm does, one routine for each order and state.

; @routine C2:59F7 EnemyChainArmGrow
; WHAT IT DOES: Start of an arm: at rest, with no memory of where its links were.
; HOW: Clears its fields, puts it in play with the hanging state, clears its $100 bytes of history in
; $7E:F500 ($200 bytes from arm to arm) and makes its picture.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C259F7, $C25A0F)
EnemyChainArmGrow:
    stz.w actor_animation_runs,x
    stz.w actor_mood+1,x
    stz.w actor_first_script,x
    stz.w actor_struck_script,x
    stz.w actor_strike_box,x
    stz.w actor_strike_box+2,x
    stz.w actor_attack_choice,x
    stz.w actor_struck_choice,x
    stz.w actor_move_choice,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #lo16(EnemyChainArmHang)
    sta.w actor_routine,x
    ldy.w #$0080
    lda.w actor_step,x
    xba
    asl a
    tax
    lda.w #$0000
.L1:
    sta.w arm_link_history,x
    inx
    inx
    dey
    bne .L1
    ldx.b actor_now
    jsr.w EnemyChainArmPicture
    clc
    rts

; @routine C2:5A41 EnemyChainArmFold
; WHAT IT DOES: Order 6: the arm folds up and is out of the fight for a while.
; HOW: $83 becomes $FFFF, which marks it as folded, the movement stops. How long it stays away depends on
; the body's form: $FFFF frames for the first, 64 for the second. The first step of folding comes at once.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25A41, $C25A59)
EnemyChainArmFold:
    dec.w actor_mood+1,x
    stz.w actor_move_routine,x
    stz.w actor_step_routine+1,x
    lda.w #lo16(EnemyChainArmFoldStep)
    sta.w actor_routine,x
    ldy.w actor_owner,x
    lda.w actor_variant,y
    bne .L1
    lda.w #$FFFF
    sta.w actor_step_time+1,x
    bra EnemyChainArmFoldStep
.L1:
    lda.w #$0040
    sta.w actor_step_time+1,x

; @routine C2:5A66 EnemyChainArmFoldStep
; WHAT IT DOES: A frame of the folding: a burst runs along the six pieces from the tip up.
; HOW: The step count in $49 grows by 2 a frame. The tip shows tile $1A4 plus the count, each piece before
; it two less; from $AA on the tile stays at $AA, below $A4 the piece and those before it are not reached
; yet. When all six were, the arm goes to the state in which it is away. Sound $15 each frame. Order 4 of
; the body is taken up here; the clearing of $81 after that uses the register the order routine leaves, 8,
; and so writes to $7E:0089, a slip in the original without effect on the order.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25A66, $C25A7E)
EnemyChainArmFoldStep:
    lda.w #$1AA4
    clc
    adc.w actor_step_routine+1,x
    sta.b boss_scratch_1
    lda.b actor_pieces_now
    clc
    adc.w #$0014
    tax
    ldy.w #$0006
.L1:
    lda.b boss_scratch_1
    and.w #$01FF
    cmp.w #$00AA
    bcc .L2
    lda.w #$1AAA
    bra .L3
.L2:
    lda.b boss_scratch_1
.L3:
    sta.w hero_x+1,x
    lda.b boss_scratch_1
    sec
    sbc.w #$0002
    sta.b boss_scratch_1
    and.w #$01FF
    cmp.w #$00A4
    bcc .L4
    dex
    dex
    dex
    dex
    dey
    bne .L1
    ldx.b actor_now
    lda.w #lo16(EnemyChainArmAway)
    sta.w actor_routine,x
.L4:
    ldx.b actor_now
    inc.w actor_step_routine+1,x
    inc.w actor_step_routine+1,x
    lda.w #$0015
    ldx.w #$000F
    jsr.w SoundActorEffect
    ldx.b actor_now
    lda.w actor_spell_waits+1,x
    cmp.w #$0004
    bne .L5
    jsr.w EnemyChainArmTakeOrder
.L5:
    stz.w actor_spell_waits+1,x
    clc
    rts

; @routine C2:5ACF EnemyChainArmAway
; WHAT IT DOES: The folded arm is not there; when its time is up it grows anew.
; HOW: A piece count of 0 shows nothing. When $15 has run down the arm goes back to its start and the
; body's limit for the next folding is worked out anew. In that one frame the rest of the routine works on
; the body's record in place of the arm's, a slip in the original.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25ACF, $C25AE7)
EnemyChainArmAway:
    ldy.b actor_pieces_now
    lda.w #$0000
    sta.w actor_in_use,y
    dec.w actor_step_time+1,x
    bne .L1
    lda.w #lo16(EnemyChainArmGrow)
    sta.w actor_routine,x
    stz.w actor_mood+1,x
    lda.w actor_owner,x
    tax
    jsr.w EnemyChainArmsBodySetLimit
.L1:
    lda.w actor_spell_waits+1,x
    cmp.w #$0004
    bne .L2
    jsr.w EnemyChainArmTakeOrder
.L2:
    stz.w actor_spell_waits+1,x
    clc
    rts

; @routine C2:5AFC EnemyChainArmWave
; WHAT IT DOES: Order 2: the arm waves about after the body was hit.
; HOW: Sets the movement and the waiting state, both counts at 0.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25AFC, $C25B14)
EnemyChainArmWave:
    lda.w #lo16(EnemyChainArmWaveMove)
    sta.w actor_move_routine,x
    stz.w actor_step_routine+1,x
    lda.w #lo16(EnemyChainArmWaveWait)
    sta.w actor_routine,x
    stz.w actor_frames,x

; @routine C2:5B0E EnemyChainArmWaveWait
; WHAT IT DOES: Nothing while the arm waves: the movement routine does it all.
; HOW: Only hands back that the actor stays.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C25B0E, $C25B26)
EnemyChainArmWaveWait:
    clc
    rts

; @routine C2:5B10 EnemyChainArmWaveMove
; WHAT IT DOES: Movement each frame while the arm waves, and the decision when to stop.
; HOW: At 64 frames, or as soon as the low two bits of the body's $190 are off, it ends: with a strike if
; the body's attack count is past half its time, else hanging again. Every 32 frames a new random push is
; taken at full strength. The tip turns through eight pictures, two frames each.
; WAITS: no.
; Entry: self, the arm's record. Exit: nothing.
    %at($C25B10, $C25B28)
EnemyChainArmWaveMove:
    lda.w actor_frames,x
    cmp.w #$0040
    beq .L1
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bit.w #$0003
    bne .L3
.L1:
    ldy.w actor_owner,x
    lda.w actor_pause,y
    lsr a
    cmp.w actor_rested,y
    bcs .L2
    lda.w #lo16(EnemyChainArmStrike)
    sta.w actor_routine,x
    bra .L3
.L2:
    lda.w #lo16(EnemyChainArmHang)
    sta.w actor_routine,x
.L3:
    lda.w actor_step_routine+1,x
    bit.w #$001F
    bne .L4
    jsr.w EnemyChainArmChooseSway
    lda.w actor_step_table,x
    sta.w actor_first_script,x
    lda.w actor_vanish_routine,x
    sta.w actor_struck_script,x
.L4:
    lda.w actor_step_routine+1,x
    inc a
    sta.w actor_step_routine+1,x
    lsr a
    and.w #$000E
    tax
    lda.l arm_tip_tiles,x
    ldx.b actor_now
    sta.w actor_start_routine,x
    jsr.w EnemyChainArmMoveTip
    jsr.w EnemyChainArmCarryOn
    jsr.w EnemyChainArmTipOpen
    clc
    rts

; @routine C2:5B74 EnemyChainArmEnd
; WHAT IT DOES: Order 4: the arm stays still until the beaten body bursts, then goes.
; HOW: Movement off; done when the body's state is 2.
; WAITS: no.
; Entry: self, the arm's record. Exit: true when the arm is to go.
    %at($C25B74, $C25B8C)
EnemyChainArmEnd:
    stz.w actor_move_routine,x
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0002
    bne .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:5B86 EnemyChainArmStrike
; WHAT IT DOES: Order 3: the arm strikes at the character it was given.
; HOW: The angle from the tip to him, times 4, goes through the cosine and sine. Eight times each is the
; speed the arm works up to ($76, $78), four times each the other way the speed it starts with ($BC, $BE),
; so that it draws back first.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25B86, $C25B9E)
EnemyChainArmStrike:
    lda.w actor_nearest_hero,x
    asl a
    xba
    clc
    adc.w #$E000
    tay
    lda.w hero_x,y
    sta.b multiply_a
    lda.w hero_y,y
    sta.b multiply_b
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
    sta.b product_low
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
    sta.b remainder
    jsr.w ActorDirectionOf256
    asl a
    asl a
    sta.b boss_scratch_2
    jsr.w ActorCosine
    pha
    ldx.b actor_now
    asl a
    asl a
    asl a
    sta.w actor_step_table,x
    pla
    eor.w #$FFFF
    inc a
    asl a
    asl a
    sta.w actor_first_script,x
    lda.b boss_scratch_2
    jsr.w ActorSine
    ldx.b actor_now
    pha
    asl a
    asl a
    asl a
    sta.w actor_vanish_routine,x
    pla
    eor.w #$FFFF
    inc a
    asl a
    asl a
    sta.w actor_struck_script,x
    lda.w #lo16(EnemyChainArmStrikeMove)
    sta.w actor_move_routine,x
    lda.w #lo16(EnemyChainArmStrikeUpdate)
    sta.w actor_routine,x
    stz.w actor_frames,x

; @routine C2:5C06 EnemyChainArmStrikeUpdate
; WHAT IT DOES: A frame of the strike: the tip turns to the nearest character.
; HOW: The movement routine does the rest.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C25C06, $C25C1E)
EnemyChainArmStrikeUpdate:
    jsr.w EnemyChainArmTipLook
    clc
    rts

; @routine C2:5C0B EnemyChainArmStrikeMove
; WHAT IT DOES: Movement each frame of the strike: flies out, hits, and ends when the arm is at full
; length.
; HOW: The full length is $38 dots along either axis. Until then only an order of the body can end it. At
; full length the speeds are cleared and the arm goes over to coming back; an order that waits is taken up
; even so. The clearing of $C2 that follows uses the register the order routine leaves, so with an order it
; goes to low memory, a slip in the original.
; WAITS: no.
; Entry: self, the arm's record. Exit: nothing.
    %at($C25C0B, $C25C23)
EnemyChainArmStrikeMove:
    lda.w actor_move_choice,x
    inc a
    and.w #$000F
    sta.w actor_move_choice,x
    jsr.w EnemyChainArmFollowBody
    jsr.w EnemyChainArmTrailLinks
    jsr.w EnemyChainArmPicture
    jsr.w EnemyChainArmTipOpen
    jsr.w EnemyChainArmHitHeroes
    jsr.w EnemyChainArmGainSpeed
    ldy.w #$0002
.L1:
    lda.w actor_attack_choice,x
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    cmp.w #$3800
    bcs .L3
    inx
    inx
    dey
    bne .L1
    ldx.b actor_now
    jsr.w EnemyChainArmTakeOrder
    rts
.L3:
    ldx.b actor_now
    jsr.w EnemyChainArmTipClosed
    stz.w actor_vanish_routine,x
    stz.w actor_step_table,x
    stz.w actor_first_script,x
    stz.w actor_struck_script,x
    lda.w #lo16(EnemyChainArmReturn)
    sta.w actor_routine,x
    jsr.w EnemyChainArmTakeOrder
    stz.w actor_strike_box+2,x
    rts

; @routine C2:5C61 EnemyChainArmReturn
; WHAT IT DOES: Order 5, and the end of a strike: the arm comes back.
; HOW: Sets the movement and the waiting state, the count at 0.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25C61, $C25C79)
EnemyChainArmReturn:
    lda.w #lo16(EnemyChainArmReturnMove)
    sta.w actor_move_routine,x
    lda.w #lo16(EnemyChainArmReturnWait)
    sta.w actor_routine,x
    stz.w actor_frames,x

; @routine C2:5C70 EnemyChainArmReturnWait
; WHAT IT DOES: After 16 frames of coming back the arm hangs again.
; HOW: Watches the frame count in $96.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25C70, $C25C88)
EnemyChainArmReturnWait:
    lda.w actor_frames,x
    cmp.w #$0010
    bcc .L1
    lda.w #lo16(EnemyChainArmHang)
    sta.w actor_routine,x
.L1:
    clc
    rts

; @routine C2:5C80 EnemyChainArmReturnMove
; WHAT IT DOES: Movement each frame while the arm comes back to its place of rest.
; HOW: The speed is a sixteenth of the way still to go. The places of rest are in a table, 4 dots to either
; side and 24 up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25C80, $C25C98)
EnemyChainArmReturnMove:
    jsr.w EnemyChainArmCarryOn
    ldx.b actor_now
    lda.w actor_step,x
    asl a
    asl a
    tax
    lda.l arm_rest_places,x
    sta.b boss_scratch_2
    lda.l arm_rest_places+2,x
    sta.b boss_scratch_1
    ldx.b actor_now
    lda.b boss_scratch_2
    sec
    sbc.w actor_attack_choice,x
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    sta.w actor_first_script,x
    lda.b boss_scratch_1
    sec
    sbc.w actor_struck_choice,x
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    jsr.w EnemyChainArmHalve
    sta.w actor_struck_script,x
    jsr.w EnemyChainArmMoveTip
    clc
    rts

; @routine C2:5CC8 EnemyChainArmHang
; WHAT IT DOES: The state of rest: the arm hangs and sways.
; HOW: Sets the movement and the waiting state, and moves the tip by one 256th of a dot.
; WAITS: no.
; Entry: self, the arm's record. Exit: false, the actor stays.
    %at($C25CC8, $C25CE0)
EnemyChainArmHang:
    inc.w actor_attack_choice,x
    lda.w #lo16(EnemyChainArmHangMove)
    sta.w actor_move_routine,x
    lda.w #lo16(EnemyChainArmHangWait)
    sta.w actor_routine,x

; @routine C2:5CD7 EnemyChainArmHangWait
; WHAT IT DOES: Nothing while the arm hangs: the movement routine does it all.
; HOW: Only hands back that the actor stays.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C25CD7, $C25CEF)
EnemyChainArmHangWait:
    clc
    rts

; @routine C2:5CD9 EnemyChainArmHangMove
; WHAT IT DOES: Movement each frame while the arm hangs: it sways and its tip watches the characters.
; HOW: Every 32 frames, by the count in $15, the speed it works up to is chosen anew.
; WAITS: no.
; Entry: self, the arm's record. Exit: nothing.
    %at($C25CD9, $C25CF1)
EnemyChainArmHangMove:
    dec.w actor_step_time+1,x
    lda.w actor_step_time+1,x
    bit.w #$001F
    bne .L1
    jsr.w EnemyChainArmChooseSway
.L1:
    jsr.w EnemyChainArmTipLook
    jsr.w EnemyChainArmCarryOn
    jsr.w EnemyChainArmGainSpeed
    rts
