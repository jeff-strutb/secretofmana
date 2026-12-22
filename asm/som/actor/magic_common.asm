; What the actors that show a boss's spell have in common, and the first step of each kind.

; @routine C2:98DA MagicShowPlace
; WHAT IT DOES: Puts a spell's actor in play with no height and no fractions in its place.
; HOW: Marks the record as in use, clears both fractions and the height, sets byte $0B to 1.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C298DA, $C298CF)
MagicShowPlace:
    lda.w #$0001
    sta.w actor_in_use,x
    stz.w actor_x_part,x
    stz.w actor_y_part,x
    stz.w actor_altitude_part,x
    stz.w actor_altitude,x
    sep #$20
    lda.b #$01
    sta.w actor_plane,x
    rep #$20
    rts

; @routine C2:98F6 MagicTargetReact
; WHAT IT DOES: Asks the character a spell is aimed at to react to it.
; HOW: Puts the code $19 into $1E5 of the character's record, unless its state bits or a busy $60 forbid it.
; WAITS: no.
; Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
    %at($C298F6, $C298EB)
MagicTargetReact:
    ldy.w actor_script_place,x
    lda.w actor_conditions,y
    and.w #$C568
    bne .L2
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.b #$19
    sta.w actor_act_wanted,y
.L1:
    rep #$20
.L2:
    rts

; @routine C2:9910 MagicTargetHold
; WHAT IT DOES: Keeps the character a spell is aimed at in its grip for the next moment.
; HOW: Sets bit 0 of the state bits in $190 and the count of $1B4 to 32, unless the state bits forbid it.
; WAITS: no.
; Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
    %at($C29910, $C29905)
MagicTargetHold:
    ldy.w actor_script_place,x
    lda.w actor_conditions,y
    and.w #$C568
    bne .L1
    sep #$20
    lda.b #$01
    ora.w actor_conditions,y
    sta.w actor_conditions,y
    lda.b #$20
    sta.w actor_held_time,y
    rep #$20
.L1:
    rts

; @routine C2:992D MagicTargetFree
; WHAT IT DOES: Lets go of the character a spell was aimed at.
; HOW: Clears bit 0 of the state bits in $190.
; WAITS: no.
; Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
    %at($C2992D, $C29922)
MagicTargetFree:
    ldy.w actor_script_place,x
    sep #$20
    lda.b #$FE
    and.w actor_conditions,y
    sta.w actor_conditions,y
    rep #$20
    rts

; @routine C2:993D MagicMoveOnTarget
; WHAT IT DOES: Movement each frame: keeps the spell's picture on the character it is aimed at.
; HOW: Copies the character's place.
; WAITS: no.
; Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
    %at($C2993D, $C29932)
MagicMoveOnTarget:
    ldy.w actor_script_place,x
    lda.w hero_x,y
    sta.w actor_map_x,x
    lda.w hero_y,y
    sta.w actor_map_y,x
    rts

; @routine C2:994D MagicStrikeUpdate
; WHAT IT DOES: Runs a plain spell: a sign at the caster, then a picture on each target.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2994D, $C29942)
MagicStrikeUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicStrikeStateTable,x)

; @routine C2:995D MagicBoltUpdate
; WHAT IT DOES: Runs a spell that flies from the caster to the target.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2995D, $C29952)
MagicBoltUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicBoltStateTable,x)

; @routine C2:996D MagicShimmerUpdate
; WHAT IT DOES: Runs a short spell on each target in turn.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2996D, $C29962)
MagicShimmerUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicShimmerStateTable,x)

; @routine C2:997D MagicPlainUpdate
; WHAT IT DOES: Runs a spell that shows nothing on its targets but their reaction.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2997D, $C29972)
MagicPlainUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicPlainStateTable,x)

; @routine C2:998D MagicColourUpdate
; WHAT IT DOES: Runs a spell whose picture changes colours while it stands on the target.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2998D, $C29982)
MagicColourUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicColourStateTable,x)

; @routine C2:999D MagicPullUpdate
; WHAT IT DOES: Runs a spell that drags the target to the caster.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C2999D, $C29992)
MagicPullUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicPullStateTable,x)

; @routine C2:99AD MagicHoldUpdate
; WHAT IT DOES: Runs a spell that holds each target until its animation is over.
; HOW: Gives up if the caster is beaten; else the state number picks the routine. The top bit of the state
; number, always 0, goes along as the carry, which the last state hands back.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C299AD, $C299A2)
MagicHoldUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicHoldStateTable,x)

