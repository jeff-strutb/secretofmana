; The menus that take the whole screen: the loop they all run in.

; @routine C0:1D97 MenuRun
; WHAT IT DOES: Runs a menu that takes the whole screen, from the picture it replaces to
; the end: shops, names, saving and the like.
; HOW: The door the caller chose gives the first screen. Each screen is set up by a
; routine of its own, then shown; each frame its changes go to the video RAM,
; and each fourth frame the pad is read. A screen leaves with the number of the
; next one, or $FF for the end. Then the caller's interrupt vector and what
; else was changed are put back. Behind a flag nothing sets, a call into data
; at $C7D000 is left out here.
; WAITS: for the end of the vertical blank and the start of the next, each frame.
; Entry: A the door, X kept for the screens at menu_member. Exit: nothing.
    %at($C01D97, $C020F6)
MenuRun:
    php
    phb
    phd
    sep #$20
    rep #$10
    phx
    pha
    ldy.w #$0000
    phy
    pld
    lda.l bank0(menu_character)
    sta.l menu_character_kept
    jsr.w MenuFadeOut
    jsr.w MenuFindMember
    jsl TextResetSteps
if !JP == 0
    pla
    pha
    jsr.w MenuStartFor
else
    jsr.w MenuStart
endif
    pla
    rep #$20
    and.w #$00FF
    sep #$20
    tax
    lda.l menu_first_screens,x
    ply
.L1:
    sta.l menu_screen
    sty.w menu_member
    pha
    jsr.w MenuFadeOut
    lda.b #$10
    trb.w menu_state
    jsr.w MenuBeginScreen
    lda.b #$00
    xba
    pla
    asl a
    tax
    jsr.w (MenuOpenScreenTable,x)
    lda.b #$81
    sta.l NMITIMEN
    jsr.w MenuFadeIn
.L2:
    lda.l HVBJOY
    and.b #$80
    bne .L2
.L3:
    lda.l HVBJOY
    and.b #$80
    beq .L3
    jsr.w MenuSendChanges
    jsr.w MenuIdleCount
    jsr.w MenuCursorBlink
    lda.w menu_pad_wait
    inc a
    sta.w menu_pad_wait
    cmp.b #$04
    bne .L4
    stz.w menu_pad_wait
    jsr.w MenuReadPads
    jsr.w MenuButtons
.L4:
    lda.w menu_flags
    and.b #$01
    beq .L2
    lda.w menu_next_screen
    cmp.b #$FF
    beq .L5
    sta.w menu_screen
    jmp.w .L1
.L5:
    jsr.w MenuFadeOut
    lda.w menu_screen
    cmp.b #$0A
    beq .L6
    cmp.b #$03
    beq .L6
    lda.b #$01
    jsr.w MenuSound
.L6:
    lda.b #$80
    tsb.w menu_flags
    jsr.w MenuClearBuffers
    jsr.w MenuSendTileMap
    lda.b #$80
    trb.w menu_flags
    lda.b #$01
    sta.l NMITIMEN
    rep #$20
    lda.w nmi_jump_kept+2
    sta.l bank0(vertical_blank_jump)+2
    lda.w nmi_jump_kept
    sta.l bank0(vertical_blank_jump)
    sep #$20
    lda.b #$01
    sta.l bank0(text_mode)
    lda.b #$00
    sta.l window_kind
    sta.l bank0(text_status)
    sta.l bank0(text_state)
    lda.w menu_character_kept
    sta.l bank0(menu_character)
    lda.l leftover_call_flag
    beq .L7
    jsl leftover_call_target
.L7:
    pld
    plb
    plp
    rtl

; @routine C0:1E94 MenuSendChanges
; WHAT IT DOES: Sends what a menu changed to the video RAM.
; HOW: With the request for tiles set, those of the screen, for screen 5 in its own way;
; with that for the colour, the map and the one colour that blinks, number 30.
; WAITS: no.
; Entry: Y is handed on. Exit: Y.
    %at($C01E94, $C021F1)
MenuSendChanges:
    lda.b #$02
    bit.w menu_flags
    beq .L2
    lda.w menu_screen
    cmp.b #$05
    bne .L1
    jsr.w MenuSendGaugeTiles
    jsr.w MenuSendEditedRows
    bra .L2
.L1:
    jsr.w MenuSendTileMap
.L2:
    lda.b #$04
    bit.w menu_flags
    beq .L3
    jsr.w MenuSendSprites
    lda.b #$1E
    sta.l CGADD
    lda.w menu_blink_colour
    sta.l CGDATA
    lda.w menu_blink_colour+1
    sta.l CGDATA
.L3:
    lda.b #$06
    trb.w menu_flags
    rts

; The jump table of MenuRun.
    %at($C02A7A, $C02E16)
MenuOpenScreenTable:
    dw lo16(MenuOpenGameSelect)
    dw lo16(MenuOpenSaveFile)
    dw lo16(MenuOpenLoadFile)
    dw lo16(MenuOpenNameEntry)
    dw lo16(MenuOpenActionGrid)
    dw lo16(MenuOpenWindowEdit)
    dw lo16(MenuOpenControllerEdit)
    dw lo16(MenuOpenStatus)
    dw lo16(MenuOpenMagicSkill)
    dw lo16(MenuOpenWeaponSkill)
    dw lo16(MenuOpenSaveConfirm)
