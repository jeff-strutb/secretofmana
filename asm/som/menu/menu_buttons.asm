; What the buttons do on each menu screen.

; @routine C0:2B06 MenuButtons
; WHAT IT DOES: Goes through the twelve buttons of the pad and does what each held one
; is for on this screen, then keeps the pads to compare with next time.
; HOW: The buttons are numbered at $A209 in the pad's own order: A, X, L, R, then B, Y,
; Select, Start, up, down, left, right. If none is held at the end, the screen's routine
; for that case runs. All three pads' six bytes are kept.
; WAITS: as the button's routine does.
; Entry: Y of the main loop. Exit: Y as the routines leave it.
    %at($C02B06, $C02EA2)
MenuButtons:
    jsr.w MenuPadOffset
    phx
    stz.w menu_button
    lda.b #$80
    and.b pads_held,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$40
    and.b pads_held,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$20
    and.b pads_held,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$10
    and.b pads_held,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$80
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$40
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$20
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$10
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$08
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$04
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$02
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    lda.b #$01
    and.b pads_held+1,x
    jsr.w MenuButtonDo
    inc.w menu_button
    jsr.w MenuNoButton
    plx
    lda.b #$06
    ldx.w #$0000
.L1:
    xba
    lda.b pads_held,x
    sta.w menu_pads_held_before,x
    inx
    xba
    dec a
    bne .L1
    rts

; @routine C0:2B9A MenuButtonDo
; WHAT IT DOES: Runs a held button's routine for this screen.
; HOW: The table has eleven entries, one a screen, for each button.
; WAITS: as the button's routine does.
; Entry: Y of the main loop; whether the button is up. Exit: Y as the routine leaves it.
    %at($C02B9A, $C02F36)
MenuButtonDo:
    phx
    beq .L1
    jsr.w MenuButtonTablePlace
    jsr.w (MenuButtonTable,x)
.L1:
    plx
    rts

; @routine C0:2BA5 MenuNoButton
; WHAT IT DOES: Runs the screen's routine for a pad with nothing held.
; HOW: A table with an entry a screen.
; WAITS: as that routine does.
; Entry: X the pad's offset, Y of the main loop. Exit: Y as the routine leaves it.
    %at($C02BA5, $C02F41)
MenuNoButton:
    phx
    lda.b pads_held,x
    ora.b pads_held+1,x
    bne .L1
    lda.b #$00
    xba
    lda.l menu_screen
    asl a
    tax
    jsr.w (MenuNoButtonTable,x)
.L1:
    plx
    rts

; @routine C0:2BBA MenuColorMix
; WHAT IT DOES: Window edit: makes one part of the color weaker with left, stronger with right.
; HOW: The parts are three bytes. Only right marks the color as changed.
; WAITS: as the sound program's door does.
; Entry: Y the part, 0 to 2. Exit: Y as the last step leaves it.
    %at($C02BBA, $C02F56)
MenuColorMix:
    jsr.w MenuPadOffset
    phx
    lda.b pads_held+1,x
    and.b #$02
    beq .L1
    jsl MenuColorPartDown
.L1:
    plx
    lda.b pads_held+1,x
    and.b #$01
    beq .L2
    jsl MenuColorPartUp
    lda.b #$80
    tsb.w menu_state
.L2:
    rts

; @routine C0:2BD9 MenuReadPads
; WHAT IT DOES: Reads the pads.
; HOW: Waits for the hardware to finish, then uses the game's own pad routine, which
; works with 8-bit indexes.
; WAITS: for the pads' automatic reading to end.
; Entry: Y's low byte. Exit: Y as the pad routine leaves it.
    %at($C02BD9, $C02F75)
MenuReadPads:
    lda.l HVBJOY
    and.b #$01
    bne MenuReadPads
    sep #$10
    jsl low(MenuReadPadsDoor)
    rep #$10
    rts

