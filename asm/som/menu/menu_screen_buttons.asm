; What the buttons do on the menu's file, status, skill and action grid screens.

; @routine C0:2EA2 SaveConfirmCancel
; WHAT IT DOES: Y or Select on the screen that asks before a file is saved over: back to the list of files.
; HOW: On a fresh press the next screen is 1, the file the cursor was on is remembered in the
; cartridge, the leave flag is set and the cancel sound plays.
; WAITS: no.
; Entry: Y, handed through. Exit: Y, the sound's if it played.
    %at($C02EA2, $C0323E)
SaveConfirmCancel:
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.b #$01
    sta.w menu_next_screen
    lda.w menu_choice
    sta.l saved_last_file
    lda.b #$01
    tsb.w menu_flags
    jsr.w MenuSoundCancel
.L1:
    rts

; @routine C0:2EBC SaveLoadFileTake
; WHAT IT DOES: B or Start on the screen for loading a file: goes on with the chosen file.
; HOW: On a fresh press the file is loaded. If it had no good copy a new game is begun instead, as if
; the first choice of the game select screen had been taken; else the screen is left. The mark for a
; file without a good copy is taken away in any case, pressed or not.
; WAITS: as loading does.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02EBC, $C03258)
SaveLoadFileTake:
    jsr.w MenuPadSameAsBefore
    beq .L2
    jsl SaveLoadSlot
    lda.w menu_state
    bit.b #$04
    beq .L1
    stz.w menu_choice
    jsl SaveStartNewGame
    bra .L2
.L1:
    lda.b #$01
    tsb.w menu_flags
.L2:
    lda.b #$04
    trb.w menu_state
    rts

; @routine C0:2EE0 MenuStatusNextMember
; WHAT IT DOES: B or Start on the status screen: shows the next character of the party.
; HOW: On a fresh press it tries the two characters after the one shown, round from the third to the
; first, and takes the first that is in the party. Then the status screen is opened anew for him. With
; nobody else there nothing happens.
; WAITS: no.
; Entry: nothing. Exit: nothing; Y is kept.
    %at($C02EE0, $C0327C)
MenuStatusNextMember:
    phy
    jsr.w MenuPadSameAsBefore
    beq .L2
    lda.l bank0(menu_character)
    jsl MenuNextMember
    tay
    jsl MenuIsMemberThere
    beq .L1
    tya
    jsl MenuNextMember
    tay
    jsl MenuIsMemberThere
    bne .L2
.L1:
    tya
    sta.l bank0(menu_character)
    lda.b #$07
    sta.w menu_next_screen
    jsr.w MenuSoundConfirm
    lda.b #$01
    tsb.w menu_flags
.L2:
    ply
    rts

; @routine C0:2F15 MenuActionGridTake
; WHAT IT DOES: B or Start on the action grid: first settles the place on the grid, then the charge.
; HOW: The first press shows the cursor steadily and turns to the charge gauge (bit $20 of the menu
; state). The second stores both settings with the character and leaves the screen.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02F15, $C032B1)
MenuActionGridTake:
    jsr.w MenuPadSameAsBefore
    beq .L2
    lda.w menu_state
    bit.b #$20
    bne .L1
    jsr.w MenuSoundConfirm
    jsr.w MenuCursorShow
    jsl MenuShowChargeHelp
    lda.b #$20
    tsb.w menu_state
    bra .L2
.L1:
    jsl MenuStoreActionGrid
    lda.b #$01
    tsb.w menu_flags
    lda.b #$20
    trb.w menu_state
.L2:
    rts

; @routine C0:2F41 MenuActionGridUp
; WHAT IT DOES: Up on the action grid: one square up, or one charge level back.
; HOW: On the grid a square up is four less; from the top row the cursor goes to the bottom of the
; column to the left, and from the first square to the last. While the charge is being chosen the
; level goes down by one, from the first to the last.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02F41, $C032DD)
MenuActionGridUp:
    jsr.w MenuPadSameAsBefore
    beq .L5
    jsr.w MenuSoundCursor
    lda.w menu_state
    bit.b #$20
    bne .L3
    lda.w number_digits
    beq .L1
    sec
    sbc.b #$04
    bcs .L2
.L1:
    dec a
.L2:
    and.b #$0F
    sta.w number_digits
    jsl MenuShowMember
    lda.b #$04
    tsb.w menu_flags
    bra .L5
.L3:
    lda.w menu_choice
    dec a
    cmp.b #$FF
    bne .L4
    lda.w menu_choice_count
    dec a
.L4:
    sta.w menu_choice
    jsl MenuPlaceChargeCursor
    jsl NameEntryPlaceFrame
.L5:
    rts

; @routine C0:2F83 MenuActionGridDown
; WHAT IT DOES: Down on the action grid: one square down, or one charge level on.
; HOW: The mirror image of the way up: four more, from the bottom row to the top of the column to the
; right, from the last square to the first; the charge level goes up by one, from the last to the first.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02F83, $C0331F)
MenuActionGridDown:
    jsr.w MenuPadSameAsBefore
    beq .L5
    jsr.w MenuSoundCursor
    lda.w menu_state
    bit.b #$20
    bne .L3
    lda.w number_digits
    cmp.b #$0F
    beq .L1
    clc
    adc.b #$04
    cmp.b #$10
    bcc .L2
.L1:
    inc a
.L2:
    and.b #$0F
    sta.w number_digits
    jsl MenuShowMember
    lda.b #$04
    tsb.w menu_flags
    bra .L5
