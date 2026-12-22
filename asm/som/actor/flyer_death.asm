; The end of the flying boss, and the numbers its turning picture is drawn with.

; @routine C2:95A0 FlyerPictureLoad
; WHAT IT DOES: Asks for the next block of the boss's new picture to be copied to the screen's memory.
; HOW: Sets the request flag and works out both addresses from the frame count: $800 bytes a block, from
; $4000 up in bank $7F to the same offset from 0 in video memory. The copy is made in the vertical blank.
; WAITS: no.
; Entry: self, the actor's record, with 1 for the first block in $96. Exit: nothing.
    %at($C295A0, $C29593)
FlyerPictureLoad:
    lda.w #$0001
    sta.w picture_copy_wanted
    lda.w actor_frames,x
    dec a
    xba
    asl a
    asl a
    asl a
    sta.b actor_scratch_1
    clc
    adc.w #$4000
    sta.w picture_copy_from
    lda.b actor_scratch_1
    sta.w picture_copy_to
    rts

; @routine C2:95BD FlyerShrinkAway
; WHAT IT DOES: State 16: the beaten boss's picture spins faster and faster, is drawn out and vanishes.
; HOW: The spin ($BC) grows by 3 a frame up to 32 and turns the angle ($B4). First the size across ($B0)
; falls to 0 while the size down ($B2) grows ever faster to $1000 and is set to $8000; then the size across
; grows the same way. At its end the closing event starts and the actor is done.
; WAITS: no.
; Entry: nothing. Exit: true when the boss is gone.
    %at($C295BD, $C295B0)
FlyerShrinkAway:
    ldx.b actor_now
    lda.w #$0003
    clc
    adc.w actor_first_script,x
    cmp.w #$0020
    bcc .L1
    lda.w #$0020
.L1:
    sta.w actor_first_script,x
    lda.w actor_start_routine,x
    clc
    adc.w actor_first_script,x
    sta.w actor_start_routine,x
    lda.w actor_move_choice,x
    bne .L3
    lda.w #$0001
    sta.w actor_attack_choice,x
    lda.w actor_owner,x
    sec
    sbc.w actor_attack_choice,x
    bpl .L2
    lda.b word_zero
.L2:
    sta.w actor_owner,x
    lda.w #$0003
    clc
    adc.w actor_struck_choice,x
    sta.w actor_struck_choice,x
    lda.w actor_script_place,x
    clc
    adc.w actor_struck_choice,x
    cmp.w #$1000
    sta.w actor_script_place,x
    bcc .L5
    lda.b word_ones
    sta.w actor_move_choice,x
    stz.w actor_attack_choice,x
    lda.w #$8000
    sta.w actor_script_place,x
    bra .L5
.L3:
    lda.w #$0003
    clc
    adc.w actor_attack_choice,x
    sta.w actor_attack_choice,x
    clc
    adc.w actor_owner,x
    cmp.w #$1000
    bcc .L4
    lda.w #$8000
    sta.w actor_owner,x
    lda.w actor_end_event,x
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    ldx.b actor_now
    jsr.w FlyerPictureStretch
    sec
    rts
.L4:
    sta.w actor_owner,x
.L5:
    jsr.w FlyerPictureStretch
    clc
    rts

; @routine C2:96A5 FlyerDeathWait
; WHAT IT DOES: State 18: waits until the boss is free of what it was doing, then starts its end.
; HOW: Byte $60 of the record must be 0. Then the next state, the flash and sound command $F0.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C296A5, $C29699)
FlyerDeathWait:
    ldx.b actor_now
    lda.w actor_effect,x
    and.w #$00FF
    bne .L1
    inc.w actor_state,x
    jsr.w FlyerDeathStart
    lda.w #$00F0
    jsr.w SoundActorOrderEighty
.L1:
    clc
    rts

; @routine C2:96BD FlyerDeathStart
; WHAT IT DOES: Prepares the boss's end: its colours, the pictures of the blasts and the screen.
; HOW: Marks the record as ending ($60 = $20), loads palette $87 into each of up to four colour sets listed
; from $18 on, makes packed picture 39 ready and gives the routine at C1:CB12 the order $8B00.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C296BD, $C296B1)
FlyerDeathStart:
    sep #$20
    lda.b #$20
    sta.w actor_effect,x
    rep #$20
    stz.w actor_frames,x
    ldy.w #$0000
.L1:
    lda.w actor_palettes,x
    and.w #$00FF
    beq .L2
    phx
    phy
    tax
    lda.w #$0087
    jsr.w EffectColorsSet
    ply
    plx
    inx
    iny
    cpy.w #$0004
    bcc .L1
.L2:
    lda.w #$0027
    jsr.w ActorUnpackToRam
    lda.w #$8B00
    jsr.w ActorAskForMessage
    jsr.w EnemyDefeatNothing
    ldx.b actor_now
    rts

