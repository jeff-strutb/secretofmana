; A boss one can see through, and the part that goes with it: moves, colours, blending of layers.

; @routine C2:6DE7 EnemyPhantomStart
; WHAT IT DOES: Start of the see-through boss: makes the part that goes with it.
; HOW: The part keeps the boss's record in $B0. $7E is cleared in the part's record, not in the boss's. If no
; actor is free the maker hands back 9 in place of a record, and the words go to $7E:00B9 and $7E:0087.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C26DE7, $C26DF7)
EnemyPhantomStart:
    stx.b actor_scratch_1
    ldx.w #lo16(EnemyPhantomPartUpdate)
    ldy.w #$2909
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_owner,x
    stz.w actor_mode,x
    rts

; @routine C2:6DFB EnemyPhantomChooseMove
; WHAT IT DOES: Picks the boss's next move.
; HOW: In the first shape one time in five a fixed script, else one by the character's direction, from one
; table within eight steps of 16 and another beyond. In the other shape the top bit of $7E chooses between
; two tables by direction; where a table holds 0, one of two scripts comes up by chance. With that bit clear
; one time in five it is a fixed script.
; WAITS: no.
; Entry: self, the actor's record. Exit: the address of the move's script.
    %at($C26DFB, $C26E0B)
EnemyPhantomChooseMove:
    lda.w actor_mode,x
    bit.w #$0001
    bne .L3
    lda.w #$0004
    jsr.w ActorRandom
    beq .L2
    ldx.b actor_now
    jsr.w ActorLookAtNearestFour
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    cmp.w #$0008
    bcs .L1
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l phantom_moves_near,x
    rts
.L1:
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l phantom_moves_far,x
    rts
.L2:
    lda.w #ver($E85C,$E880)
    rts
.L3:
    ldx.b actor_now
    jsr.w ActorLookAtNearestFour
    lda.w actor_mode,x
    bit.w #$8000
    bne .L6
    lda.w #$0004
    jsr.w ActorRandom
    beq .L5
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l phantom_other_moves,x
    beq .L4
    rts
.L4:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l phantom_spare_moves,x
    rts
.L5:
    lda.w #ver($E860,$E884)
    rts
.L6:
    ldx.b actor_now
    lda.w actor_hero_direction,x
    asl a
    tax
    lda.l phantom_other_moves_turned,x
    beq .L7
    rts
.L7:
    lda.w #$0001
    jsr.w ActorRandom
    asl a
    tax
    lda.l phantom_spare_moves_turned,x
    rts

; @routine C2:6E82 EnemyPhantomChooseAttack
; WHAT IT DOES: Picks the boss's next attack.
; HOW: In the first shape the top bit of $7E turns over each time, and one of nine scripts or one of seven
; comes up by chance. In the other shape it is a fixed script, or no attack while the top bit is set.
; WAITS: no.
; Entry: self, the actor's record. Exit: false and the script's address, or true and the word at $7E for no
; attack.
    %at($C26E82, $C26E92)
EnemyPhantomChooseAttack:
    lda.w actor_mode,x
    bit.w #$0001
    bne .L2
    eor.w #$8000
    sta.w actor_mode,x
    bmi .L1
    lda.w #$0006
    jsr.w ActorRandom
    asl a
    tax
    lda.l phantom_attacks,x
    clc
    rts
.L1:
    lda.w #$0008
    jsr.w ActorRandom
    asl a
    tax
    lda.l phantom_attacks_turned,x
    clc
    rts
.L2:
    bit.w #$8000
    bne .L3
    lda.w #ver($E894,$E8B8)
    clc
    rts
.L3:
    sec
    rts

; @routine C2:6EBA EnemyPhantomThirdScript
; WHAT IT DOES: Finds the script for the shape the boss is in, for the third of the choosing routines.
; HOW: Bit 0 of $7E chooses between two.
; The one place that jumps here is itself never called, so nothing comes of it.
; WAITS: no.
; Entry: self, the actor's record. Exit: the script's address.
    %at($C26EBA, $C26ECA)
EnemyPhantomThirdScript:
    lda.w actor_mode,x
    bit.w #$0001
    bne .L1
    lda.w #ver($E84A,$E86E)
    rts
.L1:
    lda.w #ver($E84C,$E870)
    rts

; @routine C2:6ECA EnemyPhantomNothing
; WHAT IT DOES: Nothing: the boss has no routine of its own for this field of its record.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26ECA, $C26EDA)
EnemyPhantomNothing:
    rts

; @routine C2:6ECB EnemyPhantomBlendOn
; WHAT IT DOES: Makes the second background layer see-through.
; HOW: Takes the layer off the main screen and puts it on the second one, and lets the colour sum work on the
; first layer. The game's own copies of the three registers stay as they are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26ECB, $C26EDB)
EnemyPhantomBlendOn:
    sep #$20
    lda.w map_main_screens
    and.b #$FD
    sta.l TM
    lda.w actor_screen_y
    ora.b #$02
    sta.l TS
    lda.w actor_screen_y+1
    ora.b #$01
    sta.l CGADSUB
    rep #$20
    rts

