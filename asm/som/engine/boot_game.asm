; Going into the game: from the title, from the menus, and with nothing on the screen.

; @routine C0:8000 MenuReadPadsDoor
; WHAT IT DOES: Reads the pads for the menus, which run from other banks.
; HOW: A far door to the routine that reads them.
; WAITS: as reading the pads does.
; Entry: y only handed on. Exit: a and y as from reading the pads.
    %at($C08000, $C08000)
MenuReadPadsDoor:
    jsr.w ScreenReadPadsFar
    rtl

; @routine C0:8004 BootRestartFar
; WHAT IT DOES: Starts the game again from the beginning.
; HOW: A door for code in other banks: makes sure of the native mode and 8-bit
; registers and goes to the program's start.
; WAITS: no.
; Entry: nothing. Exit: does not return.
    %at($C08004, $C08004)
BootRestartFar:
    clc
    xce
    sep #$30
    jml SpriteDoorRestartFirst

; @routine C0:800C BootEnterGame
; WHAT IT DOES: Begins to play, in a new game or a loaded one, on a given map.
; HOW: The stack starts afresh and the screen registers and the engine's places on the
; direct page are cleared. The map is entered by the event code $0800 plus
; its number; $A0 at $E0 is the way the heroes come in.
; WAITS: as the main loop of the map does.
; Entry: a the number of the way into the map. Exit: does not return.
    %at($C0800C, $C0800C)
BootEnterGame:
    rep #$30
    ldx.w #$01FF
    txs
    pha
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    jsl low(ScreenResetRegisters)
    jsl low(FlightFirstValues)
    rep #$30
    pla
    ora.w #$0800
    jsl low(EventStartFar)
    sep #$20
    stz.b leave_state
    lda.b #$A0
    sta.b leave_way_and_facing
    jmp.w MapRun

; @routine C0:87C4 ScreenSwitchOff
; WHAT IT DOES: Makes the screen dark and stops interrupts, line effects and windows.
; HOW: Only the reading of the pads stays on. The window for the sprites is
; switched off twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C087C4, $C087C4)
ScreenSwitchOff:
    sep #$30
    lda.b #$8F
    sta.w INIDISP
    lda.b #$01
    sta.w NMITIMEN
    stz.w HDMAEN
    stz.w W12SEL
    stz.w W34SEL
    stz.w WOBJSEL
    stz.w WOBJSEL
    rts

; @routine C0:87E0 FlightReadPads
; WHAT IT DOES: Reads the pads while flying, and lets the player who leads the party
; steer, whichever pad he has.
; HOW: The new presses of the three pads are at $CC, $CD and $CE. Those of the
; leading player are kept at $CC and are put back to his own place before
; the pads are read, so that nothing not yet taken is lost. Afterwards his
; new presses and the buttons he holds go to the first player's places.
; WAITS: as reading the pads does.
; Entry: nothing. Exit: nothing.
    %at($C087E0, $C087E0)
FlightReadPads:
    sep #$20
    rep #$10
    ldx.b led_hero
    lda.l object_player,x
    bit.b #$02
    bne .L1
    bit.b #$04
    beq .L2
    lda.b pads_pressed
    sta.b pads_pressed+2
    bra .L2
.L1:
    lda.b pads_pressed
    sta.b pads_pressed+1
.L2:
    jsr.w ScreenReadPads
    sep #$20
    rep #$10
    ldx.b led_hero
    lda.l object_player,x
    bit.b #$02
    bne .L4
    bit.b #$04
    beq .L3
    lda.b pads_pressed+2
    sta.b pads_pressed
    lda.b pads_held+4
    sta.b pads_held
    lda.b pads_held+5
    sta.b pads_held+1
.L3:
    rts
.L4:
    lda.b pads_pressed+1
    sta.b pads_pressed
    lda.b pads_held+2
    sta.b pads_held
    lda.b pads_held+3
    sta.b pads_held+1
    rts
