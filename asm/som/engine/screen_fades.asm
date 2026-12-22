; The screen's fades, mosaic and flashes, and the scrolling to the led hero.

; @routine C0:8B09 ScreenFadeOutFast
; WHAT IT DOES: Begins to fade the screen out quickly.
; HOW: The goal is 0; the first step comes after one frame, then one every two.
; WAITS: no.
; Entry: nothing. Exit: y the numbers for the pace, $0201.
    %at($C08B09, $C08B09)
ScreenFadeOutFast:
    sep #$20
    rep #$10
    lda.b #$00
    sta.b fade_goal
    ldy.w #$0201
    bra ScreenFadeStart

; @routine C0:8B16 ScreenFadeOut
; WHAT IT DOES: Begins to fade the screen out.
; HOW: The goal is 0, with one step every four frames.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08B16, $C08B16)
ScreenFadeOut:
    sep #$20
    rep #$10
    lda.b #$00
    sta.b fade_goal
    ldy.w #$0401
    bra ScreenFadeStart

; @routine C0:8B23 ScreenFadeIn
; WHAT IT DOES: Begins to fade the screen in from the brightness it has.
; HOW: The goal is 15, with one step every four frames. Nothing is known to call it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08B23, $C08B23)
ScreenFadeIn:
    sep #$20
    rep #$10
    lda.b #$0F
    sta.b fade_goal
    ldy.w #$0401
    bra ScreenFadeStart

; @routine C0:8B30 ScreenFadeFromTo
; WHAT IT DOES: Begins a fade between two given brightnesses.
; HOW: Notes both at $E6 and $E7 and goes on to the pace.
; WAITS: no.
; Entry: x the brightness now in the low byte and the goal in the high one; y the frames until
; the first step in the low byte and between steps in the high one. Exit: nothing.
    %at($C08B30, $C08B30)
ScreenFadeFromTo:
    sep #$20
    rep #$10
    stx.b screen_brightness

; @routine C0:8B36 ScreenFadeStart
; WHAT IT DOES: Sets the pace of a fade and lets it begin.
; HOW: The count goes to $E4, the pace to $E5, and bit 0 of $E2 is set.
; WAITS: no.
; Entry: y the frames until the first step in the low byte and between steps in
; the high one. Exit: nothing.
    %at($C08B36, $C08B36)
ScreenFadeStart:
    sty.b fade_count
    lda.b #$01
    tsb.b screen_effects
    rts

; @routine C0:8B3D ScreenMosaicStart
; WHAT IT DOES: Lets the picture dissolve into blocks, or come together out of them.
; HOW: The count at $1057 starts at 0 for the one and at $80 for the other. Nothing
; is known to call it.
; WAITS: no.
; Entry: c set for dissolving, clear for coming together. Exit: nothing.
    %at($C08B3D, $C08B3D)
ScreenMosaicStart:
    sep #$30
    lda.b #$00
    ror a
    eor.b #$80
    sta.w flicker_step
    lda.b #$02
    tsb.b screen_effects
    rts

; @routine C0:8B4C ScreenFlashStart
; WHAT IT DOES: Lets the screen flash white for 64 frames.
; HOW: The count is at $1057, which the mosaic uses too; the brightness is
; kept at $1058. Nothing is known to call it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C08B4C, $C08B4C)
ScreenFlashStart:
    sep #$30
    lda.b #$40
    sta.w flicker_step
    lda.b screen_brightness
    sta.w ground_cosines+88
    lda.b #$04
    tsb.b screen_effects
    rts