; @routine C2:99BD MagicDropUpdate
; WHAT IT DOES: Runs a spell that falls on the target from high up.
; HOW: Gives up if the caster is beaten; else the state number picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the spell is over.
    %at($C299BD, $C299B2)
MagicDropUpdate:
    ldy.w actor_owner,x
    lda.w actor_conditions,y
    bmi MagicGiveUp
    lda.w actor_state,x
    asl a
    tax
    jmp.w (MagicDropStateTable,x)

; @routine C2:99CD MagicGiveUp
; WHAT IT DOES: Ends a spell whose caster is beaten.
; HOW: Hands back carry set, which takes the actor away.
; WAITS: no.
; Entry: nothing. Exit: true, the actor is done.
    %at($C299CD, $C299C2)
MagicGiveUp:
    sec
    rts

; @routine C2:9A01 MagicCastSign
; WHAT IT DOES: State 0 of most spells: shows the spell's text and its sign at the caster.
; HOW: The spell number ($B4) gives the text, the animation and the sound, each from its table. Field $22 is
; set to $7FF; the actor is then put in play.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29A01, $C299F6)
MagicCastSign:
    ldx.b actor_now
    lda.w actor_start_routine,x
    jsl StatusDoorMessage
    ldx.b actor_now
    lda.w actor_start_routine,x
    asl a
    tax
    lda.l magic_sign_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    jsr.w MagicCastSound
    inc.w actor_state,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    jsr.w MagicShowPlace
    clc
    rts

; @routine C2:9A2B MagicCastSound
; WHAT IT DOES: Plays the sound of a spell being cast.
; HOW: By the spell number, from a table of words; 0 is silence.
; WAITS: no.
; Entry: self, the actor's record. Exit: the record of the actor now running.
    %at($C29A2B, $C29A20)
MagicCastSound:
    lda.w actor_start_routine,x
    asl a
    tax
    lda.l magic_cast_sounds,x
    beq .L1
    ldx.w #$000F
    jsr.w SoundActorEffect
.L1:
    ldx.b actor_now
    rts

; @routine C2:9A67 MagicFirstTarget
; WHAT IT DOES: Shows the spell on its first target.
; HOW: Moves the target number ($B8) on by one, sets the frame count back, puts the actor in play and
; starts the picture.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29A67, $C29A5C)
MagicFirstTarget:
    inc.w actor_attack_choice,x
    stz.w actor_frames,x
    jsr.w MagicShowPlace
    jsr.w MagicShowOnTarget
    rts

; @routine C2:9A74 MagicNextTarget
; WHAT IT DOES: Goes on to the next character if the spell is aimed at all of them.
; HOW: Bit 2 of the target number ($B8) says all; its low bits are the next character. Characters that are
; not in play or are beaten are passed over.
; WAITS: no.
; Entry: nothing. Exit: true when there is no target left.
    %at($C29A74, $C29A69)
MagicNextTarget:
    ldx.b actor_now
    lda.w actor_attack_choice,x
    bit.w #$0004
    beq .L1
    cmp.w #$0007
    bcs .L1
    and.w #$0003
    xba
    asl a
    clc
    adc.w #$E000
    sta.w actor_script_place,x
    inc.w actor_attack_choice,x
    tax
    lda.w actor_in_use,x
    cmp.w #$0001
    bne MagicNextTarget
    lda.w actor_conditions,x
    bmi MagicNextTarget
    ldx.b actor_now
    stz.w actor_frames,x
    jsr.w MagicShowPlace
    jsr.w MagicShowOnTarget
    clc
    rts
.L1:
    sec
    rts

; @routine C2:9AAF MagicShowOnTarget
; WHAT IT DOES: Starts the spell's picture and sound on its target and makes the target react.
; HOW: Animation and sound come from tables by the spell number. The first palette ($B6) becomes the one
; shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C29AAF, $C29AA4)
MagicShowOnTarget:
    ldx.b actor_now
    lda.w actor_start_routine,x
    asl a
    tax
    lda.l magic_hit_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    jsr.w MagicHitSound
    jsr.w MagicMoveOnTarget
    lda.w actor_move_choice,x
    sta.w actor_first_script,x
    jsr.w MagicTargetReact
    ldx.b actor_now
    rts

; @routine C2:9AD1 MagicHitSound
; WHAT IT DOES: Plays the sound of a spell reaching its target.
; HOW: By the spell number, from a table of words; 0 is silence.
; WAITS: no.
; Entry: self, the actor's record. Exit: the record of the actor now running.
    %at($C29AD1, $C29AC6)
