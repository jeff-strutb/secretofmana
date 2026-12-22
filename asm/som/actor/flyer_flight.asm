; The flying boss drawn on the turning layer: its flights past, over and at the characters.

; @routine C2:8F33 FlyerUpdate
; WHAT IT DOES: Runs the flying boss's state for this frame.
; HOW: Each frame sets the two bytes at $186 to $63, the turning layer to leave what lies outside the
; picture clear, and the request for the new matrix; then the state number ($94) picks the routine.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the boss is gone.
    %at($C28F33, $C28F29)
FlyerUpdate:
    lda.w #$6363
    sta.w actor_magic_points,x
    sep #$20
    lda.b #$C0
    sta.l M7SEL
    rep #$20
    lda.w #$0002
    sta.w actor_layer_wanted
    lda.w actor_state,x
    asl a
    tax
    jmp.w (FlyerStateTable,x)

; @routine C2:8F7B FlyerStart
; WHAT IT DOES: State 0: brings the boss into play and makes its two helpers.
; HOW: Goes to state 8, works out the first matrix, and makes the actor that runs the colours and the one
; of C2:3D34. The US version first sets the byte $A2 that its animations use.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C28F7B, $C28F71)
FlyerStart:
    ldx.b actor_now
if !JP == 0
    jsr.w ActorSetPictureC7
endif
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0008
    sta.w actor_state,x
    lda.w #$0002
    sta.w actor_plane,x
    sep #$20
    lda.b #$C0
    sta.l M7SEL
    rep #$20
    jsr.w FlyerPictureTurn
    ldx.w #lo16(EffectColourRunUpdate)
    ldy.w #$3921
    jsr.w ActorMake
    ldx.w #lo16(ActorHelperFarUpdate)
    ldy.w #$2A20
    jsr.w ActorMake
    clc
    rts

; @routine C2:8FB3 FlyerSoarAway
; WHAT IT DOES: State 1: the boss flies off into the distance.
; HOW: The size number ($B0) grows by 32 a frame, which draws the picture smaller, up to $800. Then the
; actor stops moving and being shown, and animation $111 starts at size $200.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C28FB3, $C28FA6)
FlyerSoarAway:
    ldx.b actor_now
    lda.w actor_owner,x
    clc
    adc.w #$0020
    sta.w actor_owner,x
    cmp.w #$0800
    bcc .L1
    inc.w actor_state,x
    stz.w actor_in_use,x
    stz.w actor_frames,x
    stz.w actor_move_routine,x
    lda.w #$0200
    sta.w actor_owner,x
    lda.w #$0111
    jsr.w ActorSetAnimation
    lda.w #$000E
    sta.w turn_centre_x
    lda.w #$000A
    sta.w turn_centre_y
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:8FED FlyerMoveCurve
; WHAT IT DOES: Movement each frame on a curve that bends upward.
; HOW: Adds the speed to the place on both axes with fractions, then takes 1/256 from the speed down.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28FED, $C28FE0)
FlyerMoveCurve:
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
    lda.w actor_speed_y_part,x
    sec
    sbc.w #$0100
    sta.w actor_speed_y_part,x
    lda.w actor_speed_y,x
    sbc.w #$0000
    sta.w actor_speed_y,x
    rts