; @routine C0:2BEA MenuWindowEditA
; WHAT IT DOES: A held on the window edit screen: the first part of the color is mixed.
; HOW: Names the part to the shared routine.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the mixing leaves it.
    %at($C02BEA, $C02F86)
MenuWindowEditA:
    ldy.w #$0000
    bra MenuWindowEditPart

; @routine C0:2BEF MenuWindowEditX
; WHAT IT DOES: X held on the window edit screen: the third part of the color is mixed.
; HOW: Names the part to the shared routine.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the mixing leaves it.
    %at($C02BEF, $C02F8B)
MenuWindowEditX:
    ldy.w #$0002
    bra MenuWindowEditPart

; @routine C0:2BF4 MenuWindowEditY
; WHAT IT DOES: Y held on the window edit screen: the second part of the color is mixed.
; HOW: Names the part to the shared routine.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the mixing leaves it.
    %at($C02BF4, $C02F90)
MenuWindowEditY:
    ldy.w #$0001

; @routine C0:2BF7 MenuWindowEditPart
; WHAT IT DOES: Mixes one part of the color; the end the three buttons share.
; HOW: A call.
; WAITS: as the sound program's door does.
; Entry: Y the part. Exit: Y as the mixing leaves it.
    %at($C02BF7, $C02F93)
MenuWindowEditPart:
    jsr.w MenuColorMix
    rts

; @routine C0:2BFB MenuWindowEditSet
; WHAT IT DOES: B or Start on the window edit screen: closes it.
; HOW: Acts once a press. The pads' settings are put back in place on the way out.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02BFB, $C02F97)
MenuWindowEditSet:
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L1
    jsl MenuKeepSetups
    lda.b #$01
    tsb.w menu_flags
.L1:
    rts

; @routine C0:2C0F MenuWindowEditCancel
; WHAT IT DOES: Select on the window edit screen: takes the old pattern and colors back.
; HOW: Acts once a press. If a color had been made stronger the screen stays open and
; shows the old ones, with a sound; otherwise it closes.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02C0F, $C02FAB)
MenuWindowEditCancel:
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L2
    jsl MenuRestoreWindowSettings
    lda.b #$80
    bit.w menu_state
    beq .L1
    jsr.w MenuSoundCancel
    jsl MenuRedrawWindowSample
    lda.b #$80
    trb.w menu_state
    bra .L2
.L1:
    lda.b #$01
    tsb.w menu_flags
    jsl MenuKeepSetups
.L2:
    rts

; @routine C0:2C3C MenuWindowPatternNext
; WHAT IT DOES: Up on the window edit screen: the next of the eight window patterns.
; HOW: Not while A, X or Y is held. The sample is drawn again.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02C3C, $C02FD8)
MenuWindowPatternNext:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    bit.b #$C0
    bne .L1
    lda.b pads_held+1,x
    bit.b #$40
    bne .L1
    lda.w window_skin
    inc a
    and.b #$07
    sta.w window_skin
    jsl MenuRedrawWindowSample
.L1:
    rts

; @routine C0:2C59 MenuWindowPatternBack
; WHAT IT DOES: Down on the window edit screen: the pattern before.
; HOW: Not while A, X or Y is held. The sample is drawn again.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02C59, $C02FF5)
MenuWindowPatternBack:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    bit.b #$C0
    bne .L1
    lda.b pads_held+1,x
    bit.b #$40
    bne .L1
    lda.w window_skin
    dec a
    and.b #$07
    sta.w window_skin
    jsl MenuRedrawWindowSample
.L1:
    rts

; @routine C0:2C76 MenuWindowColorsBack
; WHAT IT DOES: Left on the window edit screen: the pattern's color choice before.
; HOW: Each pattern has a choice of its own, 0 to 7. Not while A, X or Y is held.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02C76, $C03012)
MenuWindowColorsBack:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    bit.b #$C0
    bne .L1
    lda.b pads_held+1,x
    bit.b #$40
    bne .L1
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.w skin_backgrounds,x
    dec a
    and.b #$07
    sta.w skin_backgrounds,x
    jsl MenuRedrawWindowSample
