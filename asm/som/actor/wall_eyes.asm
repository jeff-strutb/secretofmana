; The two eyes of the wall: they open, watch the characters with it, shut when hit and may come back.

; @routine C2:7EC3 EnemyWallLeftEyeUpdate
; WHAT IT DOES: Runs the state of the wall's left eye.
; HOW: The state number ($94) picks the routine: start, wait, open, shut, beaten.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the eye may go.
    %at($C27EC3, $C27ECA)
EnemyWallLeftEyeUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallLeftEyeStateTable,x)

; @routine C2:7ED5 EnemyWallLeftEyeStart
; WHAT IT DOES: State 0: brings the left eye into play, still empty, and makes its pupil.
; HOW: Animation 0, height 0. The pupil keeps the eye's record in $B0, the wall's in $B2 and the wall's
; form in $42. The form picks the number of the values the eye fights with ($6C or $7E). Then state 1 at
; once.
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C27ED5, $C27EDC)
EnemyWallLeftEyeStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$3000
    sta.w actor_first_piece_look,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    inc.w actor_state,x
    sep #$20
    stz.w actor_height+1,x
    stz.w actor_colour_pace,x
    stz.w actor_object_height,x
    lda.b #$01
    sta.w actor_facing,x
    rep #$20
    lda.w actor_owner,x
    sta.b actor_scratch_1
    lda.w actor_variant,x
    sta.b actor_scratch_2
    ldy.w #$3901
    ldx.w #lo16(EnemyWallLeftPupilUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_1
    sta.w actor_script_place,x
    lda.b actor_scratch_2
    sta.w actor_variant,x
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_variant,y
    tax
    lda.l enemy_wall_eye_values,x
    and.w #$00FF
    ldx.b actor_now
    jsl EnemyDoorLoadValues

; @routine C2:7F3C EnemyWallLeftEyeWait
; WHAT IT DOES: State 1: waits 60 frames, then opens the eye.
; HOW: Starts animation $11A and the frame count anew, and goes to state 2.
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C27F3C, $C27F40)
EnemyWallLeftEyeWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bcc .L1
    lda.w #$011A
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:7F54 EnemyWallLeftEyeOpen
; WHAT IT DOES: State 2: the left eye is open and keeps its place beside the wall.
; HOW: $40 left of the wall's middle and $10 below it. Target and direction are copied from the wall. A
; hit shuts the eye. With the wall in its last state the eye goes too.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C27F54, $C27F58)
EnemyWallLeftEyeOpen:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    jsr.w EnemyWallEyeHit
    bcs .L1
    lda.w actor_map_x,y
    sec
    sbc.w #$0040
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w #$0010
    sta.w actor_map_y,x
    lda.w actor_nearest_hero,y
    sta.w actor_nearest_hero,x
    lda.w actor_hero_direction,y
    sta.w actor_hero_direction,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:7F8A EnemyWallLeftEyeShut
; WHAT IT DOES: State 3: the left eye is shut for 24 frames after a hit.
; HOW: Then it opens again with animation $118 (state 2), or if it is beaten vanishes with animation 0
; (state 4).
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C27F8A, $C27F8E)
EnemyWallLeftEyeShut:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L2
    lda.w actor_conditions,x
    bmi .L1
    dec.w actor_state,x
    lda.w #$0118
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    clc
    rts
.L1:
    inc.w actor_state,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
.L2:
    clc
    rts

; @routine C2:7FB5 EnemyWallLeftEyeBeaten
; WHAT IT DOES: State 4: the left eye is beaten, but keeps its place, as the wall may bring it back.
; HOW: When it is no longer beaten it goes back to state 1. With the wall in its last state the eye goes
; too.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C27FB5, $C27FB9)
EnemyWallLeftEyeBeaten:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    sec
    sbc.w #$0040
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w #$0010
    sta.w actor_map_y,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    lda.w actor_conditions,x
    bmi .L1
    lda.w #$0001
    sta.w actor_state,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:7FE5 EnemyWallEyeHit
; WHAT IT DOES: Shuts an eye that has been hit.
; HOW: Two routines take the record's hit marks; the answer of the first is not looked at. On a hit it goes
; to the next state with animation $12E, starts the frame count anew and clears bit 7 of $0380.
; WAITS: no.
; Entry: self, the eye's record. Exit: the eye's record, and true if it was hit.
    %at($C27FE5, $C27FE9)
EnemyWallEyeHit:
    jsr.w ActorTakeSecondMark
    jsr.w ActorWasStruck
    bcc .L1
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$012E
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    sep #$20
    lda.w rules_flags
    and.b #$7F
    sta.w rules_flags
    rep #$20
    sec
.L1:
    rts