; @routine C2:9027 FlyerTurnFar
; WHAT IT DOES: State 2: the boss turns round far away.
; HOW: Waits for the animation to end, then starts animation $112 with its own centre.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C29027, $C2901A)
FlyerTurnFar:
    ldx.b actor_now
    lda.w actor_animation_runs,x
    bne .L1
    stz.w actor_frames,x
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$0112
    jsr.w ActorSetAnimation
    lda.w #$000C
    sta.w turn_centre_x
    lda.w #$0006
    sta.w turn_centre_y
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:904E FlyerSpinStart
; WHAT IT DOES: State 3: after a second the boss begins its spinning attack.
; HOW: On frame 60: size $300, animation $116, palettes $62 to $65 into colour sets 4 to 7 and sound $D6.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2904E, $C29041)
FlyerSpinStart:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bne .L1
    stz.w actor_frames,x
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$0300
    sta.w actor_owner,x
    lda.w #$0116
    jsr.w ActorSetAnimation
    lda.w #$0018
    sta.w turn_centre_x
    lda.w #$0018
    sta.w turn_centre_y
    lda.w #$0062
    ldx.w #$0004
    jsr.w EffectColorsCopy
    lda.w #$0063
    ldx.w #$0005
    jsr.w EffectColorsCopy
    lda.w #$0064
    ldx.w #$0006
    jsr.w EffectColorsCopy
    lda.w #$0065
    ldx.w #$0007
    jsr.w EffectColorsCopy
    ldx.b actor_now
    lda.w #$00D6
    jsr.w SoundActorEffect
    ldx.b actor_now
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:90AC FlyerSpinStrike
; WHAT IT DOES: State 4: the boss comes spinning at the viewer and hits all characters.
; HOW: The angle goes on by 128 of 1024 a frame, the size number falls by 24. Below 16 the attack $72 is
; made ready, all characters are marked as hit, and state 9 follows.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C290AC, $C2909F)
FlyerSpinStrike:
    ldx.b actor_now
    lda.w actor_script_place,x
    clc
    adc.w #$0080
    sta.w actor_script_place,x
    lda.w actor_owner,x
    sec
    sbc.w #$0018
    sta.w actor_owner,x
    cmp.w #$0010
    bcs .L1
    lda.w #$0009
    sta.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_owner,x
    lda.w #$0072
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    jsr.w FlyerHitAll
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:90E4 FlyerHitAll
; WHAT IT DOES: Marks all three characters as hit by the boss, and the boss as having hit all three.
; HOW: The boss's bit goes into $59 of each character's record; $5A of the boss's gets the bits of all three.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C290E4, $C290D7)
FlyerHitAll:
    sep #$20
    ldx.b actor_now_number
    lda.l bit_of_number,x
    sta.b actor_scratch_1
    ora.w object_hit_by
    sta.w object_hit_by
    lda.b actor_scratch_1
    ora.w girl_hit_by
    sta.w girl_hit_by
    lda.b actor_scratch_1
    ora.w sprite_child_hit_by
    sta.w sprite_child_hit_by
    ldx.b actor_now
    lda.b #$07
    sta.w actor_has_hit,x
    rep #$20
    rts

; @routine C2:910E FlyerCharge
; WHAT IT DOES: State 5: the boss flies straight at the viewer and hits all characters.
; HOW: The size number falls by 64 a frame. Once below 0 the boss is put away, packed picture 31 is made
; ready for loading, attack $71 is made and state 14 follows. The 1 meant for $B6 of the record goes to
; the offset the unpacker left behind, an original bug.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2910E, $C29101)
FlyerCharge:
    ldx.b actor_now
    lda.w actor_owner,x
    sec
    sbc.w #$0040
    sta.w actor_owner,x
    bpl .L1
    stz.w actor_frames,x
    lda.w #$0117
    jsr.w ActorSetAnimation
    lda.w #$0080
    sta.w actor_owner,x
    stz.w actor_move_routine,x
    stz.w actor_map_x,x
    lda.w #$000E
    sta.w actor_state,x
    lda.w #$001F
    jsr.w ActorUnpackToRam
    lda.w #$0001
    sta.w actor_move_choice,x
    lda.w #$0071
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    jsr.w FlyerHitAll
    ldx.b actor_now
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:9158 FlyerMoveClimb
; WHAT IT DOES: Movement each frame up and down only, bending upward.
; HOW: Adds the speed to the place with its fraction, then takes 1/256 from the speed.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29158, $C2914B)
FlyerMoveClimb:
    lda.w actor_y_part,x
    clc
    adc.w actor_speed_y_part,x
    sta.w actor_y_part,x
    lda.w actor_map_y,x
    adc.w actor_speed_y,x
    sta.w actor_map_y,x
    lda.w actor_speed_y_part,x
    sec
    sbc.w #$0100
    sta.w actor_speed_y_part,x
    lda.w actor_speed_y,x
    sbc.w #$0000
    sta.w actor_speed_y,x
    rts

