; The flight: the map of the world, unpacked row by row and brought to the ground picture.

; @routine C0:983A FlightMapFetch
; WHAT IT DOES: Makes the row and the column of the ground ready that the flight has
; come in reach of.
; HOW: The row first, as the column is taken from the rows already unpacked.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0983A, $C0983A)
FlightMapFetch:
    jsr.w FlightMapFetchRow
    jmp.w FlightMapFetchColumn

; @routine C0:9840 FlightMapSend
; WHAT IT DOES: Sends the new column and row of the ground to video memory.
; HOW: Only when bit 7 of $EC says that it is the flight that runs.
; WAITS: no; it runs in the vertical blank.
; Entry: a only handed back. Exit: a as the last of the two left it.
    %at($C09840, $C09840)
FlightMapSend:
    sep #$20
    bit.b blank_wanted
    bpl .L1
    jsr.w FlightMapSendColumn
    jmp.w FlightMapSendRow
.L1:
    rts

; @routine C0:984D FlightMapSendColumn
; WHAT IT DOES: Sends a column of 128 fields to the ground picture, if one is ready.
; HOW: The bytes lie at $0B80; only the low bytes of video memory are written, a
; step of 128 words apart.
; WAITS: no.
; Entry: a only handed back. Exit: a as given if there was nothing to do, else $80.
    %at($C0984D, $C0984D)
FlightMapSendColumn:
    sep #$10
    rep #$20
    ldx.b map_columns_wanted
    bmi .L1
    rts
.L1:
    ldx.b #$00
    stx.b map_columns_wanted
    ldx.b #$03
    stx.w VMAIN
    lda.w #$1800
    sta.w DMAP7
    ldx.b #$00
    stx.w A1B7
    lda.w #$0B80
    sta.w A1T7L
    lda.b map_column_to
    sta.w VMADDL
    lda.w #$0080
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C0:9881 FlightMapSendRow
; WHAT IT DOES: Sends a row of 128 fields to the ground picture, if one is ready.
; HOW: The row starts somewhere inside the picture's row and wraps at its end, so
; it goes in two pieces. The second one goes on where the first ended, unless
; that is the end of the unpacked row of 512, where it starts at its beginning.
; WAITS: no.
; Entry: a only handed back. Exit: a as given if there was nothing to do, $80 if
; the row went in one piece, else the low byte of the place it was sent from.
    %at($C09881, $C09881)
FlightMapSendRow:
    sep #$10
    rep #$20
    ldx.b map_rows_wanted
    bmi .L1
    rts
.L1:
    ldx.b #$00
    stx.b map_rows_wanted
    ldx.b #$00
    stx.w VMAIN
    lda.w #$1800
    sta.w DMAP7
    ldx.b #$7F
    stx.w A1B7
    lda.b row_from_or_logo_column_to
    sta.w A1T7L
    lda.b map_row_to
    sta.w VMADDL
    and.w #$007F
    eor.w #$007F
    inc a
    sta.w DAS7L
    ldx.b #$80
    stx.w MDMAEN
    cmp.w #$0080
    bne .L2
    rts
.L2:
    eor.w #$007F
    inc a
    sta.w DAS7L
    lda.b map_row_to
    and.w #$3F80
    sta.w VMADDL
    lda.b row_from_or_logo_column_to
    and.w #$01FF
    cmp.w #$0180
    bcc .L3
    lda.b row_from_or_logo_column_to
    and.w #$FE00
    sta.w A1T7L
.L3:
    ldx.b #$80
    stx.w MDMAEN
    rts

; @routine C0:98E4 FlightMapFetchRow
; WHAT IT DOES: Unpacks the row of the world that comes into the ground picture.
; HOW: The row lies 63 fields after the middle or 64 before it, by the mark at $2E.
; It is unpacked to $7F:0000, where 128 rows of 512 fields have room. $74 is
; then where the 128 fields to send start and $76 where they go; the mark is
; set to ready.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C098E4, $C098E4)
FlightMapFetchRow:
    sep #$10
    rep #$20
    ldx.b map_rows_wanted
    bne .L2
