; The screen mode of a map, and the heroes' shift in the opening scene.

; @routine C1:FD37 PartyShiftLeft
; WHAT IT DOES: Puts all three heroes 1024 dots further left, for the opening scene.
; HOW: The first hero's place is lowered and given to the other two as well.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FD37, $C1FD37)
PartyShiftLeft:
    rep #$20
    lda.l object_x
    sec
    sbc.w #$0400
    sta.l object_x
    sta.l girl_x
    sta.l sprite_child_x
    rtl

; @routine C1:FD4E MapSetScreenModeFar
; WHAT IT DOES: Door for other banks to the setting of the map's screen mode.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FD4E, $C1FD4E)
MapSetScreenModeFar:
    jsr.w MapSetScreenMode
    rtl

; @routine C1:FD52 MapSetScreenMode
; WHAT IT DOES: Sets the screen mode, and where the layers' maps and tiles lie in video memory.
; HOW: Mode 1 with the third layer in front. The two layers of the map lie at $5000 and $3800, the third
; at $5800, or at $5C00 while bit 0 of $E8 is set, for the logo. A map whose byte at $B8 has all of its
; top five bits set is shown in mode 7, with the matrix at rest. There interrupts are also allowed,
; which no other path does.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1FD52, $C1FD52)
MapSetScreenMode:
    sep #$30
    lda.b #$09
    sta.b map_screen_mode
    sta.w BGMODE
    lda.b #$51
    sta.w BG1SC
    lda.b #$39
    sta.w BG2SC
    lda.b map_arrival_kind
    lsr a
    lda.b #$58
    bcc .L1
    lda.b #$5C
.L1:
    sta.w BG3SC
    stz.w BG4SC
    lda.b #$00
    and.b #$F0
    sta.b scratch_c
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b scratch_c
    sta.w BG12NBA
    lda.b #$40
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w BG34NBA
    lda.b map_header_marks
    and.b #$F8
    cmp.b #$F8
    beq .L2
    rts
.L2:
    lda.b #$07
    sta.b map_screen_mode
    sta.w BGMODE
    lda.b #$01
    stz.w M7A
    sta.w M7A
    stz.w M7B
    stz.w M7B
    stz.w M7C
    stz.w M7C
    stz.w M7D
    sta.w M7D
    cli
    rts