; @routine C2:917F FlyerSinkIn
; WHAT IT DOES: State 6: the boss comes down from above to its fighting place.
; HOW: Two dots down a frame until it is past $160; then state 11.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2917F, $C29172)
FlyerSinkIn:
    ldx.b actor_now
    lda.w actor_map_y,x
    clc
    adc.w #$0002
    sta.w actor_map_y,x
    lda.w #$0160
    cmp.w actor_map_y,x
    bcs .L1
    stz.w actor_frames,x
    lda.w #$000B
    sta.w actor_state,x
    stz.w actor_frames,x
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:91A4 FlyerSwoop
; WHAT IT DOES: State 7: the boss flies across from right to left and hits all characters on the way.
; HOW: When it first is left of $128 every character is marked as hit and attack $6F is made; $B4 remembers
; that. At $28 or less state 17 follows. The mark used is bit 0, whatever the boss's own number.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C291A4, $C29197)
FlyerSwoop:
    ldx.b actor_now
    lda.w actor_start_routine,x
    bne .L1
    lda.w actor_map_x,x
    cmp.w #$0128
    bcs .L1
    lda.b word_ones
    sta.w actor_start_routine,x
    sep #$20
    lda.b #$01
    sta.w object_hit_by
    lda.b #$01
    sta.w girl_hit_by
    lda.b #$01
    sta.w sprite_child_hit_by
    rep #$20
    lda.w #$006F
    jsl StatusDoorActorSetKind
    ldx.b actor_now
.L1:
    lda.w #$0028
    cmp.w actor_map_x,x
    bcc .L2
    stz.w actor_frames,x
    lda.w #$0011
    sta.w actor_state,x
    stz.w actor_move_routine,x
    lda.w #$0080
    sta.w actor_owner,x
.L2:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:91F3 FlyerColoursAway
; WHAT IT DOES: Starts the slow change of the boss's four colour sets to the far look.
; HOW: Sets 4 to 7 each go to palette $66 over the same number of steps, $BB.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C291F3, $C291E6)
FlyerColoursAway:
    lda.w #$00BB
    ldx.w #$0066
    ldy.w #$0004
    jsr.w EffectFadeStart
    lda.w #$00BB
    ldx.w #$0066
    ldy.w #$0005
    jsr.w EffectFadeStart
    lda.w #$00BB
    ldx.w #$0066
    ldy.w #$0006
    jsr.w EffectFadeStart
    lda.w #$00BB
    ldx.w #$0066
    ldy.w #$0007
    jsr.w EffectFadeStart
    rts

; @routine C2:9224 FlyerMoveStraight
; WHAT IT DOES: Movement each frame in a straight line.
; HOW: Adds the speed to the place on both axes, with fractions.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C29224, $C29217)
FlyerMoveStraight:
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

; @routine C2:924B FlyerEnter
; WHAT IT DOES: State 8: a second after its start the boss flies in close and begins to soar away.
; HOW: Place $108, $160, angle and size 0, animation $114, a speed with the bend upward, the colours on
; their way to the far look, sound $D6; then state 1. The second number of the sound is what the matrix
; routine left in its index register.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2924B, $C2923E)
FlyerEnter:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bcc .L1
    lda.w #$0108
    sta.w actor_map_x,x
    lda.w #$0160
    sta.w actor_map_y,x
    stz.w actor_script_place,x
    stz.w actor_move_choice,x
    lda.w #$0114
    jsr.w ActorSetAnimation
    stz.w actor_owner,x
    lda.w #$0001
    sta.w actor_state,x
    lda.w #$3000
    sta.w actor_speed_x_part,x
    stz.w actor_speed_x,x
    lda.w #$8000
    sta.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    lda.w #lo16(FlyerMoveCurve)
    sta.w actor_move_routine,x
    lda.w #$0030
    sta.w turn_centre_x
    lda.w #$0018
    sta.w turn_centre_y
    jsr.w FlyerColoursAway
    jsr.w FlyerPictureTurn
    lda.w #$00D6
    jsr.w SoundActorEffect
.L1:
    clc
    rts

; @routine C2:92A8 FlyerFadeOut
; WHAT IT DOES: State 9: shortly after the spinning attack the boss is far away again.
; HOW: From frame 12 on: size $200, animation $112 and palette $66 straight into colour sets 4 to 7.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C292A8, $C2929B)
FlyerFadeOut:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bcc .L1
    stz.w actor_frames,x
    inc.w actor_state,x
    lda.w #$0200
    sta.w actor_owner,x
    lda.w #$0112
    jsr.w ActorSetAnimation
    lda.w #$000C
    sta.w turn_centre_x
    lda.w #$0006
    sta.w turn_centre_y
    lda.w #$0066
    ldx.w #$0004
    jsr.w EffectColorsCopy
    lda.w #$0066
    ldx.w #$0005
    jsr.w EffectColorsCopy
    lda.w #$0066
    ldx.w #$0006
    jsr.w EffectColorsCopy
    lda.w #$0066
    ldx.w #$0007
    jsr.w EffectColorsCopy