; @routine C2:6EEB EnemyPhantomBlendOff
; WHAT IT DOES: Puts the layers back as they were before EnemyPhantomBlendOn.
; HOW: Writes the game's copies of the three registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26EEB, $C26EFB)
EnemyPhantomBlendOff:
    sep #$20
    lda.w map_main_screens
    sta.l TM
    lda.w actor_screen_y
    sta.l TS
    lda.w actor_screen_y+1
    sta.l CGADSUB
    rep #$20
    rts

; @routine C2:6F05 EnemyPhantomColoursAway
; WHAT IT DOES: Takes the colours of palette lines 6 and 7 away.
; HOW: Notes colour set 0 for both lines and makes an actor for each that brings it in slowly.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26F05, $C26F15)
EnemyPhantomColoursAway:
    sep #$20
    lda.b #$00
    ldx.w #$0006
    sta.w colour_row_palettes,x
    inx
    sta.w colour_row_palettes,x
    rep #$20
    ldx.w #$0000
    ldy.w #$0006
    lda.w #$0036
    jsr.w EffectFadeStart
    ldx.w #$0000
    ldy.w #$0007
    lda.w #$0036
    jsr.w EffectFadeStart
    rts

; @routine C2:6F2E EnemyPhantomColoursOther
; WHAT IT DOES: Gives the boss the colours of its other shape.
; HOW: Set $44 into line 13 at once and slowly into line 6, set $3F slowly into line 7. For line 7, set $44
; is noted at $0346 although $3F is brought in. At last colour run $25 is started.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26F2E, $C26F3E)
EnemyPhantomColoursOther:
    lda.w #$0044
    ldx.w #$000D
    jsr.w EffectColorsSet
    sep #$20
    lda.b #$44
    ldx.w #$0006
    sta.w colour_row_palettes,x
    lda.b #$44
    inx
    sta.w colour_row_palettes,x
    rep #$20
    ldx.w #$0044
    ldy.w #$0006
    lda.w #$0036
    jsr.w EffectFadeStart
    ldx.w #$003F
    ldy.w #$0007
    lda.w #$0036
    jsr.w EffectFadeStart
    lda.w #$0025
    jsr.w ActorUnpackToRam
    rts

; @routine C2:6F68 EnemyPhantomColoursFirst
; WHAT IT DOES: Gives the boss the colours of its first shape.
; HOW: Set $3C into line 13 at once, sets $42 and $3F slowly into lines 6 and 7.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C26F68, $C26F78)
EnemyPhantomColoursFirst:
    lda.w #$003C
    ldx.w #$000D
    jsr.w EffectColorsSet
    sep #$20
    lda.b #$42
    ldx.w #$0006
    sta.w colour_row_palettes,x
    lda.b #$3F
    inx
    sta.w colour_row_palettes,x
    rep #$20
    ldx.w #$0042
    ldy.w #$0006
    lda.w #$0036
    jsr.w EffectFadeStart
    ldx.w #$003F
    ldy.w #$0007
    lda.w #$0036
    jsr.w EffectFadeStart
    rts

; @routine C2:6F9C EnemyPhantomPartUpdate
; WHAT IT DOES: Runs the state of the part that goes with the boss.
; HOW: The state number ($94) picks one of four routines: start, follow, wait for the boss's end, end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the part may go.
    %at($C26F9C, $C26FAC)
EnemyPhantomPartUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyPhantomPartStateTable,x)

; @routine C2:6FAC EnemyPhantomPartStart
; WHAT IT DOES: State 0 of the part: brings it into play.
; HOW: Animation $FA, the colour run at its first step and no animation noted yet ($B4), then the next
; state's work at once.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C26FAC, $C26FBC)
EnemyPhantomPartStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w #$00FA
    jsr.w ActorSetAnimation
    lda.w #$0001
    sta.w actor_in_use,x
    stz.w actor_script_place,x
    stz.w actor_start_routine,x

; @routine C2:6FC3 EnemyPhantomPartFollow
; WHAT IT DOES: State 1 of the part: stays where the boss is and shows what goes with his pose.
; HOW: Takes his place, then his animation's partner, then a step of the colours. When he is in state 4 or
; later the next state follows.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C26FC3, $C26FD3)
EnemyPhantomPartFollow:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0004
    bcs .L1
    lda.w actor_map_x,y
    sta.w actor_map_x,x
    lda.w actor_map_y,y
    sta.w actor_map_y,x
    jsr.w EnemyPhantomPartPicture
    jsr.w EnemyPhantomPartColours
    clc
    rts
.L1:
    inc.w actor_state,x
    clc
    rts

