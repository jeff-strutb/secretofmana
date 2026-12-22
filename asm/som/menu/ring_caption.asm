; The line of text at a ring: the name of the chosen entry, and the text engine that writes it.

; @routine D0:D397 RingCaptionFrame
; WHAT IT DOES: Every frame: writes the caption of the chosen entry when it is wanted, and lets the text
; engine go on while it has something to write.
; HOW: The caption is put together at $19D0: the window cleared, then a name and what belongs to it. With
; bit 4 of $1803 none is written. The engine keeps Y for itself or hands it back; X and Y are saved here,
; so a 0 stands for it. The other width does the same.
; WAITS: no.
; Entry: only the high byte of the word means anything. Exit: the same.
    %at($D0D397, $D0D397)
RingCaptionFrame:
    phx
    phy
    php
    sep #$20
    lda.b #$04
    bit.w ring_flags
    beq .L1
    trb.w ring_flags
    lda.w ring_pick_flags
    bit.b #$10
    bne .L1
    rep #$30
    lda.w #$527F
    sta.w ring_caption
    lda.w #$0055
    sta.w ring_caption+2
    stz.w ring_caption+4
    jsl RingEntryNumber
    sep #$20
    sta.w ring_caption+3
    jsr.w RingCaptionName
    jsr.w RingCaptionNumbers
    rep #$30
    ldx.w #$19D0
    lda.w #$0000
    jsr.w RingStartText
    bra .L2
.L1:
    sep #$20
    lda.b #$01
    bit.w text_status
    beq .L3
.L2:
    sep #$20
    stz.w text_caller
    jsl TextDoorMessageFrame
.L3:
    plp
    ply
    plx
    rtl

; @routine D0:D3F0 RingCaptionName
; WHAT IT DOES: Puts the name of the chosen entry into the caption: which list it is in, and its number.
; HOW: The code goes to $19D2, the number to $19D3, where the entry's number stands at the start. While a
; target is picked it is the target's name. For a ring the two bytes at D0:D564 are the kind's first place
; in the bags and its first name; $1859 keeps their address. An empty place is the bin's name in the
; character's own menu and ends the text in a shop. An enemy whose number is $EA goes by the name of
; number $56.
; WAITS: no.
; Entry: the entry's number at $19D3. Exit: nothing.
    %at($D0D3F0, $D0D3F0)
RingCaptionName:
    sep #$20
    lda.w ring_pick_flags
    bit.b #$20
    beq .L5
    rep #$30
    ldx.w ring_scratch
    lda.b at_pointer,x
    cmp.w #$FFFF
    bne .L1
    lda.w #$9C55
    sta.w ring_caption+2
    rts
.L1:
    cmp.w #$E600
    bcs .L2
    ldx.w #$0057
    stx.w ring_caption+2
    xba
    lsr a
    and.w #$0003
    bra .L4
.L2:
    ldx.w #$0054
    stx.w ring_caption+2
    tax
    lda.l actor_kind,x
    and.w #$00FF
    cmp.w #$00EA
    bne .L3
    lda.w #$5654
    sta.w ring_caption+2
    stz.w ring_caption+4
    rts
.L3:
    lda.l actor_kind,x
.L4:
    jmp.w .L15
.L5:
    sep #$20
    lda.w ring_menu_kind
    dec a
    bne .L8
    rep #$30
    lda.w ring_caption+3
    and.w #$00FF
    clc
    adc.w ring_goods
    tax
    lda.l ring_data_bank,x
    sep #$20
    cmp.b #$BA
    bcs .L6
    clc
    adc.b #$CD
    bra .L7
.L6:
    sec
    sbc.b #$32
.L7:
    jmp.w .L15
.L8:
    rep #$30
    lda.w ring_kind
    and.w #$00FF
    asl a
    clc
    adc.w #$D564
    tax
    sep #$20
    stx.w ring_caption_kind
    lda.w ring_kind
    dec a
    beq .L16
    dec a
    beq .L14
    dec a
    bne .L9
    jmp.w .L20
.L9:
    lda.l object_kinds,x
    sep #$30
    clc
    adc.w ring_caption+3
    ldx.w ring_kind
    beq .L10
    sec
    sbc.w ring_caption+3
    jsr.w RingEntryPlace
.L10:
    tax
    lda.l names_and_pack,x
    cmp.b #$FE
    bcc .L12
    cmp.b #$FF
    bne .L11
    lda.w ring_menu_kind
    beq .L11
    stz.w ring_caption+2
    rts
.L11:
    lda.b #$9B
    bra .L15
.L12:
    and.b #$3F
    ldy.w ring_kind
    bne .L13
    and.b #$1F
.L13:
    sep #$20
    sta.w ring_caption+3
.L14:
    rep #$10
    ldx.w ring_caption_kind
    lda.l object_kinds+1,x
    clc
    adc.w ring_caption+3
.L15:
    sta.w ring_caption+3
    rep #$30
    rts
.L16:
    rep #$20
    lda.w #$0056
    sta.w ring_caption+2
    lda.w ring_pick_flags
    and.w #$0080
    bne .L19
    lda.w ring_character
    and.w #$0001
    beq .L17
    jsl RingGirlElement
    bra .L18
.L17:
    jsl RingSpriteElement
.L18:
    txa
    sep #$20
    clc
    adc.b #$2A
    bra .L15
.L19:
    rep #$20
    jsl RingChosenSpell
    bra .L15
.L20:
    lda.l object_kinds,x
    sep #$30
    tax
    ldy.w ring_caption+3
.L21:
    lda.l names_and_pack,x
    inx
    cmp.b #$FF
    beq .L21
    dey
    bpl .L21
    and.b #$3F
    dex
    jsl RingThingNumber
    bra .L13

