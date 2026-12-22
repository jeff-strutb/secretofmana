; The states of the actors that show a boss's spells: strike, bolt, shimmer, pull, hold and drop.

; @routine C2:9A3F MagicStrikeBegin
; WHAT IT DOES: State 1 of the plain and the colour spells: when the sign is over, shows the spell on its
; target.
; HOW: Waits for the animation to end, then the next state with its picture and the movement that follows
; the target.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29A3F, $C29A34)
MagicStrikeBegin:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    lda.w #lo16(MagicMoveOnTarget)
    sta.w actor_move_routine,x
    jsr.w MagicFirstTarget
.L1:
    clc
    rts

; @routine C2:9A54 MagicStrikeShow
; WHAT IT DOES: State 2 of a plain spell: holds the target until the picture is over, then lets it take
; effect.
; HOW: After the effect it goes on to the next target, if there is one.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29A54, $C29A49)
MagicStrikeShow:
    ldx.b actor_now
    jsr.w MagicTargetHold
    lda.w actor_animation_runs,x
    bne .L1
    jsr.w MagicTargetHit
    jsr.w MagicNextTarget
    rts
.L1:
    clc
    rts

; @routine C2:9AE5 MagicBoltBegin
; WHAT IT DOES: State 1 of a flying spell: when the sign is over, sends the bolt off.
; HOW: Waits for the animation to end, clears field $0B and aims.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29AE5, $C29ADA)
MagicBoltBegin:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    stz.w actor_plane,x
    jsr.w MagicBoltAim
.L1:
    clc
    rts

; @routine C2:9AF7 MagicBoltAim
; WHAT IT DOES: Aims the bolt at its target: speed, picture and the way the picture is turned.
; HOW: The angle to the character ($B8) is taken in sixteenths. Three tables give the animation, the two
; mirror bits of $98 and the speed on both axes with fractions. The numbers pass through work places.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29AF7, $C29AEC)
MagicBoltAim:
    lda.w actor_attack_choice,x
    jsr.w ActorHeroDirection256
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b actor_scratch_1
    asl a
    tax
    lda.l bolt_animations,x
    sta.b actor_scratch_2
    lda.l bolt_mirrors,x
    sta.b actor_scratch_3
    txa
    asl a
    asl a
    tax
    lda.l bolt_speeds,x
    sta.b actor_scratch_4
    lda.l bolt_speeds+2,x
    sta.b actor_scratch_5
    lda.l bolt_speeds+4,x
    sta.b actor_scratch_6
    lda.l bolt_speeds+6,x
    sta.b actor_scratch_7
    ldx.b actor_now
    lda.b actor_scratch_4
    sta.w actor_speed_x_part,x
    lda.b actor_scratch_5
    sta.w actor_speed_x,x
    lda.b actor_scratch_6
    sta.w actor_speed_y_part,x
    lda.b actor_scratch_7
    sta.w actor_speed_y,x
    lda.w actor_look,x
    and.w #$FF3F
    ora.b actor_scratch_3
    sta.w actor_look,x
    lda.b actor_scratch_2
    jsr.w ActorSetAnimation
    lda.w #lo16(MagicBoltMove)
    sta.w actor_move_routine,x
    stz.w actor_frames,x
    jsr.w MagicHitSound
    rts

; @routine C2:9C20 MagicBoltMove
; WHAT IT DOES: Movement each frame of the bolt, in a straight line.
; HOW: Adds the speed to the place on both axes, with fractions.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29C20, $C29C15)
MagicBoltMove:
    lda.w actor_x_part,x
    clc
    adc.w actor_speed_x_part,x
    sta.w actor_x_part,x
    lda.w actor_map_x,x
    adc.w actor_speed_x,x
    sta.w actor_map_x,x
    lda.w actor_y_part,x
    clc
    adc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    rts

; @routine C2:9C47 MagicBoltFly
; WHAT IT DOES: State 2 of a flying spell: it ends when it touches a character, or after 36 frames.
; HOW: Tries the touch first, then looks at the frame count.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29C47, $C29C3C)
MagicBoltFly:
    ldx.b actor_now
    jsr.w ActorOwnerHitsHero
    bcs .L1
    lda.w actor_frames,x
    cmp.w #$0024
.L1:
    rts

; @routine C2:9C55 MagicShimmerBegin
; WHAT IT DOES: State 1 of the short spell: shows it on the first target at once.
; HOW: The colour movement is written to the record first, but the one that follows the target replaces it
; before it can run.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29C55, $C29C4A)
MagicShimmerBegin:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #lo16(MagicShimmerColours)
    sta.w actor_move_routine,x
    stz.w actor_struck_choice,x
    stz.w actor_screen_y,x
    lda.w #lo16(MagicMoveOnTarget)
    sta.w actor_move_routine,x
    jsr.w MagicFirstTarget
    clc
    rts