.L1:
    clc
    rts

; @routine C2:92F6 FlyerChargeStart
; WHAT IT DOES: State 10: a second later the boss sets out on its straight attack.
; HOW: On frame 60: shown again, size $800, angle 0, animation $113, a climbing movement, the four colour
; sets on their way to palettes $62 to $65, sound $D6; then state 5.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C292F6, $C292E9)
FlyerChargeStart:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$003C
    bne .L1
    stz.w actor_frames,x
    lda.w #$0005
    sta.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    stz.w actor_frames,x
    lda.w #$0800
    sta.w actor_owner,x
    stz.w actor_script_place,x
    lda.w #$0113
    jsr.w ActorSetAnimation
    stz.w actor_speed_x_part,x
    stz.w actor_speed_x,x
    lda.w #$C000
    sta.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    lda.w #lo16(FlyerMoveClimb)
    sta.w actor_move_routine,x
    lda.w #$0030
    sta.w turn_centre_x
    lda.w #$0020
    sta.w turn_centre_y
    lda.w #$005D
    ldx.w #$0062
    ldy.w #$0004
    jsr.w EffectFadeStart
    lda.w #$005D
    ldx.w #$0063
    ldy.w #$0005
    jsr.w EffectFadeStart
    lda.w #$005D
    ldx.w #$0064
    ldy.w #$0006
    jsr.w EffectFadeStart
    lda.w #$005D
    ldx.w #$0065
    ldy.w #$0007
    jsr.w EffectFadeStart
    ldx.b actor_now
    lda.w #$00D6
    jsr.w SoundActorEffect
    ldx.b actor_now
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:9463 FlyerLeave
; WHAT IT DOES: State 12: the fight over for now, the boss comes at the viewer and out of the picture.
; HOW: The size number falls by 8 a frame. Once below 0 packed picture 32 is made ready for loading and
; state 15 follows. The 0 meant for $B6 of the record goes to the offset the unpacker left behind, an
; original bug.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C29463, $C29456)
FlyerLeave:
    ldx.b actor_now
    lda.w actor_owner,x
    sec
    sbc.w #$0008
    sta.w actor_owner,x
    bpl .L1
    stz.w actor_frames,x
    lda.w #$0080
    sta.w actor_owner,x
    stz.w actor_map_x,x
    lda.w #$0117
    jsr.w ActorSetAnimation
    lda.w #$000F
    sta.w actor_state,x
    lda.w #$0020
    jsr.w ActorUnpackToRam
    stz.w actor_move_choice,x
    ldx.b actor_now
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:9499 FlyerRiseIn
; WHAT IT DOES: State 13: the boss comes up from below to its fighting place.
; HOW: Two dots up a frame until it is at $160; then state 11.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C29499, $C2948C)
FlyerRiseIn:
    ldx.b actor_now
    lda.w actor_map_y,x
    sec
    sbc.w #$0002
    sta.w actor_map_y,x
    lda.w #$0160
    cmp.w actor_map_y,x
    bcc .L1
    stz.w actor_frames,x
    lda.w #$000B
    sta.w actor_state,x
    stz.w actor_frames,x
.L1:
    jsr.w FlyerPictureTurn
    clc
    rts

; @routine C2:94BE FlyerLandPrepare
; WHAT IT DOES: State 14: loads the picture of the boss from the front and sends it in from above or below.
; HOW: Eight frames each ask for one block of the picture. Then animation $110; seven times in seventeen or
; so it comes from above (state 6), else from below (state 13). If the flag $0364 is set, packed picture 31
; is unpacked again first.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C294BE, $C294B1)
FlyerLandPrepare:
    lda.w big_enemy_brought_back
    beq .L1
    lda.w #$001F
    jsr.w ActorUnpackToRam
    stz.w big_enemy_brought_back
.L1:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0009
    bcc .L3
    stz.w actor_frames,x
    lda.w #$0080
    sta.w actor_owner,x
    lda.w #$0110
    jsr.w ActorSetAnimation
    lda.w #$0002
    sta.w actor_plane,x
    lda.w #$0001
    sta.w actor_move_choice,x
    lda.w #$0040
    sta.w turn_centre_x
    lda.w #$0040
    sta.w turn_centre_y
    lda.w #$0010
    jsr.w ActorRandom
    cmp.w #$0007
    bcs .L2
    ldx.b actor_now
    lda.w #$0006
    sta.w actor_state,x
    lda.w #$0128
    sta.w actor_map_x,x
    lda.w #$0070
    sta.w actor_map_y,x
    bra .L4
