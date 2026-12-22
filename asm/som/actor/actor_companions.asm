; Small actors made for others: a shadow, a picture carried along, one that plays once.

; @routine C2:311D ActorShadowUpdate
; WHAT IT DOES: The state routine of a shadow.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the shadow's record. Exit: true when the shadow is over.
    %at($C2311D, $C230FA)
ActorShadowUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (ActorShadowStateTable,x)

; @routine C2:3129 ActorShadowStart
; WHAT IT DOES: First frame of a shadow.
; HOW: Goes on to the next state, clears the height and the fractions of its place, takes the animation for
; its size from a table and sets the routine that keeps it under its owner. Then it does its first check.
; WAITS: no.
; Entry: nothing. Exit: true when the shadow is over.
    %at($C23129, $C23106)
ActorShadowStart:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_x_part,x
    stz.w actor_y_part,x
    stz.w actor_altitude,x
    lda.w #$0001
    sta.w actor_every_other_frame,x
    lda.w actor_shadow_size,x
    asl a
    tax
    lda.l shadow_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
    lda.w #lo16(ActorShadowMove)
    sta.w actor_move_routine,x

; @routine C2:3151 ActorShadowWatch
; WHAT IT DOES: Keeps the shadow at the size its owner asks for, and ends it when the owner wants none.
; HOW: The owner's $A7 is the size, 0 for no shadow. A new size brings a new animation.
; WAITS: no.
; Entry: nothing. Exit: true when the shadow is over.
    %at($C23151, $C2312E)
ActorShadowWatch:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_shadow_size,y
    beq .L2
    cmp.w actor_shadow_size,x
    beq .L1
    sta.w actor_shadow_size,x
    asl a
    tax
    lda.l shadow_animations,x
    ldx.b actor_now
    jsr.w ActorSetAnimation
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:3182 ActorShadowMove
; WHAT IT DOES: Puts the shadow under its owner.
; HOW: The owner's place, with the owner's $A5 added downwards.
; WAITS: no.
; Entry: self, the shadow's record. Exit: nothing.
    %at($C23182, $C2315F)
ActorShadowMove:
    lda.w actor_owner,x
    tay
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w actor_feet,y
    sta.w actor_map_y,x
    rts

; @routine C2:3197 ActorFlashUpdate
; WHAT IT DOES: The state routine of an actor that plays animation $15C once and is gone.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when it is over.
    %at($C23197, $C23174)
ActorFlashUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (ActorFlashStateTable,x)

; @routine C2:31A3 ActorFlashStart
; WHAT IT DOES: First frame of the actor that plays animation $15C once.
; HOW: Puts it on the ground and, with $7FFF in $22, at the end of the drawing order; then the first check.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C231A3, $C23180)
ActorFlashStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$7FFF
    sta.w actor_screen_y,x
    lda.w #$0001
    sta.w actor_plane,x
    stz.w actor_x_part,x
    stz.w actor_y_part,x
    stz.w actor_altitude,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$015C
    jsr.w ActorSetAnimation

; @routine C2:31C9 ActorFlashWatch
; WHAT IT DOES: Ends the actor once its animation has run out.
; HOW: Looks at $9E, which is 0 then.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C231C9, $C231A6)
ActorFlashWatch:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    beq .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C2:31D4 ActorCarriedUpdate
; WHAT IT DOES: The state routine of a picture that is carried along by another actor.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the picture's record. Exit: true when it is over.
    %at($C231D4, $C231B1)
ActorCarriedUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (ActorCarriedStateTable,x)

; @routine C2:31E0 ActorCarriedStart
; WHAT IT DOES: First frame of a carried picture.
; HOW: Shows it, with $7FF as its line in the drawing order, and starts the animation its maker had noted in
; $9A. Then it is put in place.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C231E0, $C231BD)
ActorCarriedStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    lda.w actor_animation,x
    jsr.w ActorSetAnimation

; @routine C2:31F7 ActorCarriedFollow
; WHAT IT DOES: Puts the picture at its distance from the actor that carries it, until the animation is over.
; HOW: The carrier's record is in $B0, the distance across and down in $B2 and $B4.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C231F7, $C231D4)
ActorCarriedFollow:
    ldx.b actor_now
    lda.w actor_owner,x
    tax
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    clc
    adc.w actor_script_place,x
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    clc
    adc.w actor_start_routine,x
    sta.w actor_map_y,x
    lda.w actor_animation_runs,x
    bne .L1
    sec
    rts
.L1:
    clc
    rts

; @routine C2:3385 ActorMakeShadow
; WHAT IT DOES: Gives an actor a shadow of its own.
; HOW: Notes the size in the owner's record, then makes a new actor in the same place on the same layer that
; keeps the owner's record in $B0. That there may be no free actor is not looked at: the maker then hands
; back 9 in place of a record and the words go to low memory.
; WAITS: no.
; Entry: size, the shadow's size; owner, the record. Exit: nothing.
    %at($C23385, $C23362)
ActorMakeShadow:
    sta.w actor_shadow_size,x
    sta.w actor_body_size,x
    sta.b actor_scratch_1
    lda.w actor_map_x,x
    sta.b actor_scratch_2
    lda.w actor_map_y,x
    sta.b actor_scratch_3
    lda.w actor_look,x
    and.w #$0007
    ora.w #$2800
    tay
    ldx.w #lo16(ActorShadowUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_1
    sta.w actor_shadow_size,x
    lda.b actor_scratch_2
    sta.w actor_map_x,x
    lda.b actor_scratch_3
    sta.w actor_map_y,x
    lda.b actor_now
    rts

; @routine C2:3D34 ActorHelperFarUpdate
; WHAT IT DOES: The state routine of an actor that only calls bank C0: one routine in its first frame,
; another in every later one.
; HOW: The one for the later frames is a plain return in both versions, so nothing more happens. The actor
; never ends by itself.
; WAITS: as the first routine does.
; Entry: self, the actor's record. Exit: false, it goes on.
    %at($C23D34, $C23D11)
ActorHelperFarUpdate:
    lda.w actor_state,x
    bne .L1
    inc.w actor_state,x
    jsl FlightDoorTextActor
    clc
    rts
.L1:
    jsl FlightDoorTextActorFrame
    clc
    rts

; The jump table of ActorShadowUpdate.
    %at($C23125, $C23102)
ActorShadowStateTable:
    dw lo16(ActorShadowStart)
    dw lo16(ActorShadowWatch)

; The jump table of ActorFlashUpdate.
    %at($C2319F, $C2317C)
ActorFlashStateTable:
    dw lo16(ActorFlashStart)
    dw lo16(ActorFlashWatch)

; The jump table of ActorCarriedUpdate.
    %at($C231DC, $C231B9)
ActorCarriedStateTable:
    dw lo16(ActorCarriedStart)
    dw lo16(ActorCarriedFollow)