.L3:
    lda.w menu_choice
    inc a
    cmp.w menu_choice_count
    bne .L4
    lda.b #$00
.L4:
    sta.w menu_choice
    jsl MenuPlaceChargeCursor
    jsl NameEntryPlaceFrame
.L5:
    rts

; @routine C0:2FC8 MenuActionGridLeft
; WHAT IT DOES: Left on the action grid: one square back, from the first to the last.
; HOW: Only on a fresh press and only while the place on the grid is being chosen.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02FC8, $C03364)
MenuActionGridLeft:
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.w menu_state
    bit.b #$20
    bne .L1
    lda.w number_digits
    dec a
    and.b #$0F
    sta.w number_digits
    jsl MenuShowMember
    lda.b #$04
    tsb.w menu_flags
    jsr.w MenuSoundCursor
.L1:
    rts

; @routine C0:2FEA MenuActionGridRight
; WHAT IT DOES: Right on the action grid: one square on, from the last to the first.
; HOW: Only on a fresh press and only while the place on the grid is being chosen.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the last routine leaves it.
    %at($C02FEA, $C03386)
MenuActionGridRight:
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.w menu_state
    bit.b #$20
    bne .L1
    lda.w number_digits
    inc a
    and.b #$0F
    sta.w number_digits
    jsl MenuShowMember
    lda.b #$04
    tsb.w menu_flags
    jsr.w MenuSoundCursor
.L1:
    rts

; @routine C0:3043 MenuActionGridCancel
; WHAT IT DOES: Y or Select on the action grid: back from the charge to the grid, or off the screen.
; HOW: While the charge is being chosen the cursor is shown, the mode bit taken away, the cancel sound
; played and the gauge drawn as not chosen; else it is the plain way out. The press need not be fresh
; for the first of the two.
; WAITS: no.
; Entry: Y, handed through. Exit: Y, the sound's if it played.
    %at($C03043, $C033DF)
MenuActionGridCancel:
    lda.b #$20
    bit.w menu_state
    beq MenuPlainLeave
    pha
    jsr.w MenuCursorShow
    pla
    trb.w menu_state
    jsr.w MenuSoundCancel
    jsl MenuShowGridHelp
    rts

; @routine C0:305A MenuPlainLeave
; WHAT IT DOES: Y or Select on the save file and status screens, and the way out for others: leaves the
; screen.
; HOW: On a fresh press sets the leave flag and takes away the mark that a charge was being chosen.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0305A, $C033F6)
MenuPlainLeave:
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.b #$01
    tsb.w menu_flags
    lda.b #$20
    trb.w menu_state
.L1:
    rts

; @routine C0:306A MenuLoadFileCancel
; WHAT IT DOES: Y or Select on the screen for loading a file: back to the choice of a new or a saved game.
; HOW: Names screen 0 as the next one, plays the cancel sound and sets the leave flag; the press need
; not be fresh.
; WAITS: no.
; Entry: nothing. Exit: the sound's Y.
    %at($C0306A, $C03406)
MenuLoadFileCancel:
    lda.b #$00
    sta.w menu_next_screen
    jsr.w MenuSoundCancel
    lda.b #$01
    tsb.w menu_flags
    rts

; @routine C0:317E MenuSkillsLeave
; WHAT IT DOES: Y or Select on the two skill screens: leaves them.
; HOW: Takes away the two marks of the lit grid of skills and sets the leave flag.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0317E, $C0351A)
MenuSkillsLeave:
    lda.b #$40
    trb.w menu_flags
    lda.b #$08
    trb.w menu_state
    lda.b #$01
    tsb.w menu_flags
    rts

; @routine C0:325A MenuPadSameAsBefore
; WHAT IT DOES: Says whether B, Y, Select, Start and the directions are as they were at the last look.
; HOW: Compares that half of the menu's pad with the copy kept from the last look.
; WAITS: no.
; Entry: nothing. Exit: true if nothing changed.
    %at($C0325A, $C03621)
MenuPadSameAsBefore:
    lda.b #$00
    xba
    lda.l bank0(menu_pad)
    asl a
    tax
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    rts

; @routine C0:3269 MenuPadOffset
; WHAT IT DOES: Gives the offset of the pad that opened the menu.
; HOW: Two bytes a pad.
; WAITS: no.
; Entry: nothing. Exit: the offset, 0, 2 or 4.
    %at($C03269, $C03630)
MenuPadOffset:
    pha
    lda.b #$00
    xba
    lda.l bank0(menu_pad)
    asl a
    tax
    pla
    rts

; @routine C0:3275 MenuButtonTablePlace
; WHAT IT DOES: Finds the routine for the button being looked at on the open screen.
; HOW: The table has a row for each button and eleven screens in a row, two bytes each. The button's
; number is taken times eight and added three times more, then the screen. The carry of each sum goes into
; the next one, which with the table's few buttons is always 0.
; WAITS: no.
; Entry: nothing. Exit: the byte offset in the table.
    %at($C03275, $C0363C)
MenuButtonTablePlace:
    lda.b #$00
    xba
    lda.w menu_button
    sta.w menu_scratch
    asl a
    asl a
    asl a
    clc
    adc.w menu_scratch
    adc.w menu_scratch
    adc.w menu_scratch
    adc.l menu_screen
    rep #$20
    asl a
    tax
    sep #$20
    rts

; @routine C0:3296 MenuButtonNothing
; WHAT IT DOES: The table entry for a button that does nothing on a screen.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03296, $C0365D)
MenuButtonNothing:
    rts
