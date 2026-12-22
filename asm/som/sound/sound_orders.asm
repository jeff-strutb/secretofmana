; The game's orders to the sound program: the doors of the sound bank and the plain commands.

; @routine C3:0000 SoundStartDoor
; WHAT IT DOES: Door to the loading of the sound program at the start of the game.
; HOW: A jump, so that the caller's address does not depend on what follows.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C30000, $C30000)
SoundStartDoor:
    jmp.w SoundStart

; @routine C3:0004 SoundOrderDoor
; WHAT IT DOES: Door for every order to the sound program: the game puts four bytes at $1E00 and comes here.
; HOW: A jump.
; WAITS: as the order does.
; Entry: the order at $1E00. Exit: nothing.
    %at($C30004, $C30004)
SoundOrderDoor:
    jmp.w SoundOrder

; @routine C3:0160 SoundOrder
; WHAT IT DOES: Hands the order at $1E00 to the sound program.
; HOW: Saves the caller's registers and widths, goes to data bank 0 and the direct page $1E00, and runs on
; into SoundTakeOrder. The three saved registers are its parameters. They are only put back for the caller,
; so the C gives zeros.
; WAITS: as the order does.
; Entry: the order at $1E00. Exit: nothing.
    %at($C30160, $C30160)
SoundOrder:
    phb
    phd
    php
    rep #$20
    rep #$10
    pha
    phx
    phy
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$1E00
    phx
    pld

; @routine C3:0175 SoundTakeOrder
; WHAT IT DOES: Takes the order at $1E00 and sends it the way its number asks for.
; HOW: The number is taken out, so that an order is carried out once. 0 is no order, 1 starts a song, $70 to
; $7F are short for one of sixteen ready made orders; all others go to the sound program as they stand.
; WAITS: as the order does.
; Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
    %at($C30175, $C30175)
SoundTakeOrder:
    sep #$20
    lda.b sound_order
    stz.b sound_order
    beq SoundOrderEnd
    bmi .L1
    cmp.b #$01
    beq SoundPlaySong
    cmp.b #$70
    bcs .L2
.L1:
    jmp.w SoundSendCommand
.L2:
    jmp.w SoundReadyOrder

; @routine C3:018D SoundOrderEnd
; WHAT IT DOES: The common end of every way through the sound code.
; HOW: Puts back the registers, widths, direct page and data bank saved at the door, and returns to the game.
; Nothing of that is left in the C.
; WAITS: no.
; Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
    %at($C3018D, $C3018D)
SoundOrderEnd:
    rep #$20
    rep #$10
    ply
    plx
    pla
    plp
    pld
    plb
    rtl

; @routine C3:059F SoundSendCommand
; WHAT IT DOES: Sends an order that needs nothing more than its four bytes: an effect, a fade, a stop.
; HOW: The parameters go to ports 3, 2 and 1, then the command to port 0, once the port no longer shows the
; same command from before. When all sound ($F0) or the music ($F1) is stopped, the song is noted as the one
; before and none as playing. The program answers with the command, and port 0 is cleared.
; WAITS: for the sound program to be done with an equal command, and to answer this one.
; Entry: command, the order's first byte; the rest at $1E01; s1, s2, s3, the first caller's Y, X and A.
; Exit: nothing.
    %at($C3059F, $C3059F)
SoundSendCommand:
    sep #$20
    xba
    lda.b sound_order+3
    sta.w APUIO3
    lda.b sound_order+2
    sta.w APUIO2
    lda.b sound_order+1
    sta.w APUIO1
    xba
.L1:
    cmp.w APUIO0
    beq .L1
    sta.w APUIO0
    cmp.b #$F0
    bcc .L3
    cmp.b #$F2
    bcs .L3
    xba
    lda.b song_now
    bmi .L2
    sta.b song_before
    ldx.b song_now_echo
    stx.b song_before_how
.L2:
    lda.b #$FF
    sta.b song_now
    xba
.L3:
    cmp.w APUIO0
    bne .L3
    lda.b #$00
    sta.w APUIO0
    jmp.w SoundOrderEnd

; @routine C3:05F3 SoundReadyOrder
; WHAT IT DOES: Carries out the orders $70 to $7F: each stands for a whole order from a table.
; HOW: The number's lower half picks four bytes, which are put at $1E00 as if the game had written them, and
; taken from there. In the ROM they start the songs 0 to 15.
; WAITS: as the order does.
; Entry: order, $70 to $7F; s1, s2, s3, the first caller's Y, X and A. Exit: nothing.
    %at($C305F3, $C305F3)
SoundReadyOrder:
    rep #$20
    and.w #$000F
    asl a
    asl a
    tax
    lda.l sound_ready_orders+2,x
    sta.b sound_order+2
    lda.l sound_ready_orders,x
    sta.b sound_order
    jmp.w SoundTakeOrder
