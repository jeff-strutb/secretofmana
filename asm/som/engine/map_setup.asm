; Setting a map up: its header, the interrupts, the colours of its objects, its first event.

; @routine C0:BC0B MapSetUp
; WHAT IT DOES: Makes everything ready for a map that is entered.
; HOW: Calls the setting up of each part in turn, empties the sprites and starts
; the fade in at brightness 0. Then the first layer's scroll, the place of the
; line interrupt (dot 184 of line 196) and the logo's state, which is the low two
; bits of $E8, are set. Without a door number in $010E one more call follows.
; WAITS: no.
; Entry: the map's number in $DC, the place in $DE and $DF. Exit: nothing.
    %at($C0BC0B, $C0BC0B)
MapSetUp:
    jsr.w MapSetInterrupts
    jsr.w MapReadHeader
    jsr.w MapEnter
    jsl low(MapScreenSetUpFar)
    jsl low(MapSetScreenModeFar)
    jsl low(MapDriftSetUpFar)
    jsl low(PartyEnterMap)
    jsr.w ObjectPlacesStart
    jsl low(ScreenHealthRebuildFar)
    jsr.w SpriteTableClear
    rep #$10
    ldx.w #$0200
    stx.w sprites_before
    ldx.w #$0F00
    ldy.w #$0101
    jsr.w ScreenFadeFromTo
    jsl low(ScreenWindowColoursFar)
    sep #$20
    stz.w text_status
    sep #$30
    lda.b #$0F
    trb.b flight_kind
    lda.b layer_1_shown_x
    sta.w BG1HOFS
    stz.w BG1HOFS
    lda.b layer_1_shown_y
    sta.w BG1VOFS
    stz.w BG1VOFS
    lda.b map_arrival_kind
    and.b #$03
    sta.b logo_stage
    lda.b #$B8
    sta.w HTIMEL
    stz.w HTIMEH
    lda.b #$C4
    sta.w VTIMEL
    stz.w VTIMEH
    lda.w door_number
    ora.w door_number+1
    bne .L1
    jsl low(MapBandSetUp)
.L1:
    jsl StatusDoorFightReset
    rts

; @routine C0:BC85 MapSetInterrupts
; WHAT IT DOES: Puts the two jumps to the map's interrupt routines in place.
; HOW: Eight bytes from the ROM to $0100, where the interrupts lead: a far jump for
; the vertical blank and one for the line interrupt.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BC85, $C0BC85)
MapSetInterrupts:
    sep #$30
    ldx.b #$07
.L1:
    lda.w map_interrupt_jumps,x
    sta.w vertical_blank_jump,x
    dex
    bpl .L1
    rts

; @routine C0:BC9B MapClearVariables
; WHAT IT DOES: Clears the variables of the map in the direct page, $02 to $CF.
; HOW: Words from the end. $00 and $01 are not cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0BC9B, $C0BC9B)
MapClearVariables:
    sep #$30
    ldx.b #$CE
    rep #$20
    lda.w #$0000
.L1:
    sta.b scratch_a,x
    dex
    dex
    bne .L1
    rts

; @routine C0:BEAA EventStartOnArrival
; WHAT IT DOES: Starts the event that belongs to entering a map, if it has one.
; HOW: While $CF00 is 0 a map with fights is made one without: bit 7 of $ED is
; cleared, $EC82 gets the byte at $E882 and $EC83 a 4. $4D becomes the lowest number
; of a field that has an event: 192 less the two low bits of $B8. Bit 2 of $B8 says
; that the map has an event on arrival; it is the first of the map's list. It is
; left out when $E8 has bit 7 or both its low bits, as after being taken back.
; WAITS: no.
; Entry: y only handed on. Exit: a and y as the event or the last look left them.
    %at($C0BEAA, $C0BEAA)
EventStartOnArrival:
    sep #$20
    lda.l event_flags
    bne .L1
    lda.b map_has_fights
    bpl .L1
    and.b #$7F
    sta.b map_has_fights
    lda.l second_enemy_body_tile_bank
    sta.l fourth_enemy_body_tile_bank
    lda.b #$04
    sta.l fourth_enemy_body_pieces
.L1:
    lda.b map_header_marks
    and.b #$03
    eor.b #$FF
    sec
    adc.b #$C0
    sta.b event_field_first
    lda.b map_header_marks
    and.b #$04
    bne .L3
.L2:
    rts
.L3:
    lda.b map_arrival_kind
    bmi .L2
    and.b #$03
    cmp.b #$03
    bne .L4
    rts
.L4:
    rep #$30
    lda.b map_number
    asl a
    tax
    lda.l map_event_lists,x
    tax
    lda.l layer_movements,x
    and.w #$0FFF
    jsl low(EventStartFar)
    rts

; @routine C0:C45D MapNothingForFields
; WHAT IT DOES: Nothing: an empty place for work on the header's fourth byte.
; HOW: Returns at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0C45D, $C0C45D)
MapNothingForFields:
    rts

; @routine C0:C45E MapLoadPictures
; WHAT IT DOES: Loads the colours and the tiles of the map again.
; HOW: Looks the header up by the map's number, puts its second byte at $1B and
; its first at $1C and calls the loader.
; WAITS: no.
; Entry: the map's number in $DC. Exit: nothing.
    %at($C0C45E, $C0C45E)