; @routine C2:9C74 MagicShimmerShow
; WHAT IT DOES: State 2 of the short spell: after 12 frames it takes effect and goes on to the next target.
; HOW: Holds the target meanwhile. From the second target on, the movement is the one that makes the
; colours run, so the picture stays where it was put.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29C74, $C29C69)
MagicShimmerShow:
    ldx.b actor_now
    jsr.w MagicTargetHold
    lda.w actor_frames,x
    cmp.w #$000C
    bcc .L1
    jsr.w MagicTargetHit
    ldx.b actor_now
    lda.w #lo16(MagicShimmerColours)
    sta.w actor_move_routine,x
    stz.w actor_struck_choice,x
    jsr.w MagicNextTarget
.L1:
    rts

; @routine C2:9C93 MagicShimmerColours
; WHAT IT DOES: Makes the colours of the spell's set run round, one place every second frame.
; HOW: In the palette buffer the last colour of the last set is kept aside, colours 1 to 14 move up one from
; the top down, and the kept one becomes colour 1.
; WAITS: no.
; Entry: self, the actor's record, with a frame count in $BA. Exit: nothing.
    %at($C29C93, $C29C88)
MagicShimmerColours:
    inc.w actor_struck_choice,x
    lda.w actor_struck_choice,x
    bit.w #$0001
    bne .L2
    lda.w sprite_palette_last_row+30
    sta.b actor_scratch_1
    ldx.w #$001C
.L1:
    lda.w sprite_palette_last_row,x
    sta.w sprite_palette_last_row+2,x
    dex
    dex
    bne .L1
    lda.b actor_scratch_1
    sta.w sprite_palette_last_row+2
.L2:
    rts

; @routine C2:9CB6 MagicPlainBegin
; WHAT IT DOES: State 1 of the spell without a picture: when the sign is over, the targets react.
; HOW: Waits for the animation to end, then starts the empty animation 0.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29CB6, $C29CAB)
MagicPlainBegin:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    jsr.w MagicPlainReact
.L1:
    clc
    rts

; @routine C2:9CCE MagicPlainReact
; WHAT IT DOES: Asks the spell's target to react, or all three characters.
; HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29CCE, $C29CC3)
MagicPlainReact:
    lda.w actor_attack_choice,x
    bit.w #$0004
    bne .L1
    jsr.w MagicTargetReact
    rts
.L1:
    lda.w #$E000
    sta.w actor_script_place,x
    jsr.w MagicTargetReact
    ldx.b actor_now
    lda.w #$E200
    sta.w actor_script_place,x
    jsr.w MagicTargetReact
    ldx.b actor_now
    lda.w #$E400
    sta.w actor_script_place,x
    jsr.w MagicTargetReact
    rts

; @routine C2:9CFA MagicPlainHold
; WHAT IT DOES: Holds the spell's target, or all three characters.
; HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C29CFA, $C29CEF)
MagicPlainHold:
    lda.w actor_attack_choice,x
    bit.w #$0004
    bne .L1
    jsr.w MagicTargetHold
    rts
.L1:
    lda.w #$E000
    sta.w actor_script_place,x
    jsr.w MagicTargetHold
    ldx.b actor_now
    lda.w #$E200
    sta.w actor_script_place,x
    jsr.w MagicTargetHold
    ldx.b actor_now
    lda.w #$E400
    sta.w actor_script_place,x
    jsr.w MagicTargetHold
    rts

; @routine C2:9D26 MagicPlainShow
; WHAT IT DOES: State 2 of the spell without a picture: takes effect after three frames and is over.
; HOW: Holds the targets meanwhile.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29D26, $C29D1B)
MagicPlainShow:
    ldx.b actor_now
    jsr.w MagicPlainHold
    lda.w actor_frames,x
    cmp.w #$0003
    bcc .L1
    jsr.w MagicPlainHit
    sec
.L1:
    rts

; @routine C2:9D38 MagicPlainHit
; WHAT IT DOES: Lets the spell take effect on its target, or on all three characters.
; HOW: Bit 2 of the target number ($B8) says all; then $B2 is pointed at each in turn and stays on the third.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29D38, $C29D2D)
MagicPlainHit:
    lda.w actor_attack_choice,x
    bit.w #$0004
    bne .L1
    jsr.w MagicTargetHit
    rts
.L1:
    lda.w #$E000
    sta.w actor_script_place,x
    jsr.w MagicTargetHit
    ldx.b actor_now
    lda.w #$E200
    sta.w actor_script_place,x
    jsr.w MagicTargetHit
    ldx.b actor_now
    lda.w #$E400
    sta.w actor_script_place,x
    jsr.w MagicTargetHit
    rts

