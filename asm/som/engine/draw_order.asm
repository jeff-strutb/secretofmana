; The order in which objects are drawn, so that the nearer ones cover the others.

; @routine C0:E8D7 ObjectSortDrawOrder
; WHAT IT DOES: Sorts all objects in use into two lists by how far down the
; screen they stand, one list for each value of bit 0 of $0B in the record.
; HOW: A list is 64 bytes: record offsets from its start, their y places from
; byte 32, the number of bytes in use at 62. Each object, from the last record
; down to the first, goes in after the last entry whose y is not greater than
; its own (unsigned); the entries behind move up one place, from the back. Byte
; 30 holds the place while they move. All twelve records are gone through, or
; only the first six when bit 7 of $ED is set and bit 7 of $5C is not.
; WAITS: no.
; Entry: x is only handed back. Exit: a $FE00, x the place in the list of the
; last object, or as given when there is none.
    %at($C0E8D7, $C0E8D7)
ObjectSortDrawOrder:
    rep #$10
    sep #$20
    phb
    phd
    lda.b #$7E
    pha
    plb
    ldy.w #$0000
    sty.w draw_list_0_bytes
    sty.w draw_list_1_bytes
    ldy.w #$1600
    bit.b map_has_fights
    bpl .L1
    bit.b boss_flags
    bmi .L1
    ldy.w #$0A00
.L1:
    sep #$20
    lda.w object_state,y
    bne .L2
    rep #$20
    beq .L7
.L2:
    lda.w object_plane,y
    lsr a
    rep #$20
    lda.w #$0500
    bcc .L3
    lda.w #$0540
.L3:
    tcd
    lda.w object_screen_y,y
    ldx.b dp+62
    beq .L5
.L4:
    cmp.b dp+30,x
    bcs .L8
    dex
    dex
    bne .L4
    beq .L8
.L5:
    sta.b dp+32,x
    sty.b dp+0,x
.L6:
    inc.b dp+62
    inc.b dp+62
.L7:
    tya
    sec
    sbc.w #$0200
    tay
    bpl .L1
    pld
    plb
    rts
.L8:
    cpx.b dp+62
    beq .L5
    stx.b dp+30
    pha
    lda.b dp+62
    sec
    sbc.b dp+30
    lsr a
    dec a
    beq .L9
    cmp.w #$0008
    bcs .L12
    cmp.w #$0004
    bcs .L11
    cmp.w #$0002
    bcs .L10
    brl .L25
.L9:
    brl .L26
.L10:
    beq .L24
    bra .L23
.L11:
    beq .L22
    cmp.w #$0006
    bcc .L21
    beq .L20
    bra .L19
.L12:
    beq .L18
    cmp.w #$000C
    bcs .L13
    cmp.w #$000A
    bcc .L17
    beq .L16
    bra .L15
.L13:
    beq .L14
    lda.b dp+26,x
    sta.b dp+28,x
    lda.b dp+58,x
    sta.b dp+60,x
.L14:
    lda.b dp+24,x
    sta.b dp+26,x
    lda.b dp+56,x
    sta.b dp+58,x
.L15:
    lda.b dp+22,x
    sta.b dp+24,x
    lda.b dp+54,x
    sta.b dp+56,x
.L16:
    lda.b dp+20,x
    sta.b dp+22,x
    lda.b dp+52,x
    sta.b dp+54,x
.L17:
    lda.b dp+18,x
    sta.b dp+20,x
    lda.b dp+50,x
    sta.b dp+52,x
.L18:
    lda.b dp+16,x
    sta.b dp+18,x
    lda.b dp+48,x
    sta.b dp+50,x
.L19:
    lda.b dp+14,x
    sta.b dp+16,x
    lda.b dp+46,x
    sta.b dp+48,x
.L20:
    lda.b dp+12,x
    sta.b dp+14,x
    lda.b dp+44,x
    sta.b dp+46,x
.L21:
    lda.b dp+10,x
    sta.b dp+12,x
    lda.b dp+42,x
    sta.b dp+44,x
.L22:
    lda.b dp+8,x
    sta.b dp+10,x
    lda.b dp+40,x
    sta.b dp+42,x
.L23:
    lda.b dp+6,x
    sta.b dp+8,x
    lda.b dp+38,x
    sta.b dp+40,x
.L24:
    lda.b dp+4,x
    sta.b dp+6,x
    lda.b dp+36,x
    sta.b dp+38,x
.L25:
    lda.b dp+2,x
    sta.b dp+4,x
    lda.b dp+34,x
    sta.b dp+36,x
.L26:
    lda.b dp+0,x
    sta.b dp+2,x
    lda.b dp+32,x
    sta.b dp+34,x
    pla
    sta.b dp+32,x
    sty.b dp+0,x
    brl .L6