.L2:
    ldx.b actor_now
    lda.w #$000D
    sta.w actor_state,x
    lda.w #$0128
    sta.w actor_map_x,x
    lda.w #$0250
    sta.w actor_map_y,x
    bra .L4
.L3:
    jsr.w FlyerPictureLoad
.L4:
    clc
    rts

; @routine C2:9539 FlyerSwoopPrepare
; WHAT IT DOES: State 15: loads the picture of the boss from the side and sends it across.
; HOW: Eight frames each ask for one block of the picture. Then it starts at $228 with 8 dots a frame to
; the left, animation $115 and sound $D6, and state 7 follows. If the flag $0364 is set, packed picture 32
; is unpacked again first.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C29539, $C2952C)
FlyerSwoopPrepare:
    lda.w big_enemy_brought_back
    beq .L1
    lda.w #$0020
    jsr.w ActorUnpackToRam
    stz.w big_enemy_brought_back
.L1:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0009
    bcc .L2
    stz.w actor_frames,x
    lda.w #lo16(FlyerMoveStraight)
    sta.w actor_move_routine,x
    lda.w #$0080
    sta.w actor_owner,x
    lda.w #$0115
    jsr.w ActorSetAnimation
    stz.w actor_move_choice,x
    stz.w actor_start_routine,x
    lda.w #$0007
    sta.w actor_state,x
    lda.w #$0228
    sta.w actor_map_x,x
    lda.w #$FFF8
    sta.w actor_speed_x,x
    stz.w actor_speed_x_part,x
    stz.w actor_speed_y,x
    stz.w actor_speed_y_part,x
    lda.w #$0038
    sta.w turn_centre_x
    lda.w #$0020
    sta.w turn_centre_y
    lda.w #$00D6
    jsr.w SoundActorEffect
    bra .L3
.L2:
    jsr.w FlyerPictureLoad
.L3:
    clc
    rts

; @routine C2:964B FlyerEnterAgain
; WHAT IT DOES: State 17: shortly after its flight across the boss flies in close and soars away once more.
; HOW: As state 8, from frame 12 on, with the frame count set back and the angle left as it is. The second
; number of the sound is what the matrix routine left in its index register.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2964B, $C2963F)
FlyerEnterAgain:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bcc .L1
    lda.w #$0001
    sta.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_owner,x
    lda.w #$0114
    jsr.w ActorSetAnimation
    lda.w #$0108
    sta.w actor_map_x,x
    lda.w #$0160
    sta.w actor_map_y,x
    lda.w #$3000
    sta.w actor_speed_x_part,x
    stz.w actor_speed_x,x
    lda.w #$8000
    sta.w actor_speed_y_part,x
    stz.w actor_speed_y,x
    lda.w #lo16(FlyerMoveCurve)
    sta.w actor_move_routine,x
    jsr.w FlyerColoursAway
    lda.w #$0030
    sta.w turn_centre_x
    lda.w #$0018
    sta.w turn_centre_y
    jsr.w FlyerPictureTurn
    lda.w #$00D6
    jsr.w SoundActorEffect
.L1:
    clc
    rts

; The jump table of FlyerUpdate.
    %at($C28F51, $C28F47)
FlyerStateTable:
    dw lo16(FlyerStart)
    dw lo16(FlyerSoarAway)
    dw lo16(FlyerTurnFar)
    dw lo16(FlyerSpinStart)
    dw lo16(FlyerSpinStrike)
    dw lo16(FlyerCharge)
    dw lo16(FlyerSinkIn)
    dw lo16(FlyerSwoop)
    dw lo16(FlyerEnter)
    dw lo16(FlyerFadeOut)
    dw lo16(FlyerChargeStart)
    dw lo16(FlyerFight)
    dw lo16(FlyerLeave)
    dw lo16(FlyerRiseIn)
    dw lo16(FlyerLandPrepare)
    dw lo16(FlyerSwoopPrepare)
    dw lo16(FlyerShrinkAway)
    dw lo16(FlyerEnterAgain)
    dw lo16(FlyerDeathWait)
    dw lo16(FlyerDeathBlasts)
    dw lo16(FlyerEventEnd)
