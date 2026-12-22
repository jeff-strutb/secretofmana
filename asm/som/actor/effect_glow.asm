; Two actors that only change colours of the scenery: a glow and a run of colours.

; @routine C2:8A91 EffectGlowUpdate
; WHAT IT DOES: Runs the glow's state for this frame.
; HOW: The state number ($94) picks the routine: start or cycle.
; WAITS: no.
; Entry: self, the actor's record. Exit: false, the glow stays.
    %at($C28A91, $C28A87)
EffectGlowUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EffectGlowStateTable,x)

; @routine C2:8A9D EffectGlowStart
; WHAT IT DOES: State 0: sets the glow up at a fixed place and starts the cycle.
; HOW: Place 192, 192, animation $173, step 0, fields $70 at 8 and $22 at 0; then runs the cycle at once.
; WAITS: no.
; Entry: nothing. Exit: false, the glow stays.
    %at($C28A9D, $C28A93)
EffectGlowStart:
    ldx.b actor_now
    lda.w #$00C0
    sta.w actor_map_x,x
    lda.w #$00C0
    sta.w actor_map_y,x
    inc.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0173
    jsr.w ActorSetAnimation
    stz.w actor_owner,x
    lda.w #$0008
    sta.w actor_flags,x
    stz.w actor_screen_y,x

; @routine C2:8AC6 EffectGlowCycle
; WHAT IT DOES: State 1: loads the next palette of the glow every second frame.
; HOW: Six palette numbers in a table ($7E up to $81 and back) go round into colour set 14.
; WAITS: no.
; Entry: nothing. Exit: false, the glow stays.
    %at($C28AC6, $C28ABC)
EffectGlowCycle:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0002
    bcc .L1
    lda.w actor_owner,x
    tax
    lda.l glow_palettes,x
    and.w #$00FF
    ldx.w #$000E
    jsr.w EffectColorsSet
    ldx.b actor_now
    stz.w actor_frames,x
    inc.w actor_owner,x
    lda.w actor_owner,x
    cmp.w #$0006
    bcc .L1
    stz.w actor_owner,x
.L1:
    clc
    rts

; @routine C2:986D EffectColourRunUpdate
; WHAT IT DOES: Runs the state of the actor that makes two rows of colours run beside the flying boss.
; HOW: The state number ($94) picks the routine: start or run.
; WAITS: no.
; Entry: self, the actor's record. Exit: false, the actor stays.
    %at($C2986D, $C29862)
EffectColourRunUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EffectColourRunStateTable,x)

; @routine C2:9879 EffectColourRunStart
; WHAT IT DOES: State 0: sets the actor up at a fixed place and starts the run.
; HOW: Place $128, $190, animation $172; then runs the next state at once.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C29879, $C2986E)
EffectColourRunStart:
    ldx.b actor_now
    lda.w #$0128
    sta.w actor_map_x,x
    lda.w #$0190
    sta.w actor_map_y,x
    inc.w actor_state,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$0172
    jsr.w ActorSetAnimation
    stz.w actor_owner,x
    stz.w actor_screen_y,x

; @routine C2:989C EffectColourRunGo
; WHAT IT DOES: State 1: moves the colours on by one every frame.
; HOW: Calls the turn and stays for good.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C2989C, $C29891)
EffectColourRunGo:
    jsr.w EffectColourRunTurn
    clc
    rts

; @routine C2:98A1 EffectColourRunTurn
; WHAT IT DOES: Turns two groups of four colours in the palette buffer by one place each.
; HOW: The last colour of a group is kept aside, the other three move up one, the last becomes the first.
; The groups are colours 12 to 15 of two neighbouring sets.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C298A1, $C29896)
EffectColourRunTurn:
    lda.w run_colours+6
    sta.b actor_scratch_1
    lda.w run_colours+4
    sta.w run_colours+6
    lda.w run_colours+2
    sta.w run_colours+4
    lda.w run_colours
    sta.w run_colours+2
    lda.b actor_scratch_1
    sta.w run_colours
    lda.w shine_colour_4
    sta.b actor_scratch_1
    lda.w shine_colour_3
    sta.w shine_colour_4
    lda.w shine_colour_2
    sta.w shine_colour_3
    lda.w shine_colour_1
    sta.w shine_colour_2
    lda.b actor_scratch_1
    sta.w shine_colour_1
    rts

; The jump table of EffectGlowUpdate.
    %at($C28A99, $C28A8F)
EffectGlowStateTable:
    dw lo16(EffectGlowStart)
    dw lo16(EffectGlowCycle)

; The jump table of EffectColourRunUpdate.
    %at($C29875, $C2986A)
EffectColourRunStateTable:
    dw lo16(EffectColourRunStart)
    dw lo16(EffectColourRunGo)