; @routine C2:8009 EnemyWallRightEyeUpdate
; WHAT IT DOES: Runs the state of the wall's right eye.
; HOW: The state number ($94) picks the routine: start, wait, open, shut, beaten.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the eye may go.
    %at($C28009, $C2800D)
EnemyWallRightEyeUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyWallRightEyeStateTable,x)

; @routine C2:801B EnemyWallRightEyeStart
; WHAT IT DOES: State 0: brings the right eye into play, still empty, and makes its pupil.
; HOW: As the left eye, but with the picture turned over (bit $40 of $98). Then state 1 at once.
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C2801B, $C2801F)
EnemyWallRightEyeStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$3000
    sta.w actor_first_piece_look,x
    lda.w actor_look,x
    ora.w #$0040
    sta.w actor_look,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    stz.w actor_altitude,x
    inc.w actor_state,x
    sep #$20
    stz.w actor_height+1,x
    stz.w actor_colour_pace,x
    stz.w actor_object_height,x
    lda.b #$01
    sta.w actor_facing,x
    rep #$20
    lda.w actor_owner,x
    sta.b actor_scratch_1
    lda.w actor_variant,x
    sta.b actor_scratch_2
    ldy.w #$3901
    ldx.w #lo16(EnemyWallRightPupilUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_1
    sta.w actor_script_place,x
    lda.b actor_scratch_2
    sta.w actor_variant,x
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_variant,y
    tax
    lda.l enemy_wall_eye_values,x
    and.w #$00FF
    ldx.b actor_now
    jsl EnemyDoorLoadValues

; @routine C2:808B EnemyWallRightEyeWait
; WHAT IT DOES: State 1: waits 60 frames, then opens the eye.
; HOW: Starts animation $11A and the frame count anew, and goes to state 2.
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C2808B, $C2808C)
EnemyWallRightEyeWait:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bcc .L1
    lda.w #$011A
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:80A3 EnemyWallRightEyeOpen
; WHAT IT DOES: State 2: the right eye is open and keeps its place beside the wall.
; HOW: $40 right of the wall's middle and $10 below it; the rest as the left eye.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C280A3, $C280A4)
EnemyWallRightEyeOpen:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    jsr.w EnemyWallEyeHit
    bcs .L1
    lda.w actor_map_x,y
    clc
    adc.w #$0040
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w #$0010
    sta.w actor_map_y,x
    lda.w actor_nearest_hero,y
    sta.w actor_nearest_hero,x
    lda.w actor_hero_direction,y
    sta.w actor_hero_direction,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:80D9 EnemyWallRightEyeShut
; WHAT IT DOES: State 3: the right eye is shut for 24 frames after a hit.
; HOW: Then it opens again (state 2), or if it is beaten vanishes (state 4).
; WAITS: no.
; Entry: nothing. Exit: false, the eye stays.
    %at($C280D9, $C280DA)
EnemyWallRightEyeShut:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bcc .L2
    lda.w actor_conditions,x
    bmi .L1
    dec.w actor_state,x
    lda.w #$0118
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    clc
    rts
.L1:
    inc.w actor_state,x
    lda.w #$0000
    jsr.w ActorSetAnimation
    stz.w actor_frames,x
    clc
    rts
.L2:
    clc
    rts

; @routine C2:8106 EnemyWallRightEyeBeaten
; WHAT IT DOES: State 4: the right eye is beaten, but keeps its place, as the wall may bring it back.
; HOW: When it is no longer beaten it goes back to state 1. With the wall in its last state the eye goes too.
; WAITS: no.
; Entry: nothing. Exit: true when the wall is gone.
    %at($C28106, $C28107)
EnemyWallRightEyeBeaten:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_map_x,y
    clc
    adc.w #$0040
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    clc
    adc.w #$0010
    sta.w actor_map_y,x
    lda.w actor_state,y
    cmp.w #$0006
    beq .L2
    lda.w actor_conditions,x
    bmi .L1
    lda.w #$0001
    sta.w actor_state,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; The jump table of EnemyWallLeftEyeUpdate.
    %at($C27ECB, $C27ED2)
EnemyWallLeftEyeStateTable:
    dw lo16(EnemyWallLeftEyeStart)
    dw lo16(EnemyWallLeftEyeWait)
    dw lo16(EnemyWallLeftEyeOpen)
    dw lo16(EnemyWallLeftEyeShut)
    dw lo16(EnemyWallLeftEyeBeaten)

; The jump table of EnemyWallRightEyeUpdate.
    %at($C28011, $C28015)
EnemyWallRightEyeStateTable:
    dw lo16(EnemyWallRightEyeStart)
    dw lo16(EnemyWallRightEyeWait)
    dw lo16(EnemyWallRightEyeOpen)
    dw lo16(EnemyWallRightEyeShut)
    dw lo16(EnemyWallRightEyeBeaten)
