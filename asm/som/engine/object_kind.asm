; What an object takes from the map and from its kind: the ground under it, values, colours.

; @routine C1:DF22 ObjectLookUpGroundFar
; WHAT IT DOES: Door for other banks to looking up the ground under an object.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: x the record. Exit: a, only the high byte of which counts: $00B of the record.
    %at($C1DF22, $C1DF22)
ObjectLookUpGroundFar:
    jsr.w ObjectLookUpGround
    rtl

; @routine C1:DF26 ObjectLookUpGroundParty
; WHAT IT DOES: Looks up the ground under the three heroes.
; HOW: One after the other.
; WAITS: no.
; Entry: nothing. Exit: a, only the high byte of which counts: $00B of the third hero's record.
    %at($C1DF26, $C1DF26)
ObjectLookUpGroundParty:
    rep #$10
    ldx.w #$0000
    jsr.w ObjectLookUpGround
    ldx.w #$0200
    jsr.w ObjectLookUpGround
    ldx.w #$0400

; @routine C1:DF37 ObjectLookUpGround
; WHAT IT DOES: Looks up the field of the map on which an object stands, and what follows from it.
; HOW: The field comes out of the map of the object's plane, 128 to a line, at $7F0000 or $7F4000, and its
; first word out of the four bytes for each kind of field at $7FB800 or $7FBC00. The low two bits are
; added to $00B of the record, three bits of the high byte go to $08E, the priority of its picture, and
; the field's number to $04C.
; WAITS: no.
; Entry: x the record. Exit: a, only the high byte of which counts: $00B of the record.
    %at($C1DF37, $C1DF37)
ObjectLookUpGround:
    rep #$30
    lda.w object_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w object_y,x
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_a
    tay
    sep #$20
    lda.b #$7F
    sta.b scratch_g
    sta.b scratch_i+1
    lda.w object_plane,x
    asl a
    rep #$20
    bcc .L1
    lda.w #$4000
    sta.b scratch_e
    lda.w #$BC00
    sta.b scratch_h
    bra .L2
.L1:
    lda.w #$0000
    sta.b scratch_e
    lda.w #$B800
    sta.b scratch_h
.L2:
    lda.b [scratch_e],y
    sta.b scratch_a
    and.w #$00FF
    asl a
    asl a
    tay
    lda.b [scratch_h],y
    sep #$20
    and.b #$03
    ora.w object_plane,x
    sta.w object_plane,x
    xba
    and.b #$07
    sta.w object_priority,x
    lda.b scratch_a
    sta.w object_tile,x
    rts

; @routine C1:DFCF ObjectCopyKindValuesFar
; WHAT IT DOES: Door for other banks to loading the values of an object's kind.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: x the record. Exit: nothing.
    %at($C1DFCF, $C1DFCF)
ObjectCopyKindValuesFar:
    jsr.w ObjectCopyKindValues
    rtl

; @routine C1:DFD3 ObjectCopyKindValues
; WHAT IT DOES: Copies the values of an object's kind into its record.
; HOW: 16 bytes for each kind from D0:0000 on go to $070 to $07F. One of the words goes on to $065. The
; first word is where the body's picture lies: its low ten bits times 64 the address ($080), the three
; bits above them the bank from $D5 on ($082).
; WAITS: no.
; Entry: x the record, $180 of it the kind. Exit: nothing.
    %at($C1DFD3, $C1DFD3)
ObjectCopyKindValues:
    rep #$20
    phy
    lda.w #$0008
    sta.b scratch_a
    lda.w object_body_kind,x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    phx
    txy
    tax
.L1:
    lda.l object_kinds,x
    sta.w object_body_picture,y
    inx
    inx
    iny
    iny
    dec.b scratch_a
    bne .L1
    plx
    lda.w object_kind_action_list,x
    sta.w object_action_list,x
    lda.w object_body_picture,x
    and.w #$03FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w object_body_source,x
    sep #$20
    lda.w object_body_traits,x
    lsr a
    lsr a
    and.b #$07
    clc
    adc.b #$D5
    sta.w object_body_tile_bank,x
    ply
    rts

; @routine C1:E01E ObjectLoadColoursFar
; WHAT IT DOES: Door for other banks to loading an object's colours.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: x the record. Exit: nothing.
    %at($C1E01E, $C1E01E)
ObjectLoadColoursFar:
    jsr.w ObjectLoadColours
    rtl

; @routine C1:E022 ObjectLoadColours
; WHAT IT DOES: Loads the 15 colours of an object, those shown and the plain ones that are kept.
; HOW: The set of colours has the number of the kind, and its colours stop moving. A hero with bit 5 of
; $191 set, one of his conditions, has a set of his own instead, 231 and on. The sets have 30 bytes each
; from C8:1000 on.
; WAITS: no.
; Entry: x the record, v handed through. Exit: v clear for the hero's other set, else as it was.
    %at($C1E022, $C1E022)
ObjectLoadColours:
    sep #$20
    phy
    cpx.w #$0600
    bcs .L1
    lda.w actor_condition_now+1,x
    bit.b #$20
    beq .L1
    phx
    pla
    pla
    lsr a
    clc
    adc.b #$E7
    bra .L2
.L1:
    lda.w object_body_kind,x
    stz.w palette_cycle_flags,x
.L2:
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    ldy.w object_colours_at,x
    rep #$20
    lda.w #$000F
    sta.b scratch_a
    phx
    lda.l RDMPYL
    tax
.L3:
    lda.l object_colour_sets,x
    sta.w sprite_palettes,y
    sta.w sprite_palettes_plain,y
    iny
    iny
    inx
    inx
    dec.b scratch_a
    bne .L3
    plx
    ply
    rts