MapLoadPictures:
    rep #$30
    lda.b map_number
    asl a
    tax
    lda.l map_headers,x
    sta.b work_n
    sep #$30
    lda.b #$C8
    sta.b work_p
    ldy.b #$01
    lda.b [work_n],y
    sta.b work_l
    ldy.b #$00
    lda.b [work_n],y
    sta.b work_m
    jsl low(MapLoadTilesAndColours)
    rtl

; @routine C0:C481 MapReadHeader
; WHAT IT DOES: Reads the header of a map and loads what it names.
; HOW: The pointer to the header is kept at $1D. Its eight bytes go, one after the
; other, to the routines and the variables they are for; when the top bits of the
; sixth are 01, $99, with which the ring menu is called, becomes 8. The objects of the map
; follow the header, eight bytes each; how many there are comes from where the
; next map's header begins.
; WAITS: no.
; Entry: the map's number in $DC. Exit: nothing.
    %at($C0C481, $C0C481)
MapReadHeader:
    rep #$30
    lda.b map_number
    asl a
    tax
    lda.l map_headers,x
    sta.b work_n
    lda.l map_headers+2,x
    pha
    sep #$30
    lda.b #$C8
    sta.b work_p
    ldy.b #$03
    lda.b [work_n],y
    sta.b map_header_marks
    ldy.b #$01
    lda.b [work_n],y
    sta.b work_l
    ldy.b #$00
    lda.b [work_n],y
    sta.b work_m
    jsl low(MapLoadTilesAndColours)
    jsl low(MapPicturesSetUp)
    jsl low(MapTilesSetUp)
    sep #$30
    ldy.b #$01
    lda.b [work_n],y
    sta.b work_m
    jsl low(MapColourMotionBegin)
    sep #$30
    ldy.b #$02
    lda.b [work_n],y
    sta.b work_m
    jsl low(MapLoadTiles)
    sep #$30
    ldy.b #$03
    lda.b [work_n],y
    jsr.w MapNothingForFields
    sep #$30
    ldy.b #$04
    lda.b [work_n],y
    jsl low(MapNoteWayBack)
    sep #$30
    ldy.b #$05
    lda.b [work_n],y
    sta.b flight_sine
    and.b #$C0
    cmp.b #$40
    bne .L1
    lda.b #$08
    sta.b object_tiles_flip+1
.L1:
    sep #$30
    ldy.b #$06
    lda.b [work_n],y
    sta.b flight_mist_to
    sep #$30
    ldy.b #$07
    lda.b [work_n],y
    jsr.w MapLoadObjectColours
    rep #$20
    lda.b work_n
    clc
    adc.w #$0008
    sta.l map_object_list
    lda.b work_p
    sta.l map_object_list+2
    pla
    sec
    sbc.l map_object_list
    lsr a
    lsr a
    lsr a
    sta.l object_count_or_ground
    rts

; @routine C0:C524 MapLoadObjectColours
; WHAT IT DOES: Loads the four sprite palettes for the people or enemies of the map.
; HOW: The number picks four palette numbers from a table; they go to the upper
; four sprite palettes. The number $FF means a map with fights: bit 7 of $ED is
; set then, and cleared for all others.
; WAITS: no.
; Entry: a the number. Exit: nothing.
    %at($C0C524, $C0C524)
MapLoadObjectColours:
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    pha
    cmp.b #$FF
    lda.b #$00
    ror a
    sta.b map_has_fights
    pla
    rep #$30
    and.w #$007F
    asl a
    asl a
    tax
    lda.l object_palette_sets,x
    ldy.w #$0082
    jsr.w MapLoadObjectPalette
    lda.l object_palette_sets+1,x
    ldy.w #$00A2
    jsr.w MapLoadObjectPalette
    lda.l object_palette_sets+2,x
    ldy.w #$00C2
    jsr.w MapLoadObjectPalette
    lda.l object_palette_sets+3,x
    ldy.w #$00E2
    jsr.w MapLoadObjectPalette
    plb
    rts

; @routine C0:C568 MapLoadObjectPalette
; WHAT IT DOES: Copies one palette of 15 colours for objects into both sets of
; sprite colours, the one shown and the one the colours are taken from.
; HOW: The number times 30 is worked out by the hardware. When $98 is not 0 the
; palette goes to the other half of the eight.
; WAITS: no.
; Entry: a the palette's number, y where it goes, as an offset in the sprite
; colours. Exit: nothing.
    %at($C0C568, $C0C568)
MapLoadObjectPalette:
    phx
    sep #$20
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    lda.b #$0F
    sta.b scratch_a
    stz.b scratch_b
    rep #$20
    lda.b object_tiles_flip
    beq .L1
    tya
    eor.w #$0080
    tay
.L1:
    lda.l RDMPYL
    tax
.L2:
    lda.l object_colour_sets,x
    sta.w sprite_palettes,y
    sta.w sprite_palettes_plain,y
    iny
    iny
    inx
    inx
    dec.b scratch_a
    bne .L2
    plx
    rts