.L1:
    rts

; @routine C0:2C9A MenuWindowColorsNext
; WHAT IT DOES: Right on the window edit screen: the pattern's next color choice.
; HOW: Each pattern has a choice of its own, 0 to 7. Not while A, X or Y is held.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02C9A, $C03036)
MenuWindowColorsNext:
    jsr.w MenuPadOffset
    lda.b pads_held,x
    bit.b #$C0
    bne .L1
    lda.b pads_held+1,x
    bit.b #$40
    bne .L1
    lda.b #$00
    xba
    lda.w window_skin
    tax
    lda.w skin_backgrounds,x
    inc a
    and.b #$07
    sta.w skin_backgrounds,x
    jsl MenuRedrawWindowSample
.L1:
    rts

; @routine C0:2CBE MenuFileCursorUp
; WHAT IT DOES: Up on the game select and file screens, or Select on the first: the
; cursor goes one choice up, from the first to the last.
; HOW: Acts once a press and not with B, Y, Select or Start held, which rules Select
; itself out. On the game select screen it stays put when no file has been saved. The
; old choice is darkened and the new one lit.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02CBE, $C0305A)
MenuFileCursorUp:
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq MenuFileCursorNothing
    and.b #$F0
    bne MenuFileCursorNothing
    lda.l menu_screen
    cmp.b #$00
    bne .L1
    lda.l save_bad_copies
    inc a
    beq MenuFileCursorNothing
.L1:
    jsl MenuUnmarkChoice
    lda.w menu_choice
    dec a
    cmp.b #$FF
    bne .L2
    lda.w menu_choice_count
    dec a
.L2:
    sta.w menu_choice
    jsl MenuMarkChoice

; @routine C0:2CF2 MenuFileCursorNothing
; WHAT IT DOES: Nothing; the return the two cursor routines around it share.
; HOW: An empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02CF2, $C0308E)
MenuFileCursorNothing:
    rts

; @routine C0:2CF3 MenuFileCursorDown
; WHAT IT DOES: Down on the game select and file screens: the cursor goes one choice
; down, from the last to the first.
; HOW: As MenuFileCursorUp.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02CF3, $C0308F)
MenuFileCursorDown:
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L3
    and.b #$F0
    bne MenuFileCursorNothing
    lda.l menu_screen
    cmp.b #$00
    bne .L1
    lda.l save_bad_copies
    inc a
    beq .L3
.L1:
    jsl MenuUnmarkChoice
    lda.w menu_choice
    inc a
    cmp.w menu_choice_count
    bne .L2
    lda.b #$00
.L2:
    sta.w menu_choice
    jsl MenuMarkChoice
.L3:
    rts

; @routine C0:2D27 MenuGameSelectTake
; WHAT IT DOES: B or Start on the game select screen: takes the choice, new game or file.
; HOW: Acts once a press, of the first pad only. Makes the sound and leaves the rest to
; the routine that knows the two.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02D27, $C030C3)
MenuGameSelectTake:
    lda.b pads_held+1
    cmp.w menu_pads_held_before+1
    beq .L1
    jsr.w MenuSoundConfirm
    jsl SaveStartNewGame
.L1:
    rts

; @routine C0:2D36 MenuSkillsToMagic
; WHAT IT DOES: R on the weapon skill screen: goes over to the magic skills.
; HOW: The hero, character 0, has none. Each screen's cursor is kept and put back.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
    %at($C02D36, $C030D2)
MenuSkillsToMagic:
    lda.l bank0(menu_character)
    beq .L1
    lda.b #$08
    sta.w menu_next_screen
    lda.w menu_choice
    sta.w weapon_skill_cursor
    lda.w magic_skill_cursor
    sta.w menu_choice
    bra MenuSkillsSwitch
