; An actor's animation: starting one, its count of frames, and the reading of its script.

; @routine C2:1394 ActorSetAnimation
; WHAT IT DOES: Starts an animation on an actor.
; HOW: Notes the number, puts the script at its start and the frame count at 1, so that the first picture is
; read at the next turn. It also clears the byte at $5A of the record and sets the bank of the pictures to
; $CA.
; WAITS: no.
; Entry: animation, its number; self, the actor's record. Exit: nothing.
    %at($C21394, $C21369)
ActorSetAnimation:
    sta.w actor_animation,x
    lda.w #$0001
    sta.w actor_animation_runs,x
    stz.w actor_animation_at,x
    sep #$20
    stz.w actor_has_hit,x
    lda.b #$CA
    sta.w actor_picture+2,x
    rep #$20
    rts

; @routine C2:13AD ActorAnimate
; WHAT IT DOES: Takes an actor's animation one frame on and makes the list of its sprites.
; HOW: When the picture's frames are over the script is read on. An actor with the top bit of its look set
; gets its tiles from the shared store, so its tiles are asked for and its list is made anew every frame; for
; others the list is made only when the picture changes.
; WAITS: no.
; Entry: self, the actor's record; kept, handed back when nothing is made. Exit: the offset the last routine
; left off at in the picture's data, else what came in.
    %at($C213AD, $C21382)
ActorAnimate:
    lda.w actor_look,x
    bpl .L2
    sep #$20
    lda.b #$C1
    sta.b actor_script+2
    lda.w actor_animation_runs,x
    beq .L1
    dec.w actor_animation_runs,x
    bne .L1
    jsr.w ActorReadAnimation
.L1:
    rep #$20
    jsr.w ActorAskTiles
    jsr.w ActorMakePicture
    rep #$20
    rts
.L2:
    sep #$20
    lda.b #$C1
    sta.b actor_script+2
    lda.w actor_animation_runs,x
    beq .L3
    dec.w actor_animation_runs,x
    bne .L3
    jsr.w ActorReadAnimation
    rep #$20
    jsr.w ActorMakePicture
.L3:
    rep #$20
    rts

; @routine C2:13EB ActorReadAnimation
; WHAT IT DOES: Reads an actor's animation script up to the next picture.
; HOW: The script of each number is found through a table of addresses in bank C1. A byte with bit 0 set is a
; command, whose routine reads what belongs to it. One with bit 0 clear begins a picture: the byte and the
; next are the address of its data, the third how many frames it is shown, 0 for ever.
; WAITS: no.
; Entry: self, the actor's record; the script's bank in (actor_script + 2). Exit: the actor's record.
    %at($C213EB, $C213C0)
ActorReadAnimation:
    rep #$20
    lda.w actor_animation,x
    asl a
    tax
    lda.l animation_scripts,x
    sta.b actor_script
    ldx.b actor_now
    sep #$20
    ldy.w actor_animation_at,x
.L1:
    lda.b [actor_script],y
    sta.b actor_count_scratch
    iny
    bit.b #$01
    beq .L2
    jsr.w ActorAnimationCommand
    sep #$20
    bra .L1
.L2:
    sta.w actor_picture,x
    lda.b [actor_script],y
    sta.w actor_picture+1,x
    iny
    lda.b [actor_script],y
    sta.w actor_animation_runs,x
    iny
    rep #$20
    tya
    sta.w actor_animation_at,x
    rts

; @routine C2:1425 ActorAnimationCommand
; WHAT IT DOES: Runs one command of an animation script.
; HOW: The byte without its bit 0 is the offset into a table of routines.
; WAITS: no.
; Entry: command, the byte; at, the offset in the script of what follows it. Exit: the actor's record and the
; offset in the script where reading goes on.
    %at($C21425, $C213FA)
ActorAnimationCommand:
    rep #$20
    and.w #$00FE
    tax
    jmp.w (AnimationCommandTable,x)

; The jump table of ActorAnimationCommand.
    %at($C2142E, $C21403)
AnimationCommandTable:
    dw lo16(AnimationTurnAcross)
    dw lo16(AnimationTurnDown)
    dw lo16(AnimationPlainAcross)
    dw lo16(AnimationMirrorAcross)
    dw lo16(AnimationPlainDown)
    dw lo16(AnimationMirrorDown)
    dw lo16(AnimationMove)
    dw lo16(AnimationNothing)
    dw lo16(AnimationGoTo)
    dw lo16(AnimationSetNumber)
    dw lo16(AnimationChange)
    dw lo16(AnimationSound)
    dw lo16(AnimationSetBank)
    dw lo16(AnimationRepeat)
    dw lo16(AnimationHeroPose)
    dw lo16(AnimationPlaceHero)
    dw lo16(AnimationHeroPush)
    dw lo16(AnimationHeroSpeed)
    dw lo16(AnimationAddActor)
    dw lo16(AnimationClearLayer)
    dw lo16(AnimationFlickerOn)
    dw lo16(AnimationFlickerOff)
    dw lo16(AnimationEvent)
    dw lo16(AnimationSetLine)
    dw lo16(AnimationShiftPicture)
    dw lo16(AnimationAddActorAs)
