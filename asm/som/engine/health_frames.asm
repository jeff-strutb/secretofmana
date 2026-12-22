; The frames of the status line at the foot of the screen, one for each hero in play.

; @routine C1:E0D7 ScreenHealthRebuildFar
; WHAT IT DOES: Door for other banks to building the status line while the screen is off.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: a from the last call.
    %at($C1E0D7, $C1E0D7)
ScreenHealthRebuildFar:
    jsr.w ScreenHealthRebuild
    rtl

; @routine C1:E0DB ScreenHealthRebuildShown
; WHAT IT DOES: Builds the status line anew while the screen is shown.
; HOW: The gauges are reset. In one vertical blank the line is emptied and the frames are drawn, in the
; next one come the hit points and the icons.
; WAITS: for two vertical blanks.
; Entry: nothing. Exit: nothing.
    %at($C1E0DB, $C1E0DB)
ScreenHealthRebuildShown:
    jsr.w ScreenHealthResetGauges
    sep #$20
    phb
    lda.b #$00
    pha
    plb
    jsr.w ScreenAwaitBlank
    jsr.w ScreenHealthClearLine
    jsr.w ScreenHealthDrawFrames
    jsr.w ScreenAwaitBlank
    jsr.w ScreenHealthWrite
    jsr.w ScreenIconsSend
    plb
    rts

; @routine C1:E0F9 ScreenAwaitBlank
; WHAT IT DOES: Waits for the next vertical blank.
; HOW: Sets bit 1 of $EC and waits until the interrupt has cleared it.
; WAITS: for the vertical blank.
; Entry: nothing. Exit: v bit 6 of $EC, as the last look at it leaves it.
    %at($C1E0F9, $C1E0F9)
ScreenAwaitBlank:
    sep #$20
    lda.b #$02
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    rts

; @routine C1:E104 ScreenHealthRebuild
; WHAT IT DOES: Builds the status line anew while the screen is off.
; HOW: Resets the gauges, empties the line, draws the frames, the hit points and the icons, one straight
; after the other.
; WAITS: no.
; Entry: nothing. Exit: a from the last call.
    %at($C1E104, $C1E104)
ScreenHealthRebuild:
    jsr.w ScreenHealthResetGauges
    jsr.w ScreenHealthClearLine
    jsr.w ScreenHealthDrawFrames
    jsr.w ScreenHealthWrite
    jmp.w ScreenIconsSend

; @routine C1:E113 ScreenHealthDrawFrames
; WHAT IT DOES: Draws the frames of the status line for the heroes in play, in the middle of the line.
; HOW: Before the game has begun ($CF00 is 0) there is none. A frame is ten columns wide, so the first one
; starts five columns more to the left for each hero more. Where a hero's hit points go is kept in $0A55
; and on, 16 bytes a hero, before any frame is drawn.
; WAITS: no; it writes to video memory, so the screen is off or in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C1E113, $C1E113)
ScreenHealthDrawFrames:
    sep #$20
    lda.l event_flags
    bne .L1
    rts
.L1:
    rep #$10
    lda.l object_state
    bmi .L2
    bne .L5
.L2:
    lda.l girl_state
    bmi .L3
    bne .L8
.L3:
    lda.l sprite_child_state
    bmi .L4
    bne .L11
.L4:
    rts
.L5:
    lda.l girl_state
    bmi .L6
    bne .L7
.L6:
    lda.l sprite_child_state
    bmi .L9
    bne .L14
    beq .L9
.L7:
    lda.l sprite_child_state
    bmi .L13
    beq .L13
    brl .L16
.L8:
    lda.l sprite_child_state
    bmi .L10
    bne .L15
    beq .L10
.L9:
    lda.b #$4D
    sta.w status_line_place
    lda.l object_player
    ldy.w #$0024
    bra .L12
.L10:
    lda.b #$4D
    sta.w recharge_tiles+21
    lda.l girl_player
    ldy.w #$0028
    bra .L12
.L11:
    lda.b #$4D
    sta.w recharge_tiles+37
    lda.l sprite_child_player
    ldy.w #$002C