.L1:
    rts

; @routine C0:2D50 MenuSkillsToWeapons
; WHAT IT DOES: L on the magic skill screen: goes over to the weapon skills.
; HOW: Each screen's cursor is kept and put back.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the sound routine leaves it.
    %at($C02D50, $C030EC)
MenuSkillsToWeapons:
    lda.b #$09
    sta.w menu_next_screen
    lda.w menu_choice
    sta.w magic_skill_cursor
    lda.w weapon_skill_cursor
    sta.w menu_choice

; @routine C0:2D61 MenuSkillsSwitch
; WHAT IT DOES: Leaves one skill screen for the other; the end both ways share.
; HOW: Makes the sound, lets the grid go and leaves the screen.
; WAITS: as the sound program's door does.
; Entry: nothing. Exit: Y as the sound routine leaves it.
    %at($C02D61, $C030FD)
MenuSkillsSwitch:
    jsr.w MenuSoundConfirm
    lda.b #$40
    trb.w menu_flags
    lda.b #$01
    tsb.w menu_flags
    rts

; @routine C0:2D6F MenuSkillsTake
; WHAT IT DOES: B or Start on a skill screen: the first press lights the grid's cursor,
; the ones after it show the chosen skill's data.
; HOW: Acts once a press. For the first one the screen's number is 6 for a moment, which
; keeps the lighting routine from making its own sound.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02D6F, $C0310B)
MenuSkillsTake:
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L2
    lda.b #$08
    bit.w menu_state
    bne .L1
    tsb.w menu_state
    lda.b #$40
    and.w menu_flags
    bne .L2
    lda.w menu_screen
    pha
    lda.b #$06
    sta.w menu_screen
    jsl MenuMarkChoice
    pla
    jsr.w MenuSoundConfirm
    sta.w menu_screen
    lda.b #$40
    tsb.w menu_flags
    bra .L2
.L1:
    jsr.w MenuSoundConfirm
    jsl MenuShowSkillData
.L2:
    rts

; @routine C0:2DAD MenuSkillsUp
; WHAT IT DOES: Up on a skill screen: the cursor goes one row up in the grid of two columns.
; HOW: Only once the grid is lit, and once a press. From the top it goes to the bottom of
; the other column.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02DAD, $C03149)
MenuSkillsUp:
    lda.w menu_flags
    bit.b #$40
    beq .L4
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L4
    jsl MenuUnmarkChoice
    lda.w menu_choice
    beq .L2
    cmp.b #$01
    beq .L1
    dec a
    dec a
    bra .L3
.L1:
    lda.w menu_choice_count
    dec a
    dec a
    bra .L3
.L2:
    lda.w menu_choice_count
    dec a
.L3:
    sta.w menu_choice
    jsl MenuMarkChoice
.L4:
    rts

; @routine C0:2DE2 MenuSkillsDown
; WHAT IT DOES: Down on a skill screen: the cursor goes one row down in the grid.
; HOW: As MenuSkillsUp, with the grid's eight places as fixed numbers.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02DE2, $C0317E)
MenuSkillsDown:
    lda.w menu_flags
    bit.b #$40
    beq .L4
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq MenuSkillsNothing
    jsl MenuUnmarkChoice
    lda.w menu_choice
    cmp.b #$06
    beq .L1
    cmp.b #$07
    beq .L2
    inc a
    inc a
    bra .L3
.L1:
    lda.b #$01
    bra .L3
.L2:
    lda.b #$00
.L3:
    sta.w menu_choice
    jsl MenuMarkChoice
.L4:
    rts

; @routine C0:2E14 MenuSkillsLeft
; WHAT IT DOES: Left on a skill screen: the cursor goes to the place before, from the
; first to the last.
; HOW: Only once the grid is lit, and once a press.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02E14, $C031B0)
MenuSkillsLeft:
    lda.w menu_flags
    bit.b #$40
    beq MenuSkillsNothing
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq MenuSkillsNothing
    jsl MenuUnmarkChoice
    lda.w menu_choice
    dec a
    cmp.b #$FF
    bne .L1
    lda.w menu_choice_count
    dec a