; @routine C2:96F8 FlyerDeathBlasts
; WHAT IT DOES: State 19: blasts all over the boss while its colours run, then the start of its vanishing.
; HOW: Until frame $34 a new blast every fourth frame; on frame $18 the routine at C0:4177 is called, which
; clears the characters' hit marks. Then all numbers for the vanishing are set, colour sets 4 to 7 fade to
; palette $86, the routine at C1:CB12 gets the order $8A00 and state 16 follows.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C296F8, $C296EC)
FlyerDeathBlasts:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bne .L1
    ldx.b actor_now
    jsl StatusDoorActorEnd
    ldx.b actor_now
    lda.w actor_frames,x
.L1:
    cmp.w #$0034
    bcs .L3
    and.w #$0003
    bne .L2
    jsr.w EnemyDefeatMakeFlash
.L2:
    jsr.w ActorTurnRowColours
    clc
    rts
.L3:
    stz.w actor_shadow_size,x
    lda.w #$0010
    sta.w actor_state,x
    stz.w actor_frames,x
    lda.w #$0080
    sta.w actor_owner,x
    sta.w actor_script_place,x
    stz.w actor_start_routine,x
    stz.w actor_move_choice,x
    stz.w actor_attack_choice,x
    stz.w actor_struck_choice,x
    stz.w actor_first_script,x
    ldx.w #$0086
    ldy.w #$0004
    lda.w #$01E0
    jsr.w EffectFadeStart
    ldx.w #$0086
    ldy.w #$0005
    lda.w #$01E0
    jsr.w EffectFadeStart
    ldx.w #$0086
    ldy.w #$0006
    lda.w #$01E0
    jsr.w EffectFadeStart
    ldx.w #$0086
    ldy.w #$0007
    lda.w #$01E0
    jsr.w EffectFadeStart
    lda.w #$8A00
    jsr.w ActorAskForMessage
    clc
    rts

; @routine C2:977B FlyerEventEnd
; WHAT IT DOES: State 20: when nothing else is going on, starts the closing event and ends the boss.
; HOW: The top bits of the three bytes at $D9 and bit 5 of $1D04 must be clear. The number of the event is in
; $72 of the record, 0 for none.
; WAITS: no.
; Entry: nothing. Exit: true when the boss is gone.
    %at($C2977B, $C2976F)
FlyerEventEnd:
    lda.w player_hero_bits
    ora.w player_hero_bits+1
    ora.w player_hero_bits+2
    bit.w #$0080
    bne .L2
    lda.w text_status
    bit.w #$0020
    bne .L2
    ldx.b actor_now
    lda.w actor_end_event,x
    beq .L1
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
.L1:
    sec
    rts
.L2:
    clc
    rts

; @routine C2:979F FlyerPictureTurn
; WHAT IT DOES: Works out how the turning layer shows the boss, from one size and one angle.
; HOW: Sine and cosine of the angle ($B2) times the size ($B0) give the four numbers of the matrix; they
; are left where the vertical blank takes them from.
; WAITS: no.
; Entry: nothing. Exit: what the cosine routine left in its index register.
    %at($C2979F, $C29794)
FlyerPictureTurn:
    ldx.b actor_now
    lda.w actor_owner,x
    sta.b actor_scratch_1
    lda.w actor_script_place,x
    jsr.w ActorSine
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_script_place,x
    jsr.w ActorCosine
    sta.b actor_scratch_3
    lda.b actor_scratch_3
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_4
    lda.b actor_scratch_2
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_5
    lda.b actor_scratch_2
    eor.b word_ones
    inc a
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_6
    lda.b actor_scratch_4
    sta.w turn_matrix_a
    lda.b actor_scratch_5
    sta.w turn_matrix_b
    lda.b actor_scratch_6
    sta.w turn_matrix_c
    lda.b actor_scratch_4
    sta.w turn_matrix_d
    rts

; @routine C2:97FD FlyerPictureStretch
; WHAT IT DOES: Works out how the turning layer shows the boss, with a size of its own for each axis.
; HOW: As the plain one, but the first two numbers of the matrix use the size in $B0 and the other two the
; size in $B2; the angle is $B4.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C297FD, $C297F2)
FlyerPictureStretch:
    ldx.b actor_now
    lda.w actor_owner,x
    sta.b actor_scratch_1
    lda.w actor_script_place,x
    sta.b actor_scratch_2
    lda.w actor_start_routine,x
    jsr.w ActorSine
    sta.b actor_scratch_3
    ldx.b actor_now
    lda.w actor_start_routine,x
    jsr.w ActorCosine
    sta.b actor_scratch_4
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_5
    lda.b actor_scratch_3
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_6
    lda.b actor_scratch_3
    eor.b word_ones
    inc a
    sta.b multiply_a
    lda.b actor_scratch_2
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_7
    lda.b actor_scratch_4
    sta.b multiply_a
    lda.b actor_scratch_2
    sta.b multiply_b
    jsr.w ActorMultiplySignedWords
    lda.b product_low+1
    sta.b actor_scratch_8
    lda.b actor_scratch_5
    sta.w turn_matrix_a
    lda.b actor_scratch_6
    sta.w turn_matrix_b
    lda.b actor_scratch_7
    sta.w turn_matrix_c
    lda.b actor_scratch_8
    sta.w turn_matrix_d
    rts