; @routine C2:9D64 MagicColourShow
; WHAT IT DOES: State 2 of the colour spell: changes the palette every frame until the picture is over.
; HOW: The palette ($BC) goes up by one from the one before the first ($B6 less 1) to the one after it and
; round again, into colour set 15. When the animation ends the spell takes effect and goes on to the next
; target.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29D64, $C29D59)
MagicColourShow:
    ldx.b actor_now
    jsr.w MagicTargetHold
    lda.w actor_animation_runs,x
    bne .L1
    jsr.w MagicTargetHit
    jsr.w MagicNextTarget
    rts
.L1:
    lda.w actor_move_choice,x
    inc a
    inc a
    sta.b actor_scratch_1
    lda.w actor_first_script,x
    inc a
    cmp.b actor_scratch_1
    bcc .L2
    lda.w actor_move_choice,x
    dec a
.L2:
    sta.w actor_first_script,x
    ldx.w #$000F
    jsr.w EffectColorsSet
    clc
    rts

; @routine C2:9D93 MagicPullStart
; WHAT IT DOES: State 0 of the dragging spell: shows the sign at the caster, without the spell's text.
; HOW: Keeps the caster's field $B8, which tells the side it drags to, in $BE; then as the common start,
; with the top bit of $98 cleared.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29D93, $C29D88)
MagicPullStart:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_attack_choice,y
    sta.w actor_struck_script,x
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
    lda.w actor_look,x
    and.w #$7FFF
    sta.w actor_look,x
    jsr.w MagicShowPlace
    clc
    rts

; @routine C2:9DC6 MagicPullBegin
; WHAT IT DOES: State 1 of the dragging spell: shows it on the target at once.
; HOW: Clears the counts, then the picture and the movement that follows the target.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29DC6, $C29DBB)
MagicPullBegin:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_struck_choice,x
    stz.w actor_screen_y,x
    lda.w #lo16(MagicMoveOnTarget)
    sta.w actor_move_routine,x
    jsr.w MagicFirstTarget
    clc
    rts

; @routine C2:9DDF MagicPullDrag
; WHAT IT DOES: State 2 of the dragging spell: drags the target until it is beside the caster, or for a
; second.
; HOW: Done when the target is less than 40 below the caster, or 80 or more to the side it is dragged to
; ($BE 0 left, else right), or after 60 frames. Then animation $124, the reaction of the target and the next
; state.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29DDF, $C29DD4)
MagicPullDrag:
    ldx.b actor_now
    jsr.w MagicTargetHold
    jsr.w MagicPullStep
    lda.w actor_frames,x
    cmp.w #$003C
    bcs .L2
    lda.w actor_struck_script,x
    bne .L1
    ldy.w actor_script_place,x
    lda.w actor_owner,x
    tax
    lda.w hero_y,y
    sec
    sbc.w #$0028
    cmp.w actor_map_y,x
    bcc .L2
    lda.w hero_x,y
    clc
    adc.w #$0050
    cmp.w actor_map_x,x
    bcc .L2
    bra .L3
.L1:
    ldy.w actor_script_place,x
    lda.w actor_owner,x
    tax
    lda.w hero_y,y
    sec
    sbc.w #$0028
    cmp.w actor_map_y,x
    bcc .L2
    lda.w hero_x,y
    sec
    sbc.w #$0050
    cmp.w actor_map_x,x
    bcc .L3
.L2:
    ldx.b actor_now
    lda.w #$0124
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    jsr.w MagicTargetDragged
.L3:
    clc
    rts

; @routine C2:9E44 MagicPullEnd
; WHAT IT DOES: State 3 of the dragging spell: holds the target until the last picture is over, then takes
; effect.
; HOW: Waits for the animation to end.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29E44, $C29E39)
MagicPullEnd:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    jsr.w MagicTargetHit
    sec
    rts
.L1:
    jsr.w MagicTargetHold
    clc
    rts

; @routine C2:9E6F MagicPullStep
; WHAT IT DOES: Moves the dragged character one step toward the place beside the caster.
; HOW: The place is 40 below the caster and 80 to the left of it ($BE 0) or to the right. The line routine
; gives the step for one dot; it is doubled twice and its whole part added to the character's place.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C29E6F, $C29E64)
MagicPullStep:
    ldx.b actor_now
    ldy.w actor_script_place,x
    lda.w hero_x,y
    sta.b actor_scratch_1
    lda.w hero_y,y
    sta.b actor_scratch_3
    lda.w actor_struck_script,x
    bne .L1
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sec
    sbc.w #$0050
    sta.b actor_scratch_5
    lda.w actor_map_y,y
    clc
    adc.w #$0028
    sta.b actor_scratch_7
    bra .L2