.L1:
    sta.w menu_choice
    jsl MenuMarkChoice

; @routine C0:2E3C MenuSkillsNothing
; WHAT IT DOES: Nothing; the return two of the cursor routines share.
; HOW: An empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02E3C, $C031D8)
MenuSkillsNothing:
    rts

; @routine C0:2E3D MenuSkillsRight
; WHAT IT DOES: Right on a skill screen: the cursor goes to the next place, from the
; last to the first.
; HOW: Only once the grid is lit, and once a press.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the last step leaves it.
    %at($C02E3D, $C031D9)
MenuSkillsRight:
    lda.w menu_flags
    bit.b #$40
    beq .L2
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    cmp.w menu_pads_held_before+1,x
    beq .L2
    jsl MenuUnmarkChoice
    lda.w menu_choice
    inc a
    cmp.w menu_choice_count
    bne .L1
    lda.b #$00
.L1:
    sta.w menu_choice
    jsl MenuMarkChoice
.L2:
    rts

; @routine C0:2E65 SaveFileTake
; WHAT IT DOES: B or Start on the screen for saving: goes on to show the chosen file.
; HOW: Acts once a press. Screen 10 is the next.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
    %at($C02E65, $C03201)
SaveFileTake:
    jsr.w MenuPadSameAsBefore
    beq .L1
    lda.b #$0A
    sta.w menu_next_screen
    lda.b #$01
    tsb.w menu_flags
    lda.b #$20
    trb.w menu_state
    jsr.w MenuSoundConfirm
.L1:
    rts

; @routine C0:2E7D SaveFileWrite
; WHAT IT DOES: B or Start on the screen that shows the file: saves the game in it.
; HOW: Waits until B has been let go since the last screen. The file's number is kept
; in the last byte of the cartridge RAM, for the cursor to start on.
; WAITS: as the sound program's door does.
; Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
    %at($C02E7D, $C03219)
SaveFileWrite:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    bit.b #$80
    bne .L1
    jsl SaveWriteSlot
    lda.w menu_choice
    sta.l saved_last_file
    lda.b #$01
    tsb.w menu_flags
    lda.b #$20
    trb.w menu_state
    lda.b #$02
    jsr.w MenuSound
.L1:
    rts

; The jump table of MenuButtonDo.
    %at($C03297, $C0365E)
MenuButtonTable:
if !JP
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuWindowEditA)
    dw lo16(MenuControllerHoldA)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuWindowEditX)
    dw lo16(MenuControllerHoldX)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuControllerShoulder)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsToWeapons)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuControllerShoulder)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsToMagic)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuGameSelectTake)
    dw lo16(SaveFileTake)
    dw lo16(SaveLoadFileTake)
    dw lo16(MenuNameAddLetter)
    dw lo16(MenuActionGridTake)
    dw lo16(MenuWindowEditSet)
    dw lo16(MenuControllerHoldB)
    dw lo16(MenuStatusNextMember)
    dw lo16(MenuSkillsTake)
    dw lo16(MenuSkillsTake)
    dw lo16(SaveFileWrite)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuLoadFileCancel)
    dw lo16(MenuNameY)
    dw lo16(MenuActionGridCancel)
    dw lo16(MenuWindowEditY)
    dw lo16(MenuControllerHoldY)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(SaveConfirmCancel)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuLoadFileCancel)
    dw lo16(MenuNameSelect)
    dw lo16(MenuActionGridCancel)
    dw lo16(MenuWindowEditCancel)
    dw lo16(MenuControllerCancel)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(SaveConfirmCancel)
    dw lo16(MenuGameSelectTake)
    dw lo16(SaveFileTake)
    dw lo16(SaveLoadFileTake)
    dw lo16(MenuNameDone)
    dw lo16(MenuActionGridTake)
    dw lo16(MenuWindowEditSet)
    dw lo16(MenuControllerSet)
    dw lo16(MenuStatusNextMember)
    dw lo16(MenuSkillsTake)
    dw lo16(MenuSkillsTake)
    dw lo16(SaveFileWrite)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuNameLeftOrUp)
    dw lo16(MenuActionGridUp)
    dw lo16(MenuWindowPatternNext)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsUp)
    dw lo16(MenuSkillsUp)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuNameDown)
    dw lo16(MenuActionGridDown)
    dw lo16(MenuWindowPatternBack)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsDown)
    dw lo16(MenuSkillsDown)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuNameLeft)
    dw lo16(MenuActionGridLeft)
    dw lo16(MenuWindowColorsBack)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsLeft)
    dw lo16(MenuSkillsLeft)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuNameRight)
    dw lo16(MenuActionGridRight)
    dw lo16(MenuWindowColorsNext)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsRight)
    dw lo16(MenuSkillsRight)
    dw lo16(MenuButtonNothing)
