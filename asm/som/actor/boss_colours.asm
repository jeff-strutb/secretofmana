; Actors that do nothing but move colours while a boss is there.

; @routine C2:415D EnemyShineUpdate
; WHAT IT DOES: Runs the actor that sends four colours round in a ring.
; HOW: Its state picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go, here never.
    %at($C2415D, $C24131)
EnemyShineUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyShineStateTable,x)

; @routine C2:4169 EnemyShineStart
; WHAT IT DOES: First frame of the actor with the ring of colours.
; HOW: Next state, frame count 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24169, $C2413D)
EnemyShineStart:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    clc
    rts

; @routine C2:4173 EnemyShineTurn
; WHAT IT DOES: Moves four colours on by one place each frame.
; HOW: Colours 12 to 15 of row 14 of the palettes in work RAM: the first is kept, 15 goes to 12, 14 to 15,
; 13 to 14, and the kept one to 13. Done when the frame count is 1, which is then set back to 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24173, $C24147)
EnemyShineTurn:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0001
    bne .L1
    lda.w shine_colour_1
    sta.b actor_scratch_1
    lda.w shine_colour_4
    sta.w shine_colour_1
    lda.w shine_colour_3
    sta.w shine_colour_4
    lda.w shine_colour_2
    sta.w shine_colour_3
    lda.b actor_scratch_1
    sta.w shine_colour_2
    ldx.b actor_now
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:41A0 EnemyPulseUpdate
; WHAT IT DOES: Runs the actor that makes one colour go to and fro.
; HOW: Its state picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go, here never.
    %at($C241A0, $C24174)
EnemyPulseUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyPulseStateTable,x)

; @routine C2:41AE EnemyPulseStart
; WHAT IT DOES: First frame of the actor with the pulsing colour.
; HOW: Next state, frame count 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C241AE, $C24182)
EnemyPulseStart:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    clc
    rts

; @routine C2:41B8 EnemyPulseForth
; WHAT IT DOES: Sends the pulsing colour one way.
; HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
; palette $15; then comes the state for the way back.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C241B8, $C2418C)
EnemyPulseForth:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0006
    bne .L1
    lda.w #$0003
    ldx.w #$0015
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts

; @routine C2:41D8 EnemyPulseBack
; WHAT IT DOES: Sends the pulsing colour the other way.
; HOW: As the way forth, towards palette $12, and back to the state before.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C241D8, $C241AC)
EnemyPulseBack:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0006
    bne .L1
    lda.w #$0003
    ldx.w #$0012
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    dec.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts

if !JP
; @routine_jp C2:41CC EnemyPulseSecondUpdate
; WHAT IT DOES: Runs a second actor with a pulsing colour, for other palettes.
; HOW: Its state picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go, here never.
    %at($C241CC, $C241CC)
EnemyPulseSecondUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyPulseSecondStateTable,x)
endif

if !JP
; @routine_jp C2:41DA EnemyPulseSecondStart
; WHAT IT DOES: First frame of the second actor with a pulsing colour.
; HOW: Next state, frame count 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C241DA, $C241DA)
EnemyPulseSecondStart:
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
    clc
    rts
endif

if !JP
; @routine_jp C2:41E4 EnemyPulseSecondForth
; WHAT IT DOES: Sends the second pulsing colour one way.
; HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
; palette $19, and the next state comes.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C241E4, $C241E4)
EnemyPulseSecondForth:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0006
    bne .J1
    lda.w #$0003
    ldx.w #$0019
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
.J1:
    clc
    rts
endif

if !JP
; @routine_jp C2:4204 EnemyPulseSecondBack
; WHAT IT DOES: Sends the second pulsing colour the other way.
; HOW: As the way forth, towards palette $16, and back to the state before.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C24204, $C24204)
EnemyPulseSecondBack:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0006
    bne .J1
    lda.w #$0003
    ldx.w #$0016
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    dec.w actor_state,x
    stz.w actor_frames,x
.J1:
    clc
    rts
endif

; @routine C2:50BA EnemyRootedGlowUpdate
; WHAT IT DOES: Runs the actor that makes the rooted boss's row of colours go to and fro.
; HOW: Its state picks one of three routines. Only a routine nothing calls makes this actor.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go.
    %at($C250BA, $C250DE)
EnemyRootedGlowUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyRootedGlowStateTable,x)

; @routine C2:50C8 EnemyRootedGlowStart
; WHAT IT DOES: Works out the two palettes the glow goes between.
; HOW: Five times the variant and $22 or $20; the second sum takes the first one's carry, which is 0. They
; are kept in $B0 and $B2.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C250C8, $C250EC)
EnemyRootedGlowStart:
    ldx.b actor_now
    inc.w actor_state,x
    lda.w actor_variant,x
    asl a
    asl a
    clc
    adc.w actor_variant,x
    clc
    adc.w #$0022
    sta.w actor_owner,x
    lda.w actor_variant,x
    asl a
    asl a
    clc
    adc.w actor_variant,x
    adc.w #$0020
    sta.w actor_script_place,x
    clc
    rts

; @routine C2:50EE EnemyRootedGlowForth
; WHAT IT DOES: Sends the glow one way.
; HOW: Twelve frames after the last change row 15 starts to fade in eight steps to the palette in $B0. If the
; boss's state is 4 or more the actor goes.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is to go.
    %at($C250EE, $C25112)
EnemyRootedGlowForth:
    ldx.b actor_now
    lda.w actor_start_routine,x
    tax
    lda.w actor_state,x
    cmp.w #$0004
    bcs .L2
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bne .L1
    lda.w actor_owner,x
    tax
    lda.w #$0008
    ldy.w #$000F
    jsr.w EffectFadeStart
    ldx.b actor_now
    inc.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; @routine C2:511F EnemyRootedGlowBack
; WHAT IT DOES: Sends the glow the other way.
; HOW: As the way forth, with the palette in $B2, and back to the state before.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is to go.
    %at($C2511F, $C25143)
EnemyRootedGlowBack:
    ldx.b actor_now
    lda.w actor_start_routine,x
    tax
    lda.w actor_state,x
    cmp.w #$0004
    bcs .L2
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bne .L1
    lda.w actor_script_place,x
    tax
    lda.w #$0008
    ldy.w #$000F
    jsr.w EffectFadeStart
    ldx.b actor_now
    dec.w actor_state,x
    stz.w actor_frames,x
.L1:
    clc
    rts
.L2:
    sec
    rts

; The jump table of EnemyPulseSecondUpdate.
if !JP
    %at($C241D4, $C241D4)
EnemyPulseSecondStateTable:
    dw lo16(EnemyPulseSecondStart)
    dw lo16(EnemyPulseSecondForth)
    dw lo16(EnemyPulseSecondBack)
endif

; The jump table of EnemyShineUpdate.
    %at($C24165, $C24139)
EnemyShineStateTable:
    dw lo16(EnemyShineStart)
    dw lo16(EnemyShineTurn)

; The jump table of EnemyPulseUpdate.
    %at($C241A8, $C2417C)
EnemyPulseStateTable:
    dw lo16(EnemyPulseStart)
    dw lo16(EnemyPulseForth)
    dw lo16(EnemyPulseBack)

; The jump table of EnemyRootedGlowUpdate.
    %at($C250C2, $C250E6)
EnemyRootedGlowStateTable:
    dw lo16(EnemyRootedGlowStart)
    dw lo16(EnemyRootedGlowForth)
    dw lo16(EnemyRootedGlowBack)