.L1:
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    clc
    adc.w #$0050
    sta.b actor_scratch_5
    lda.w actor_map_y,y
    clc
    adc.w #$0028
    sta.b actor_scratch_7
.L2:
    jsr.w ActorAimVector
    asl.b aim_step_x_part
    rol.b aim_step_x
    asl.b aim_step_x_part
    rol.b aim_step_x
    asl.b aim_step_y_part
    rol.b aim_step_y
    asl.b aim_step_y_part
    rol.b aim_step_y
    ldx.b actor_now
    ldy.w actor_script_place,x
    lda.b aim_step_x
    clc
    adc.w hero_x,y
    sta.w hero_x,y
    lda.b aim_step_y
    clc
    adc.w hero_y,y
    sta.w hero_y,y
    rts

; @routine C2:9EDA MagicHoldStart
; WHAT IT DOES: State 0 of the holding spell: shows the spell's text and its sign at the caster.
; HOW: As the common start, with the top bit of $98 cleared.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29EDA, $C29ECF)
MagicHoldStart:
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
    lda.w actor_look,x
    and.w #$7FFF
    sta.w actor_look,x
    jsr.w MagicShowPlace
    clc
    rts

; @routine C2:9F0D MagicHoldBegin
; WHAT IT DOES: State 1 of the holding spell: shows it on the first target at once.
; HOW: Clears the counts, then the picture and the movement that follows the target.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29F0D, $C29F02)
MagicHoldBegin:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_struck_choice,x
    stz.w actor_screen_y,x
    lda.w #lo16(MagicMoveOnTarget)
    sta.w actor_move_routine,x
    jsr.w MagicFirstTarget
    clc
    rts

; @routine C2:9F26 MagicHoldShow
; WHAT IT DOES: State 2 of the holding spell: holds the target until the picture is over, then takes effect.
; HOW: After the effect it goes on to the next target. While the picture lasts it sets no answer of its own:
; it hands back the carry it was entered with, which is always clear.
; WAITS: no.
; Entry: carry, clear. Exit: true when the spell is over.
    %at($C29F26, $C29F1B)
MagicHoldShow:
    ldx.b actor_now
    jsr.w MagicTargetHold
    lda.w actor_animation_runs,x
    bne .L1
    jsr.w MagicTargetHit
    ldx.b actor_now
    stz.w actor_struck_choice,x
    jsr.w MagicNextTarget
.L1:
    rts

; @routine C2:9F3C MagicDropStart
; WHAT IT DOES: State 0 of the falling spell: shows its text and lets it begin to fall from high up.
; HOW: Animation $126 at height $200, field $70 at 1, then the sound of the hit and the order $8B00 to the
; routine at C1:CB12.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29F3C, $C29F31)
MagicDropStart:
    ldx.b actor_now
    lda.w actor_start_routine,x
    jsl StatusDoorMessage
    ldx.b actor_now
    lda.w #$0126
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    lda.w #$0200
    sta.w actor_altitude,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    lda.w actor_look,x
    and.w #$7FFF
    sta.w actor_look,x
    lda.w #$0001
    sta.w actor_flags,x
    lda.w #$0001
    sta.w actor_in_use,x
    sep #$20
    lda.b #$01
    sta.w actor_plane,x
    rep #$20
    jsr.w MagicHitSound
    lda.w #$8B00
    jsr.w ActorAskForMessage
    clc
    rts

; @routine C2:9F85 MagicDropFall
; WHAT IT DOES: State 1 of the falling spell: falls on the target, which reacts and is held.
; HOW: At height 0 animation $127 starts and the next state follows. The place is the target's all the time.
; WAITS: no.
; Entry: nothing. Exit: false, the spell goes on.
    %at($C29F85, $C29F7A)
MagicDropFall:
    ldx.b actor_now
    lda.w actor_altitude,x
    bne .L1
    inc.w actor_state,x
    lda.w #$0127
    jsr.w ActorSetAnimation
.L1:
    jsr.w MagicTargetReact
    jsr.w MagicTargetHold
    jsr.w MagicMoveOnTarget
    clc
    rts

; @routine C2:9FA0 MagicDropLand
; WHAT IT DOES: State 2 of the falling spell: when the last picture is over it takes effect.
; HOW: Until then the target reacts and is held. At the end the routine at C1:CB12 gets the order $8A00.
; WAITS: no.
; Entry: nothing. Exit: true when the spell is over.
    %at($C29FA0, $C29F95)
MagicDropLand:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    jsr.w MagicTargetHit
    lda.w #$8A00
    jsr.w ActorAskForMessage
    sec
    rts
.L1:
    jsr.w MagicTargetReact
    jsr.w MagicTargetHold
    jsr.w MagicMoveOnTarget
    clc
    rts
