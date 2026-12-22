; The ball thrown by the boss that comes out of the ground: it bounces after a character and bursts.

; @routine C2:4F7D EnemyBallUpdate
; WHAT IT DOES: Runs the thrown ball.
; HOW: The place on the ground becomes the place on the screen; the state picks one of three routines.
; WAITS: no.
; Entry: self, the ball's record. Exit: true when the actor is to go.
    %at($C24F7D, $C24FA1)
EnemyBallUpdate:
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyBallStateTable,x)

; @routine C2:4F91 EnemyBallStart
; WHAT IT DOES: First frame of the ball: height 128, no speed, with its shadow and its bouncing movement.
; HOW: Animation $75. $C4 and $C6 are the upward speed, 16 to begin with. The shadow is an actor of its own.
; Row 15 of the colours goes to a palette by the boss's variant.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24F91, $C24FB5)
EnemyBallStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$0080
    sta.w actor_altitude,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    lda.w #$0075
    jsr.w ActorSetAnimation
    stz.w actor_shadow_size,x
    lda.w #lo16(EnemyBallBounce)
    sta.w actor_move_routine,x
    stz.w actor_speed_x_part,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    stz.w actor_rise_part,x
    lda.w #$0010
    sta.w actor_rise,x
    lda.w #$0001
    jsr.w ActorMakeShadow
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    lda.w actor_variant,x
    asl a
    clc
    adc.w actor_variant,x
    adc.w #$0022
    ldx.w #$000F
    jsr.w EffectColorsSet
    clc
    rts

; @routine C2:4FEB EnemyBallChase
; WHAT IT DOES: Steers the bouncing ball after its character, and lets it burst when it is over him.
; HOW: While it is 32 dots or more away, or 64 or more high, the direction picks a gain of speed across and
; down from a table at DC:E663; the speed is held to two dots a frame. Else animation $170 begins on the
; ground, without movement and shadow.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24FEB, $C2500F)
EnemyBallChase:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceToHero
    ldx.b actor_now
    cmp.w #$0020
    bcs .L1
    lda.w actor_altitude,x
    cmp.w #$0040
    bcc .L2
.L1:
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    lda.w #$0002
    sta.b setup_progress
    lda.w #$DC00
    sta.b actor_scratch_pointer+1
    lda.w #$E663
    sta.b actor_scratch_pointer
    jsr.w ActorSpeedUpTowards
    clc
    rts
.L2:
    inc.w actor_state,x
    stz.w actor_shadow_size,x
    stz.w actor_move_routine,x
    stz.w actor_altitude,x
    stz.w actor_script_place,x
    lda.w #$0170
    jsr.w ActorSetAnimation
    lda.w #$0048
    ldx.w #$000F
    jsr.w EffectColorsSet
    clc
    rts

; @routine C2:5041 EnemyBallBurst
; WHAT IT DOES: The burst hits a character once; when it is over the boss is told and the ball goes.
; HOW: $B2 remembers the hit. At the end the colours go back and $B8 of the boss is set. Original bug: when
; the character touched was already hit by this boss, the look for a hit hands back his number in place of
; the ball's record, and the end of the animation and the boss are then read from the start of work RAM in
; that frame.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is to go.
    %at($C25041, $C25065)
EnemyBallBurst:
    ldx.b actor_now
    lda.w actor_script_place,x
    bne .L1
    jsr.w ActorOwnerHitsHero
    bcc .L1
    lda.w #$0001
    sta.w actor_script_place,x
.L1:
    lda.w actor_animation_runs,x
    bne .L2
    lda.w actor_owner,x
    tax
    lda.w actor_variant,x
    asl a
    clc
    adc.w actor_variant,x
    adc.w #$0022
    ldx.w #$000F
    jsr.w EffectColorsSet
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    lda.w #$0001
    sta.w actor_attack_choice,x
    sec
    rts
.L2:
    clc
    rts

; @routine C2:507D EnemyBallBounce
; WHAT IT DOES: Movement of the ball each frame: up and down, and across the ground.
; HOW: Height and upward speed are a whole part and a fraction. Below the ground the height becomes 0, the
; speed turns round and sound $1C is heard. Then the common movement along the ground, and the upward speed
; loses one dot a frame.
; WAITS: no.
; Entry: self, the ball's record. Exit: nothing.
    %at($C2507D, $C250A1)
EnemyBallBounce:
    lda.w actor_altitude_part,x
    clc
    adc.w actor_rise_part,x
    sta.w actor_altitude_part,x
    lda.w actor_altitude,x
    adc.w actor_rise,x
    bpl .L1
    lda.w #$001C
    ldx.w #$000F
    jsr.w SoundActorEffect
    ldx.b actor_now
    lda.w actor_rise,x
    eor.w #$FFFF
    inc a
    sta.w actor_rise,x
    lda.w #$0000
.L1:
    sta.w actor_altitude,x
    lda.b word_zero
    jsr.w ActorMoveChoosing
    lda.w actor_rise,x
    sec
    sbc.w #$0001
    sta.w actor_rise,x
    rts

; The jump table of EnemyBallUpdate.
    %at($C24F8B, $C24FAF)
EnemyBallStateTable:
    dw lo16(EnemyBallStart)
    dw lo16(EnemyBallChase)
    dw lo16(EnemyBallBurst)
