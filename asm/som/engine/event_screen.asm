; Event orders for the screen, the colours, the sound and the text window.

; @routine C1:EA99 EventOrderMapPiecesAll
; WHAT IT DOES: Event order $0A: puts the changing pieces of the map in order again, after flags have
; changed.
; HOW: The far routine with the carry set does the whole map.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EA99, $C1EA99)
EventOrderMapPiecesAll:
    rep #$20
    inc.b event_pointer
    sec
    jsl low(MapPiecesRefreshFar)
    rts

; @routine C1:ED35 EventOrderEffect
; WHAT IT DOES: Event order $2D: effects of the screen.
; HOW: By the byte behind it. 0 starts a white flicker, 1 lets it end. 2 shakes the screen down and up,
; 3 across, 4 stops the shaking. 5, 6 and $80 to $8F move the colours towards the word that follows, in
; $20, $60 or the low four bits as the way of doing it. 7 marks a movement of colours for its end. 8
; brings the led hero to the middle of the screen and waits for it. Everything else does nothing.
; WAITS: no; the wait is a state of the event.
; Entry: y handed through. Exit: nothing.
    %at($C1ED35, $C1ED35)
EventOrderEffect:
    lda.b scratch_f
    bpl .L2
    cmp.b #$90
    bcs .L1
    and.b #$0F
    bra .L9
.L1:
    brl .L13
.L2:
    bne .L3
    lda.b #$00
    sta.w flicker_step
    lda.b screen_brightness
    sta.w ground_cosines+88
    lda.b #$04
    tsb.b screen_effects
    bra .L13
.L3:
    cmp.b #$01
    bne .L4
    lda.b #$01
    sta.w flicker_step
    bra .L13
.L4:
    cmp.b #$02
    bne .L5
    lda.b #$E0
    sta.b screen_shake
    bra .L13
.L5:
    cmp.b #$03
    bne .L6
    lda.b #$60
    sta.b screen_shake
    bra .L13
.L6:
    cmp.b #$04
    bne .L7
    stz.b screen_shake
    bra .L13
.L7:
    cmp.b #$05
    bne .L8
    lda.b #$20
    bra .L9
.L8:
    cmp.b #$06
    bne .L10
    lda.b #$60
.L9:
    pha
    jsl low(ScreenColoursKeep)
    pla
    sta.b colour_shift_mode
    rep #$20
    ldy.b #$02
    lda.b [event_pointer],y
    sta.w colour_shift_end
    stz.w colour_shift_now
    lda.b event_pointer
    clc
    adc.w #$0004
    sta.b event_pointer
    rts
.L10:
    cmp.b #$07
    bne .L12
    lda.b colour_shift_mode
    beq .L13
    ora.b #$80
    sta.b colour_shift_mode
.L11:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    rts
.L12:
    cmp.b #$08
    bne .L13
    lda.b #$08
    tsb.b screen_effects
    lda.b #$86
    sta.b event_state
    bra .L11
.L13:
    rep #$20
    inc.b event_pointer
    inc.b event_pointer
    brl EventRun

; @routine C1:EFB8 EventOrderBackColour
; WHAT IT DOES: Event order $33: sets colour 0, which is seen where nothing is drawn.
; HOW: The word behind the order goes into the first place of the palettes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EFB8, $C1EFB8)
EventOrderBackColour:
    rep #$10
    ldy.w #$0002
    lda.b [event_pointer],y
    xba
    ldy.b event_pointer
    iny
    iny
    iny
    sty.b event_pointer
    lda.b scratch_f
    rep #$20
    sta.w screen_palettes
    brl EventRun

; @routine C1:F0EC EventOrderSound
; WHAT IT DOES: Event order $40: an order for the sound program.
; HOW: The four bytes behind it are handed on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F0EC, $C1F0EC)
EventOrderSound:
    lda.b scratch_f
    sta.w sound_order
    ldy.b #$02
    lda.b [event_pointer],y
    sta.w sound_order+1
    rep #$20
    ldy.b #$03
    lda.b [event_pointer],y
    sta.w sound_order+2
    lda.b event_pointer
    clc
    adc.w #$0005
    sta.b event_pointer
    jsl SoundOrderDoor
    rts

; @routine C1:F10E EventOrderMapPiece
; WHAT IT DOES: Event order $41: puts one piece into the map.
; HOW: Two bytes of the order go to $0000 and $0001. The word behind them has a number of two times
; seven bits, high part first, and one bit more, which is the top bit of its second byte; put together
; without the gap, that bit on top, it goes to $0012. The far routine is entered with the carry clear.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F10E, $C1F10E)
EventOrderMapPiece:
    lda.b scratch_f
    sta.b scratch_a
    ldy.b #$02
    lda.b [event_pointer],y
    sta.b scratch_b
    iny
    rep #$20
    lda.b [event_pointer],y
    sta.b scratch_c
    lda.b event_pointer
    clc
    adc.w #$0005
    sta.b event_pointer
    lda.b scratch_c
    sep #$20
    xba
    asl a
    rep #$20
    and.w #$7FFF
    bcc .L1
    ora.w #$8000
.L1:
    lsr a
    sta.b work_c
    clc
    jsl low(MapPiecesRefreshFar)
    rts

; @routine C1:F27A EventOrderText
; WHAT IT DOES: Everything from $50 on in an event is text: hands it to the text reader.
; HOW: Gives the reader the pointer and the top two bits of $B8, starts it with $48, and sets the state
; that waits for its end.
; WAITS: no; the wait is a state of the event.
; Entry: nothing. Exit: nothing.
    %at($C1F27A, $C1F27A)
EventOrderText:
    lda.b event_pointer
    sta.w text_pointer
    lda.b event_pointer+1
    sta.w text_pointer+1
    lda.b event_pointer+2
    sta.w text_pointer+2
    lda.b map_header_marks
    asl a
    rol a
    rol a
    and.b #$03
    sta.w text_mode
    lda.b #$01
    sta.b event_text_runs
    lda.b #$81
    sta.b event_state
    rts

; @routine C1:F29C ScreenWindowColoursFar
; WHAT IT DOES: Puts the colours of the text window in place and clears bit 4 of $E2.
; HOW: A far door to the routine that follows.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F29C, $C1F29C)
ScreenWindowColoursFar:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.b #$10
    trb.b screen_effects
    jsr.w ScreenWindowColours
    plb
    rtl

; @routine C1:F2AC ScreenWindowColours
; WHAT IT DOES: Keeps the first seven colours behind colour 0 and copies 40 bytes from C1:F3C9.
; HOW: The seven words from $0602 go to $DE02; the bytes go to $05D0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F2AC, $C1F2AC)
ScreenWindowColours:
    rep #$20
    lda.w screen_palettes+2
    sta.w map_colours+2
    lda.w screen_palettes+4
    sta.w map_colours+4
    lda.w screen_palettes+6
    sta.w map_colours+6
    lda.w screen_palettes+8
    sta.w map_colours+8
    lda.w screen_palettes+10
    sta.w map_colours+10
    lda.w screen_palettes+12
    sta.w map_colours+12
    lda.w screen_palettes+14
    sta.w map_colours+14
    phb
    rep #$30
    ldx.w #$F3C9
    ldy.w #$05D0
    lda.w #$0027
    mvn $7E,$01
    plb
    rts