; @routine C2:6FE9 EnemyPhantomPartEndWait
; WHAT IT DOES: State 2 of the part: waits for the last stage of the boss's end.
; HOW: When he is in state 6 or later it gets animation $133 and goes to the next state.
; WAITS: no.
; Entry: nothing. Exit: false, the part stays.
    %at($C26FE9, $C26FF9)
EnemyPhantomPartEndWait:
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w actor_state,y
    cmp.w #$0006
    bcc .L1
    lda.w #$0133
    jsr.w ActorSetAnimation
    inc.w actor_state,x
.L1:
    clc
    rts

; @routine C2:7001 EnemyPhantomPartEnd
; WHAT IT DOES: State 3 of the part: it goes.
; HOW: Hands back true.
; WAITS: no.
; Entry: nothing. Exit: true.
    %at($C27001, $C27011)
EnemyPhantomPartEnd:
    sec
    rts

; @routine C2:7003 EnemyPhantomPartPicture
; WHAT IT DOES: Gives the part the animation that goes with the boss's pose.
; HOW: The word at $7A of the boss's record picks it from a table. $B4 of the part keeps the last one, so
; that an animation is not started again while it runs.
; WAITS: no.
; Entry: boss, the boss's record. Exit: the part's record.
    %at($C27003, $C27013)
EnemyPhantomPartPicture:
    lda.w actor_step,y
    asl a
    tax
    lda.l phantom_part_animations,x
    ldx.b actor_now
    cmp.w actor_start_routine,x
    beq .L1
    sta.w actor_start_routine,x
    jsr.w ActorSetAnimation
.L1:
    rts

; @routine C2:701A EnemyPhantomPartColours
; WHAT IT DOES: Every other frame, gives the boss and the part the next colours of their run.
; HOW: Only in odd frames of the part's count and while the boss has an animation. Animation $133 of the part
; and the one numbered $FC move only line 13, $FA and $FB move three lines; animations below $FA none.
; WAITS: no.
; Entry: self, the part's record; boss, the boss's record. Exit: nothing.
    %at($C2701A, $C2702A)
EnemyPhantomPartColours:
    lda.w actor_frames,x
    bit.w #$0001
    beq .L1
    lda.w actor_animation,y
    beq .L1
    lda.w actor_animation,x
    cmp.w #$0133
    beq EnemyPhantomColourStepBoss
    sec
    sbc.w #$00FA
    bmi .L1
    asl a
    tax
    jmp.w (EnemyPhantomColourStepTable,x)
.L1:
    rts

; @routine C2:7041 EnemyPhantomColourStepAll
; WHAT IT DOES: The next step of the colour run for palette lines 6, 7 and 13.
; HOW: The step, 0 to 3 in $B2, picks a colour set for each line from three lists of four.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27041, $C27051)
EnemyPhantomColourStepAll:
    ldx.b actor_now
    lda.w actor_script_place,x
    tax
    phx
    lda.l phantom_colours_line_6,x
    and.w #$00FF
    ldx.w #$0006
    jsr.w EffectColorsSet
    plx
    phx
    lda.l phantom_colours_line_7,x
    and.w #$00FF
    ldx.w #$0007
    jsr.w EffectColorsSet
    plx
    lda.l phantom_colours_line_13,x
    and.w #$00FF
    ldx.w #$000D
    jsr.w EffectColorsSet
    ldx.b actor_now
    inc.w actor_script_place,x
    lda.w actor_script_place,x
    and.w #$0003
    sta.w actor_script_place,x
    rts

; @routine C2:7081 EnemyPhantomColourStepBoss
; WHAT IT DOES: The next step of the colour run for palette line 13 alone.
; HOW: The step, 0 to 3 in $B2, picks a colour set from a list of four.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C27081, $C27091)
EnemyPhantomColourStepBoss:
    ldx.b actor_now
    lda.w actor_script_place,x
    tax
    lda.l phantom_colours_boss,x
    and.w #$00FF
    ldx.w #$000D
    jsr.w EffectColorsSet
    ldx.b actor_now
    inc.w actor_script_place,x
    lda.w actor_script_place,x
    and.w #$0003
    sta.w actor_script_place,x
    rts

; The jump table of EnemyPhantomPartUpdate.
    %at($C26FA4, $C26FB4)
EnemyPhantomPartStateTable:
    dw lo16(EnemyPhantomPartStart)
    dw lo16(EnemyPhantomPartFollow)
    dw lo16(EnemyPhantomPartEndWait)
    dw lo16(EnemyPhantomPartEnd)

; The jump table of EnemyPhantomPartColours.
    %at($C2703B, $C2704B)
EnemyPhantomColourStepTable:
    dw lo16(EnemyPhantomColourStepAll)
    dw lo16(EnemyPhantomColourStepAll)
    dw lo16(EnemyPhantomColourStepBoss)