; @routine D0:D530 RingEntryPlace
; WHAT IT DOES: Gives the place in the bags of the chosen entry of an armor ring.
; HOW: The place on the ring and how far it was turned at the start, going round at the number of entries.
; The last entry is the bin, which was added after the turning: where the sum comes back to the start of
; the turn, it is the bin. When selling there is no bin.
; WAITS: no.
; Entry: the kind's first place. Exit: the entry's place.
    %at($D0D530, $D0D530)
RingEntryPlace:
    sep #$30
    pha
    lda.w ring_menu_kind
    cmp.b #$02
    bne .L1
    jsl RingEntryNumber
    bra .L3
.L1:
    lda.w ring_entry
    clc
    adc.w ring_turned
    tax
    inc a
    cmp.w ring_count
    bcc .L2
    sec
    sbc.w ring_count
    tax
    cmp.w ring_turned
    bne .L2
    ldx.w ring_count
    dex
.L2:
    txa
.L3:
    clc
    adc.b 1,s
    sta.b 1,s
    pla
    rts

; @routine D0:D572 RingWaitText
; WHAT IT DOES: Lets a text that is running go on for a frame before the ring's window opens.
; HOW: Waits a frame, then looks again.
; WAITS: for the vertical blank.
; Entry: only the high byte of the word means anything. Exit: nothing.
    %at($D0D572, $D0D572)
RingWaitText:
    jsl RingWaitFrameFar

; @routine D0:D576 RingOpenWindow
; WHAT IT DOES: Opens the text window for a ring menu.
; HOW: A character's menu waits until a text that is running has ended. If the window is open already, bit
; 0 of $1803 notes that it is to stay so; else the text that opens it runs. The value of Y that the text
; engine takes is only handed through and used by nobody here, so a 0 stands for it.
; WAITS: until the texts have ended.
; Entry: only the high byte of the word means anything. Exit: nothing.
    %at($D0D576, $D0D576)
RingOpenWindow:
    sep #$20
    lda.w ring_menu_kind
    bne .L1
    lda.w text_status
    bit.b #$01
    bne RingWaitText
    lda.w text_send_wanted
    bit.b #$20
    beq .L1
    lda.b #$01
    tsb.w ring_pick_flags
    bra RingTextReturn
.L1:
    rep #$30
    ldx.w #$D5D1
    bra RingRunText

; @routine D0:D599 ShopRingWriteMoney
; WHAT IT DOES: Writes the party's money anew in the money window.
; HOW: Runs the text of that one code.
; WAITS: until the text has ended.
; Entry: a value that may be handed through. Exit: as RingWaitTextEnd.
    %at($D0D599, $D0D599)
ShopRingWriteMoney:
    rep #$30
    ldx.w #$D5D5
    bra RingRunText

; @routine D0:D5A0 RingCloseWindow
; WHAT IT DOES: Closes the text window when a ring menu ends, unless it was open before.
; HOW: Waits a frame and runs the text that closes it.
; WAITS: until the text has ended.
; Entry: only the high byte of the word means anything; a value that is handed back when nothing is done.
; Exit: that, or what the text left.
    %at($D0D5A0, $D0D5A0)
RingCloseWindow:
    sep #$20
    lda.b #$01
    bit.w ring_pick_flags
    bne RingTextReturn
    rep #$30
    jsl RingWaitFrameFar
    ldx.w #$D5D3

; @routine D0:D5B2 RingRunText
; WHAT IT DOES: Runs a text that lies in this bank.
; HOW: Adds the bank, $D0.
; WAITS: until the text has ended.
; Entry: the text's address, a value that may be handed through. Exit: as RingWaitTextEnd.
    %at($D0D5B2, $D0D5B2)
RingRunText:
    lda.w #$00D0

; @routine D0:D5B5 RingRunTextOf
; WHAT IT DOES: Runs a text of any bank to its end.
; HOW: Starts it, does its first frame at once, and waits for the end. Waiting keeps Y as the first frame
; left it.
; WAITS: until the text has ended.
; Entry: the text's bank and address, a value that may be handed through. Exit: only the high byte of the
; word means anything; what the first frame left.
    %at($D0D5B5, $D0D5B5)
RingRunTextOf:
    jsr.w RingStartText
    sep #$20
    stz.w text_caller
    jsl TextDoorMessageFrame

; @routine D0:D5C1 RingWaitTextEnd
; WHAT IT DOES: Waits until the text that is running has ended.
; HOW: A frame at a time; the frame's end lets the text go on.
; WAITS: until the text has ended, one frame at least.
; Entry: only the high byte of the word means anything. Exit: the same. Y is left as it was.
    %at($D0D5C1, $D0D5C1)
RingWaitTextEnd:
    jsl RingWaitFrameFar
    sep #$20
    lda.b #$01
    bit.w text_status
    bne RingWaitTextEnd

; @routine D0:D5CE RingTextReturn
; WHAT IT DOES: Nothing.
; HOW: The return that the routines for texts share.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0D5CE, $D0D5CE)
RingTextReturn:
    rep #$20
    rtl

; @routine D0:D5D7 RingStartText
; WHAT IT DOES: Gives the text engine a new text.
; HOW: One that is still running is broken off first.
; WAITS: no.
; Entry: the text's bank and address. Exit: nothing.
    %at($D0D5D7, $D0D5D7)
RingStartText:
    rep #$10
    sep #$20
    pha
    phx
    lda.b #$01
    bit.w text_status
    beq .L1
    jsl TextDoorReset
.L1:
    plx
    pla
    sta.w text_bank
    stx.w text_pointer
    rep #$20
    rts