MagicHitSound:
    lda.w actor_start_routine,x
    asl a
    tax
    lda.l magic_hit_sounds,x
    beq .L1
    ldx.w #$000F
    jsr.w SoundActorEffect
.L1:
    ldx.b actor_now
    rts

; @routine C2:9E55 MagicTargetDragged
; WHAT IT DOES: Asks the character to react to having been dragged to the caster.
; HOW: Puts the code $24 into $1E5 of the character's record, unless its state bits or a busy $60 forbid it.
; WAITS: no.
; Entry: self, the actor's record, with the target's in $B2. Exit: nothing.
    %at($C29E55, $C29E4A)
MagicTargetDragged:
    ldy.w actor_script_place,x
    lda.w actor_conditions,y
    and.w #$C568
    bne .L2
    sep #$20
    lda.w actor_effect,y
    bne .L1
    lda.b #$24
    sta.w actor_act_wanted,y
.L1:
    rep #$20
.L2:
    rts

; @routine C2:9FBD MagicTargetHit
; WHAT IT DOES: The spell takes effect: marks caster and target as having met, so that the harm is worked
; out.
; HOW: Lets go of the target; the caster's bit goes into $59 of the target's record, the target's bit
; into $5A of the record of this actor.
; WAITS: no.
; Entry: self, the actor's record, with the caster's in $B0 and the target's in $B2. Exit: nothing.
    %at($C29FBD, $C29FB2)
MagicTargetHit:
    jsr.w MagicTargetFree
    ldy.w actor_script_place,x
    lda.w actor_owner,x
    sec
    sbc.w #$E600
    lsr a
    xba
    tax
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    rep #$20
    ldx.b actor_now
    lda.w actor_script_place,x
    sec
    sbc.w #$E000
    lsr a
    xba
    tax
    ldy.b actor_now
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    rts

if !JP == 0
; @routine C2:9FF8 MagicTargetHitTail
; WHAT IT DOES: Three instructions left over behind the routine before, a second copy of its end.
; HOW: Stores a word at $5A of a record. Nothing found calls it, and only the US version has it.
; WAITS: no.
; Entry: bits, the word; self, the actor's record. Exit: nothing.
    %at($C29FF8, $C29FF8)
MagicTargetHitTail:
    sta.w actor_has_hit,y
    rep #$20
    rts
endif

; The jump table of MagicStrikeUpdate.
    %at($C299CF, $C299C4)
MagicStrikeStateTable:
    dw lo16(MagicCastSign)
    dw lo16(MagicStrikeBegin)
    dw lo16(MagicStrikeShow)

; The jump table of MagicBoltUpdate.
    %at($C299D5, $C299CA)
MagicBoltStateTable:
    dw lo16(MagicCastSign)
    dw lo16(MagicBoltBegin)
    dw lo16(MagicBoltFly)

; The jump table of MagicShimmerUpdate.
    %at($C299DB, $C299D0)
MagicShimmerStateTable:
    dw lo16(MagicCastSign)
    dw lo16(MagicShimmerBegin)
    dw lo16(MagicShimmerShow)

; The jump table of MagicPlainUpdate.
    %at($C299E1, $C299D6)
MagicPlainStateTable:
    dw lo16(MagicCastSign)
    dw lo16(MagicPlainBegin)
    dw lo16(MagicPlainShow)

; The jump table of MagicColourUpdate.
    %at($C299E7, $C299DC)
MagicColourStateTable:
    dw lo16(MagicCastSign)
    dw lo16(MagicStrikeBegin)
    dw lo16(MagicColourShow)

; The jump table of MagicPullUpdate.
    %at($C299ED, $C299E2)
MagicPullStateTable:
    dw lo16(MagicPullStart)
    dw lo16(MagicPullBegin)
    dw lo16(MagicPullDrag)
    dw lo16(MagicPullEnd)

; The jump table of MagicHoldUpdate.
    %at($C299F5, $C299EA)
MagicHoldStateTable:
    dw lo16(MagicHoldStart)
    dw lo16(MagicHoldBegin)
    dw lo16(MagicHoldShow)

; The jump table of MagicDropUpdate.
    %at($C299FB, $C299F0)
MagicDropStateTable:
    dw lo16(MagicDropStart)
    dw lo16(MagicDropFall)
    dw lo16(MagicDropLand)