.L1:
    rts
.L2:
    bmi .L1
    cpx.b #$01
    bne .L4
    lda.b world_y
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$003F
.L3:
    pha
    jsr.w MapWorldUnpackRow
    rep #$20
    pla
    xba
    asl a
    and.w #$FE00
    sta.b row_from_or_logo_column_to
    lda.b world_x
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #$0040
    and.w #$01FF
    ora.b row_from_or_logo_column_to
    sta.b row_from_or_logo_column_to
    and.w #$007F
    sta.b map_row_to
    lda.b row_from_or_logo_column_to
    lsr a
    lsr a
    and.w #$3F80
    ora.b map_row_to
    sta.b map_row_to
    sep #$10
    ldx.b #$FF
    stx.b map_rows_wanted
    rts
.L4:
    lda.b world_y
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #$0040
    bra .L3

; @routine C0:993C FlightMapFetchColumn
; WHAT IT DOES: Collects the column of the world that comes into the ground picture.
; HOW: The column lies 63 fields after the middle or 64 before it, by the mark at
; $2F. Its 128 fields are picked from the unpacked rows at $7F:0000, 512 apart, into
; $0B80; $78 is where they go. The mark is set to ready.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0993C, $C0993C)
FlightMapFetchColumn:
    rep #$20
    sep #$10
    ldx.b map_columns_wanted
    bne .L2
.L1:
    rts
.L2:
    bmi .L1
    cpx.b #$01
    bne .L3
    lda.b world_x
    lsr a
    lsr a
    lsr a
    clc
    adc.w #$003F
    bra .L4
.L3:
    lda.b world_x
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #$0040
.L4:
    and.w #$01FF
    sta.b scratch_a
    and.w #$007F
    sta.b map_column_to
    sep #$30
    lda.b #$7F
    sta.b scratch_c
    ldx.b #$00
.L5:
    lda.b [scratch_a]
    sta.w flight_column_fields,x
    lda.b scratch_b
    clc
    adc.b #$02
    sta.b scratch_b
    inx
    bpl .L5
    ldx.b #$FF
    stx.b map_columns_wanted
    rts

; @routine C0:9985 MapWorldCopyUnpacker
; WHAT IT DOES: Copies the loop that unpacks a row of the world to work RAM at $0B00.
; HOW: The loop is changed there for each row, which it could not be in ROM. 64
; bytes are copied, the last word first, a few more than the loop has.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C09985, $C09985)
MapWorldCopyUnpacker:
    rep #$20
    sep #$10
    ldx.b #$3E
.L1:
    lda.w world_unpacker_source,x
    sta.w world_unpacker,x
    dex
    dex
    bpl .L1
    rts

; @routine C0:9996 FlightMapFillPicture
; WHAT IT DOES: Fills the whole ground picture and the backdrop at the start of a flight.
; HOW: Moves the place at $FC down by a field 128 times, unpacking and sending
; the row before it each time, and puts the place back. Then turns the heading
; back by a quarter of the circle and forward again in 64 steps, with a column of
; the two backdrop layers made and sent at each.
; WAITS: no; the screen is off.
; Entry: nothing. Exit: nothing.
    %at($C09996, $C09996)
FlightMapFillPicture:
    rep #$20
    sep #$10
    jsr.w MapWorldCopyUnpacker
    ldx.b #$80
    lda.b world_y
    pha
.L1:
    phx
    ldy.b #$02
    sty.b map_rows_wanted
    jsr.w FlightMapFetchRow
    jsr.w FlightMapSendRow
    rep #$20
    sep #$10
    plx
    lda.b world_y
    clc
    adc.w #$0008
    sta.b world_y
    dex
    bne .L1
    pla
    sta.b world_y
    lda.b flight_heading
    sec
    sbc.w #$0100
    and.w #$03FF
    sta.b flight_heading
    ldx.b #$40
    stx.b work_b