else
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuWindowEditA)
    dw lo16(MenuControllerHoldA)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuWindowEditX)
    dw lo16(MenuControllerHoldX)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuControllerShoulder)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsToWeapons)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuControllerShoulder)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsToMagic)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuGameSelectTake)
    dw lo16(SaveFileTake)
    dw lo16(SaveLoadFileTake)
    dw lo16(MenuNameAddLetter)
    dw lo16(MenuActionGridTake)
    dw lo16(MenuWindowEditSet)
    dw lo16(MenuControllerHoldB)
    dw lo16(MenuStatusNextMember)
    dw lo16(MenuSkillsTake)
    dw lo16(MenuSkillsTake)
    dw lo16(SaveFileWrite)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuLoadFileCancel)
    dw lo16(MenuNameY)
    dw lo16(MenuActionGridCancel)
    dw lo16(MenuWindowEditY)
    dw lo16(MenuControllerHoldY)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(SaveConfirmCancel)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuLoadFileCancel)
    dw lo16(MenuNameSelect)
    dw lo16(MenuActionGridCancel)
    dw lo16(MenuWindowEditCancel)
    dw lo16(MenuControllerCancel)
    dw lo16(MenuPlainLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(MenuSkillsLeave)
    dw lo16(SaveConfirmCancel)
    dw lo16(MenuGameSelectTake)
    dw lo16(SaveFileTake)
    dw lo16(SaveLoadFileTake)
    dw lo16(MenuNameDone)
    dw lo16(MenuActionGridTake)
    dw lo16(MenuWindowEditSet)
    dw lo16(MenuControllerSet)
    dw lo16(MenuStatusNextMember)
    dw lo16(MenuSkillsTake)
    dw lo16(MenuSkillsTake)
    dw lo16(SaveFileWrite)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuFileCursorUp)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuActionGridUp)
    dw lo16(MenuWindowPatternNext)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsUp)
    dw lo16(MenuSkillsUp)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuFileCursorDown)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuActionGridDown)
    dw lo16(MenuWindowPatternBack)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsDown)
    dw lo16(MenuSkillsDown)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuNameLeftOrUp)
    dw lo16(MenuActionGridLeft)
    dw lo16(MenuWindowColorsBack)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsLeft)
    dw lo16(MenuSkillsLeft)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuNameRight)
    dw lo16(MenuActionGridRight)
    dw lo16(MenuWindowColorsNext)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuSkillsRight)
    dw lo16(MenuSkillsRight)
    dw lo16(MenuButtonNothing)
endif

; The jump table of MenuNoButton.
    %at($C0339F, $C03766)
MenuNoButtonTable:
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuNameNoButton)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuControllerRelease)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
    dw lo16(MenuButtonNothing)