.L12:
    ldx.w #$5B2B
    brl ScreenHealthDrawFrame
.L13:
    lda.b #$48
    sta.w status_line_place
    lda.b #$52
    sta.w recharge_tiles+21
    lda.l object_player
    ldx.w #$5B26
    ldy.w #$0024
    jsr.w ScreenHealthDrawFrame
    lda.l girl_player
    ldx.w #$5B30
    ldy.w #$0028
    bra ScreenHealthDrawFrame
.L14:
    lda.b #$48
    sta.w status_line_place
    lda.b #$52
    sta.w recharge_tiles+37
    lda.l object_player
    ldx.w #$5B26
    ldy.w #$0024
    jsr.w ScreenHealthDrawFrame
    lda.l sprite_child_player
    ldx.w #$5B30
    ldy.w #$002C
    bra ScreenHealthDrawFrame
.L15:
    lda.b #$48
    sta.w recharge_tiles+21
    lda.b #$52
    sta.w recharge_tiles+37
    lda.l girl_player
    ldx.w #$5B26
    ldy.w #$0028
    jsr.w ScreenHealthDrawFrame
    lda.l sprite_child_player
    ldx.w #$5B30
    ldy.w #$002C
    bra ScreenHealthDrawFrame
.L16:
    lda.b #$43
    sta.w status_line_place
    lda.b #$4D
    sta.w recharge_tiles+21
    lda.b #$57
    sta.w recharge_tiles+37
    lda.l object_player
    ldx.w #$5B21
    ldy.w #$0024
    jsr.w ScreenHealthDrawFrame
    lda.l girl_player
    ldx.w #$5B2B
    ldy.w #$0028
    jsr.w ScreenHealthDrawFrame
    lda.l sprite_child_player
    ldx.w #$5B35
    ldy.w #$002C

; @routine C1:E228 ScreenHealthDrawFrame
; WHAT IT DOES: Draws the frame of one hero in the status line, with the number of the player who leads him.
; HOW: Three lines of ten tiles from D2:7E30. The second tile of the upper line is the mark: $16 without a
; player, else $21 to $23. Then five tiles of the middle line, the hit points, get the hero's colours; the
; colours are the same for all while bit 6 or 7 of $B8 is set.
; WAITS: no; it writes to video memory, so the screen is off or in the vertical blank.
; Entry: a the player's bit, x the frame's address in video memory, y the high byte of the tiles for the
; hit points. Exit: nothing.
    %at($C1E228, $C1E228)
ScreenHealthDrawFrame:
    pha
    stx.b scratch_a
    stx.w VMADDL
    lda.b #$80
    sta.w VMAIN
    rep #$20
    ldx.w #$0000
.L1:
    lda.l status_frame_tiles,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$0014
    bcc .L1
    lda.b scratch_a
    clc
    adc.w #$0020
    sta.w VMADDL
.L2:
    lda.l status_frame_tiles,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$0028
    bcc .L2
    lda.b scratch_a
    clc
    adc.w #$0040
    sta.w VMADDL
.L3:
    lda.l status_frame_tiles,x
    sta.w VMDATAL
    inx
    inx
    cpx.w #$003C
    bcc .L3
    sep #$20
    ldx.b scratch_a
    inx
    stx.w VMADDL
    pla
    beq .L6
    lsr a
    bcs .L4
    lsr a
    bcs .L5
    lda.b #$23
    bra .L7
.L4:
    lda.b #$21
    bra .L7
.L5:
    lda.b #$22
    bra .L7
.L6:
    lda.b #$16
.L7:
    sta.w VMDATAL
    rep #$20
    lda.b scratch_a
    clc
    adc.w #$0024
    sta.w VMADDL
    tya
    sep #$20
    bit.b map_header_marks
    bmi .L8
    bvc .L9
.L8:
    lda.b #$24
.L9:
    sta.w VMDATAH
    sta.w VMDATAH
    sta.w VMDATAH
    sta.w VMDATAH
    sta.w VMDATAH
    rts