.L2:
    rep #$20
    sep #$10
    lda.w #$0004
    clc
    adc.b flight_heading
    and.w #$03FF
    sta.b flight_heading
    ldy.b #$04
    ldx.b #$00
    jsr.w FlightTurnHorizon
    rep #$20
    sep #$10
    jsr.w FlightSendHorizon
    sep #$20
    dec.b work_b
    bne .L2
    rts

; @routine C0:99F3 MapWorldUnpackRow
; WHAT IT DOES: Unpacks one row of the world map to its place among the 128 rows in
; work RAM.
; HOW: The place is the row's low seven bits times 512, in $7F.
; WAITS: no.
; Entry: a the row, of which 0 to 511 counts. Exit: nothing.
    %at($C099F3, $C099F3)
MapWorldUnpackRow:
    rep #$30
    and.w #$01FF
    tay
    lda.w #$0B00
    tcd
    tya
    xba
    asl a
    and.w #$FE00
    sta.w WMADDL

; @routine C0:9A06 MapWorldUnpackRowTo
; WHAT IT DOES: Unpacks one row of the world map to the place set in the work RAM port.
; HOW: A table of words at C6:8000 gives where the packed row starts and a table of
; bits at C6:7FC0 whether it is in bank C6 or C7. The start's high byte is
; written into the two loads of the copied loop and the low byte is the index
; it begins with. The bank stays at $0B3E, from where it is made the data bank.
; WAITS: no.
; Entry: y the row; the low 16 bits of the place already in the port. Exit: nothing.
    %at($C09A06, $C09A06)
MapWorldUnpackRowTo:
    tya
    asl a
    tax
    lda.l world_row_starts,x
    tax
    and.w #$FF00
    sta.b world_unpacker+1
    sta.b world_unpacker+23
    txa
    and.w #$00FF
    sta.b world_unpacker+58
    tya
    lsr a
    lsr a
    lsr a
    tax
    sep #$30
    lda.b #$01
    sta.w WMADDH
    lda.l world_row_banks,x
    sta.b world_unpacker+60
    tya
    and.b #$07
    tax
    bne .L1
    lda.b world_unpacker+60
    bra .L3
.L1:
    lda.b world_unpacker+60
.L2:
    lsr a
    dex
    bne .L2
.L3:
    and.b #$01
    ora.b #$C6
    sta.b world_unpacker+62
    sep #$30
    lda.b world_unpacker+62
    phb
    pha
    plb
    rep #$10
    ldy.b world_unpacker+58
    ldx.w #$01FF
    stz.b world_unpacker+59
    jsr.w world_unpacker
    sep #$20
    plb
    rep #$20
    lda.w #$0000
    tcd
    rts

; @routine C0:9A60 MapWorldUnpackFields
; WHAT IT DOES: Unpacks the 512 fields of a row of the world map.
; HOW: Bytes below $C0 are fields. A byte from $C0 on says how often the next one
; comes, less one, in its low six bits. The loop runs from its copy at $0B00;
; the addresses of its two loads, at $0B01 and $0B17, are set for each row. In ROM both loads say $8400, which is never used.
; WAITS: no.
; Entry: x how many fields are wanted, less one; y the index of the first packed
; byte; db its bank. Exit: nothing.
    %at($C09A60, $C09A60)
MapWorldUnpackFields:
    lda.w unpacker_blank_source,y
    cmp.b #$C0
    bcs .L1
    sta.l WMDATA
    iny
    dex
    bpl MapWorldUnpackFields
    bmi .L3
.L1:
    and.b #$3F
    sta.b world_unpacker+58
    iny
    lda.w unpacker_blank_source,y
    iny
    phy
    ldy.b world_unpacker+58
.L2:
    sta.l WMDATA
    dey
    bpl .L2
    ply
    rep #$20
    txa
    clc
    sbc.b world_unpacker+58
    tax
    sep #$20
    bpl MapWorldUnpackFields
.L3:
    rts
