; The waits of a running event, and the led hero made to stand still for it.

; @routine C1:F310 EventWaitFrames
; WHAT IT DOES: State $82 of an event: waits a number of frames.
; HOW: Counts $4F down once a frame and reads on when it comes to 0.
; WAITS: no; it looks once a frame.
; Entry: y handed through. Exit: nothing.
    %at($C1F310, $C1F310)
EventWaitFrames:
    dec.b event_wait_frames
    beq .L1
    rts
.L1:
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F31C EventWaitButton
; WHAT IT DOES: State $83 of an event: waits until the player who leads the party presses a button.
; HOW: The led hero's record tells which player it is, 1 to 3; no player counts as the first and a
; fourth as the third. Any of the top six bits of that player's new presses will do, and the presses
; are taken.
; WAITS: no; it looks once a frame.
; Entry: y handed through. Exit: nothing.
    %at($C1F31C, $C1F31C)
EventWaitButton:
    rep #$10
    ldx.b led_hero
    lda.w object_player,x
    beq .L1
    dec a
    cmp.b #$03
    bne .L1
    lda.b #$02
.L1:
    sep #$10
    tax
    lda.b #$FC
    bit.b pads_pressed,x
    bne .L2
    rts
.L2:
    lda.b #$00
    sta.b pads_pressed,x
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F341 EventWaitNothing
; WHAT IT DOES: State $84 of an event: no wait at all, the event goes on.
; HOW: Sets the state back to reading and runs on.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1F341, $C1F341)
EventWaitNothing:
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F348 EventWaitActors
; WHAT IT DOES: State $85 of an event: waits until no actor is busy with an order.
; HOW: Goes through the records from the last one back to the first: all twelve, on a map with fights only
; six, and with a boss in play only the three heroes. One that is there (its first byte neither 0 nor
; above $7F) and has something in $E042 keeps the event waiting.
; WAITS: no; it looks once a frame.
; Entry: a not used, y handed through. Exit: nothing.
    %at($C1F348, $C1F348)
EventWaitActors:
    rep #$10
    ldx.w #$1600
    bit.b map_has_fights
    bpl .L1
    ldx.w #$0A00
    bit.b boss_flags
    bpl .L1
    ldx.w #$0400
.L1:
    lda.w object_state,x
    beq .L2
    bmi .L2
    lda.w object_event_waits,x
    beq .L2
    rts
.L2:
    rep #$20
    txa
    sec
    sbc.w #$0200
    tax
    sep #$20
    bpl .L1
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F37B EventWaitScroll
; WHAT IT DOES: State $86 of an event: waits until the screen has scrolled to the led hero.
; HOW: Reads on once bit 3 of $E2 is clear.
; WAITS: no; it looks once a frame.
; Entry: y handed through. Exit: nothing.
    %at($C1F37B, $C1F37B)
EventWaitScroll:
    lda.b screen_effects
    bit.b #$08
    beq .L1
    rts
.L1:
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F389 EventWaitSpare
; WHAT IT DOES: States $87 to $8F of an event: no wait, the event goes on.
; HOW: Sets the state back to reading and runs on.
; WAITS: no.
; Entry: y handed through. Exit: nothing.
    %at($C1F389, $C1F389)
EventWaitSpare:
    lda.b #$01
    sta.b event_state
    brl EventRun

; @routine C1:F390 EventHaltHero
; WHAT IT DOES: Makes the hero who leads stand still when an event starts, with an empty recharge figure.
; HOW: Clears the first tiles of the hero's figure at $0A50 (16 bytes a hero) and gives the last word an
; empty tile. In the record the held and forced states are cleared, and $FF as the running animation
; makes the picture be chosen anew.
; WAITS: no.
; Entry: x the hero's record. Exit: a $28FF, y the place of the hero's figure, both left over.
    %at($C1F390, $C1F390)
EventHaltHero:
    rep #$20
    txa
    xba
    asl a
    asl a
    asl a
    tay
    lda.w #$0000
    sta.w recharge_tiles,y
    sta.w recharge_tiles+2,y
    sta.w recharge_tiles+3,y
    sta.w hero_charge_step,x
    lda.w #$2817
    sta.w recharge_tiles+6,y
    sep #$20
    lda.b #$00
    sta.w object_forced_time,x
    sta.w object_deed,x
    sta.w hero_buttons,x
    sta.w object_animation,x
    sta.w object_slant,x
    lda.b #$FF
    sta.w object_animated,x
    stz.w hero_run_and_figure,x
    rts