; @routine C0:8B5E ScreenEffectsStep
; WHAT IT DOES: One frame of whatever the screen is doing: fading, dissolving, flashing,
; scrolling to the led hero, or letting a colour over the picture end.
; HOW: Bits 0 to 4 of $E2 say what is under way. A fade moves the brightness at $E6
; towards $E7 and ends with the screen switched off if that is 0. The flash is
; white in every other frame; in the frames between, nothing after it is
; done. The scrolling goes on by two dots a frame each way until the hero is
; within $7F to $81 both across and down. The colour ends when the count at $105A,
; which falls every fourth frame, is at 0. The mosaic and the flash share one count.
; WAITS: no.
; Entry: a whose high byte only goes to the scrolling. Exit: a as the scrolling
; leaves it, else as it was.
    %at($C08B5E, $C08B5E)
ScreenEffectsStep:
    sep #$30
    lda.b screen_effects
    bne .L1
    rts
.L1:
    sep #$30
    lda.b #$01
    bit.b screen_effects
    beq .L6
    dec.b fade_count
    bne .L6
    lda.b fade_pace
    sta.b fade_count
    lda.b screen_brightness
    bpl .L2
    lda.b #$00
.L2:
    cmp.b fade_goal
    beq .L4
    bcc .L3
    dec a
    bra .L4
.L3:
    inc a
.L4:
    sta.b screen_brightness
    cmp.b fade_goal
    bne .L6
    cmp.b #$00
    bne .L5
    lda.b #$8F
    sta.b screen_brightness
.L5:
    lda.b #$01
    trb.b screen_effects
.L6:
    lda.b #$02
    bit.b screen_effects
    beq .L11
    lda.w flicker_step
    bpl .L7
    clc
    adc.b #$02
    bcc .L9
    lda.b map_mosaic
    sta.w MOSAIC
    bra .L8
.L7:
    clc
    adc.b #$02
    bpl .L9
.L8:
    lda.b #$02
    trb.b screen_effects
    bra .L14
.L9:
    sta.w flicker_step
    bpl .L10
    eor.b #$FF
.L10:
    asl a
    and.b #$F0
    ora.b #$07
    sta.w MOSAIC
.L11:
    lda.b #$04
    bit.b screen_effects
    beq .L14
    lda.w flicker_step
    beq .L13
    dec.w flicker_step
    bne .L13
    lda.b #$04
    trb.b screen_effects
.L12:
    lda.b #$02
    sta.w CGWSEL
    lda.b map_colour_sums
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
    rts
.L13:
    lda.b frame_counter
    lsr a
    bcc .L12
    stz.w CGWSEL
    lda.b #$0F
    sta.w CGADSUB
    lda.b #$FF
    sta.w COLDATA
.L14:
    lda.b #$08
    bit.b screen_effects
    beq .L22
    rep #$10
    ldx.b led_hero
    lda.l object_screen_x,x
    stz.b scroll_step_x
    cmp.b #$7F
    bcc .L15
    cmp.b #$82
    bcs .L15
    stz.b scroll_step_y
    lda.l object_screen_y,x
    cmp.b #$7F
    bcc .L18
    cmp.b #$82
    bcs .L18
    lda.b #$08
    trb.b screen_effects
    rts
.L15:
    bcs .L16
    lda.b #$82
    bra .L17
.L16:
    lda.b #$02
.L17:
    sta.b scroll_step_x
    lda.l object_screen_y,x
    stz.b scroll_step_y
    cmp.b #$7F
    bcc .L18
    cmp.b #$82
    bcs .L18
    bra .L21
.L18:
    bcs .L19
    lda.b #$82
    bra .L20
.L19:
    lda.b #$02
.L20:
    sta.b scroll_step_y
.L21:
    jsr.w MapScrollFirstLeadsDoor
    sec
    rts
.L22:
    lda.b #$10
    bit.b screen_effects
    beq .L24
    lda.b frame_counter
    and.b #$03
    bne .L23
    dec.w colour_end_count
    bne .L23
    lda.b #$10
    trb.b screen_effects
    lda.b map_sub_screens
    sta.w TS
    lda.b map_colour_sums
    sta.w CGADSUB
    lda.b #$E0
    sta.w COLDATA
.L23:
    rts
.L24:
    rts
