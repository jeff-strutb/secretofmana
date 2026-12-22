; The people and monsters of a place: read in with the map, and brought into play near the picture.

; @routine C0:DCDC ObjectPlacesStart
; WHAT IT DOES: Sets up all objects of a place that is being entered.
; HOW: The map's object list has its count at $7EE800, its address at $E802 and
; its bank at $E804. More than 48 objects stop the game in an endless loop, a
; trap for the people who made the maps. All records are emptied, the list is
; read, and those near the picture come into play.
; WAITS: for ever when there are too many objects; else no.
; Entry: nothing. Exit: nothing.
    %at($C0DCDC, $C0DCDC)
ObjectPlacesStart:
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.w object_count_or_ground
    sta.b place_count
.L1:
    cmp.b #$31
    bcs .L1
    lda.w map_object_list+2
    sta.b scratch_p
    jsr.w ObjectRecordsClear
    jsr.w ObjectPlacesRead
    jsr.w ObjectPlacesFill
    plb
    rts

; @routine C0:DCFC ObjectPlacesRead
; WHAT IT DOES: Reads the map's list of objects into the table at $C800.
; HOW: 8 bytes an object in ROM, 16 in work RAM. When bit 7 of $E8 is set the
; places the objects had before are put back from the copy at $CD70, three bytes
; each; the bit is cleared.
; WAITS: no.
; Entry: the list's address from $0D, the count in $BC. Exit: nothing.
    %at($C0DCFC, $C0DCFC)
ObjectPlacesRead:
    rep #$10
    sep #$20
    ldx.w #$0000
    stz.b place_next
    lda.b place_count
    sta.b scratch_e
    bne .L1
    lda.b #$80
    trb.b map_arrival_kind
    rts
.L1:
    jsr.w ObjectPlaceRead
    rep #$20
    lda.b scratch_n
    clc
    adc.w #$0008
    sta.b scratch_n
    txa
    clc
    adc.w #$0010
    tax
    sep #$20
    dec.b scratch_e
    bne .L1
    lda.b #$80
    trb.b map_arrival_kind
    bne .L2
    rts
.L2:
    rep #$20
    ldx.w #$0000
    txy
.L3:
    lda.w return_places,y
    sta.w place_table+10,x
    sep #$20
    lda.w return_places+2,y
    sta.w place_looks,x
    rep #$20
    txa
    clc
    adc.w #$0010
    tax
    iny
    iny
    iny
    cpy.w #$0090
    bcc .L3
    rts

; @routine C0:DD55 ObjectPlaceRead
; WHAT IT DOES: Reads one object of the map's list into its 16 bytes at $C800.
; HOW: The 8 bytes go to offset 8. The top bits of the two bytes that hold the
; place are flags; they are gathered at offset 7, that of the second byte in bit
; 7, that of the first in bit 6. The first byte becomes 1: waiting to appear.
; WAITS: no.
; Entry: x the offset in the table, the address in ROM from $0D. Exit: nothing.
    %at($C0DD55, $C0DD55)
ObjectPlaceRead:
    ldy.w #$0000
    rep #$20
    lda.b [scratch_n],y
    sta.w place_table+8,x
    iny
    iny
    lda.b [scratch_n],y
    sta.w place_table+10,x
    pha
    iny
    iny
    lda.b [scratch_n],y
    sta.w place_looks,x
    iny
    iny
    lda.b [scratch_n],y
    sta.w place_table+14,x
    pla
    sep #$20
    lsr a
    sta.b scratch_a
    xba
    and.b #$80
    ora.b scratch_a
    and.b #$C0
    sta.w place_flags,x
    lda.b #$01
    sta.w place_table,x
    rts

; @routine C0:DD8B ObjectPlacesFill
; WHAT IT DOES: Fills the object records with the objects near the picture when
; a place is entered.
; HOW: Nine records behind the heroes', or three when bit 7 of $ED is set. For
; each the table is searched from its start. Stops when a boss has started (bit
; 7 of $5C).
; WAITS: no.
; Entry: the count of objects in $BC. Exit: nothing.
    %at($C0DD8B, $C0DD8B)
ObjectPlacesFill:
    sep #$20
    ldx.w #$0600
    sep #$20
    lda.b map_has_fights
    asl a
    lda.b #$09
    bcc .L1
    lda.b #$03
.L1:
    ldy.w #$0000
.L2:
    pha
    lda.b place_count
    sta.b scratch_m
    phy
    jsr.w ObjectAreaAtStart
    jsr.w ObjectPlacesSearch
    rep #$20
    ply
    txa
    clc
    adc.w #$0200
    tax
    sep #$20
    pla
    bit.b boss_flags
    bmi .L3
    dec a
    bne .L2
.L3:
    rts

; @routine C0:DDBE ObjectPlacesSearch
; WHAT IT DOES: Looks through the table for an object to bring into play in a
; free record.
; HOW: Passes over those already in play (bit 7), up to the number in $0C, the
; first free entry or the end of the table, and stops at the first that appears.
; WAITS: no.
; Entry: x the free record, y the entry to begin with; of a only the high byte
; is handed on, v too. Exit: a, x, y and v as the last step leaves them.
    %at($C0DDBE, $C0DDBE)
ObjectPlacesSearch:
    sep #$20
    lda.w place_table,y
    beq .L1
    bmi .L2
    jsr.w ObjectAppear
    bcc .L2
    rts
.L1:
    clc
    rts
.L2:
    sep #$20
    dec.b scratch_m
    beq .L1
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    cmp.w #$0300
    bcc ObjectPlacesSearch
    rts

; @routine C0:DDE3 ObjectAppear
; WHAT IT DOES: Brings an object of the map into play if its turn has come.
; HOW: The story flags must allow it, and unless bit 6 of its flags is set it
; must lie in the area worked out before. Kinds $57 to $7F are bosses: the boss
; code gets the place in dots and bit 7 of $5C is set. For all others the record
; is emptied from $02 to $61 and filled from the table: place in the middle of
; the tile, kind, plane, facing (0 when bit 5 of $71 says so), one of the
; palettes. The entry and the record name each other. A map with bit 7 of $ED
; loads its pictures and colours another way.
; WAITS: no.
; Entry: x the free record, y the entry in the table, v only handed on. Exit:
; carry set when the object came into play; a, x, y and v as the last step
; leaves them.
    %at($C0DDE3, $C0DDE3)
ObjectAppear:
    sep #$20
    lda.w place_flags,y
    and.b #$40
    beq .L1
    jsl low(EventFlagInRange)
    bcs .L3
    bcc .L2
.L1:
    jsl low(EventFlagInRange)
    bcc .L2
    jsr.w ObjectPlaceInArea
    bcs .L3
.L2:
    rts
.L3:
    sep #$20
    lda.w place_table+13,y
    cmp.b #$57
    bcc .L4
    cmp.b #$80
    bcs .L4
    lda.b #$80
    sta.b boss_flags
    rep #$20
    lda.w place_table+10,y
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sta.w boss_start_x
    lda.w place_table+11,y
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sta.w boss_start_y
    lda.w place_table+13,y
    and.w #$00FF
    jsl ActorDoorBigSetup
    sep #$20
    sec
    rts
.L4:
    lda.b #$01
    sta.w object_state,x
    stz.w object_effect_done,x
    lda.w object_asleep,x
    beq .L5
    jsr.w ObjectNotePlace
.L5:
    rep #$20
    phx
    phy
    ldy.w #$0030
.L6:
    stz.w object_x,x
    inx
    inx
    dey
    bne .L6
    ply
    plx
    lda.w place_table+14,y
    sta.w object_event,x
    lda.w place_looks,y
    sta.w object_place_looks,x
    sep #$20
    stz.w object_lift,x
    stz.w object_effect,x
    stz.w object_missiles_fly,x
    stz.w object_colours,x
    stz.w palette_cycle_flags,x
    stz.w part_cycle_flags,x
    stz.w object_spell_waits,x
    xba
    sta.w object_body_kind,x
    asl a
    lda.b #$D2
    bcs .L7
    inc a
.L7:
    sta.w object_body_bank,x
    lda.b #$00
    sta.w object_body_pieces,x
    jsl low(ObjectCopyKindValuesFar)
    rep #$20
    lda.l shape_frame_lists+32
    sta.w object_frame_list,x
    lda.w place_table+10,y
    and.w #$007F
    asl a
    sec
    rol a
    asl a
    asl a
    sta.w object_x,x
    lda.w place_table+11,y
    and.w #$007F
    asl a
    sec
    rol a
    asl a
    asl a
    sta.w object_y,x
    tya
    sta.w object_place,x
    txa
    sta.w place_record,y
    sep #$20
    lda.w place_flags,y
    sta.w object_place_flags,x
    lda.b #$81
    sta.w place_table,y
    lda.w object_place_looks,x
    pha
    asl a
    asl a
    asl a
    asl a
    and.b #$80
    sta.w object_plane,x
    pla
    pha
    asl a
    rol a
    rol a
    and.b #$03
    cmp.b #$03
    bne .L8
    lda.b #$02
    bra .L9
.L8:
    cmp.b #$02
    bne .L9
    lda.b #$82
.L9:
    sta.w object_facing,x
    lda.w object_body_traits,x
    and.b #$20
    beq .L10
    lda.b #$00
    sta.w object_facing,x
.L10:
    lda.b #$00
    sta.w object_animation,x
    lda.b #$FF
    sta.w object_animated,x
    pla
    bit.b map_has_fights
    bpl .L11
    brl .L12
.L11:
    and.b #$30
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w object_body_tile+1,x
    and.b #$F9
    ora.b scratch_a
    sta.w object_body_tile+1,x
    and.b #$0E
    asl a
    asl a
    asl a
    asl a
    rep #$20
    and.w #$00FF
    inc a
    inc a
    sta.w object_colours_at,x
    jsr.w ObjectSetPriority
    rep #$10
    phx
    sep #$20
    lda.w object_place_kind,x
    jsl ActorDoorScriptStart
    plx
    sec
    rts
.L12:
    jsr.w ObjectSetPriority

; @routine C0:DF48 ObjectLoadColoursAndLook
; WHAT IT DOES: Loads an object's colours, then its shape and pictures.
; HOW: Two calls.
; WAITS: no.
; Entry: x the record's offset. Exit: a, x, y and v as the last call leaves
; them, carry set.
    %at($C0DF48, $C0DF48)
ObjectLoadColoursAndLook:
    jsl low(ObjectLoadColoursFar)
    jsr.w ObjectLoadKind
    sec
    rts

; @routine C0:DF51 ObjectLoadColoursAndLookFar
; WHAT IT DOES: Door to the loading of colours and pictures for other banks.
; HOW: A call and a far return.
; WAITS: no.
; Entry: x the record's offset. Exit: x, y and v as the routine leaves them.
    %at($C0DF51, $C0DF51)
ObjectLoadColoursAndLookFar:
    jsr.w ObjectLoadColoursAndLook
    rtl

; @routine C0:DF55 ObjectSetPriority
; WHAT IT DOES: Sets whether the layers of the map cover an object that has just
; appeared.
; HOW: The low three bits of its looks: 4 to 7 give the priority themselves. For
; 0 to 3 it is 2 to begin with and then taken from the ground it stands on. The
; priority is in bits 4 and 5 of $8B of the record.
; WAITS: no.
; Entry: x the record's offset; only the high byte of a is handed on. Exit: a,
; of which only the high byte is wanted.
    %at($C0DF55, $C0DF55)
ObjectSetPriority:
    sep #$20
    lda.w object_place_looks,x
    and.b #$07
    cmp.b #$04
    bcs .L1
    lda.b #$20
    lda.w object_body_tile+1,x
    and.b #$CF
    ora.b #$20
    sta.w object_body_tile+1,x
    jsl low(ObjectLookUpGroundFar)
    rts
.L1:
    and.b #$03
    lsr a
    ror a
    ror a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w object_body_tile+1,x
    and.b #$CF
    ora.b scratch_a
    sta.w object_body_tile+1,x
    rts

; @routine C0:DF85 ObjectPlaceInArea
; WHAT IT DOES: Tells whether an object of the map's table lies in the area that
; is being looked at.
; HOW: The area has its corner in $04 and $05 on the first plane, in $06 and $07
; on the second (bit 3 of the object's looks), its width in $08 and its height in
; $09, all in tiles. Both planes wrap at the size of the first layer.
; WAITS: no.
; Entry: y the entry in the table. Exit: carry set when it does; a and v from
; the last sum.
    %at($C0DF85, $C0DF85)
ObjectPlaceInArea:
    sep #$20
    lda.w place_looks,y
    and.b #$08
    bne .L4
    lda.w place_table+10,y
    and.b #$7F
    sec
    sbc.b scratch_e
    bcs .L1
    adc.b layer_1_tiles_x
.L1:
    cmp.b scratch_i
    bcs .L3
    lda.w place_table+11,y
    and.b #$7F
    sec
    sbc.b scratch_f
    bcs .L2
    adc.b layer_1_tiles_y
.L2:
    cmp.b scratch_i+1
    bcs .L3
    sec
    rts
.L3:
    clc
    rts
.L4:
    lda.w place_table+10,y
    and.b #$7F
    sec
    sbc.b scratch_g
    bcs .L5
    adc.b layer_1_tiles_x
.L5:
    cmp.b scratch_i
    bcs .L3
    lda.w place_table+11,y
    and.b #$7F
    sec
    sbc.b scratch_h
    bcs .L6
    adc.b layer_1_tiles_y
.L6:
    cmp.b scratch_i+1
    bcs .L3
    sec
    rts

; @routine C0:DFD4 ObjectPlacesLookAhead
; WHAT IT DOES: Looks in play for an object that should appear just outside the
; picture, for a record that is free.
; HOW: Only an eighth of the table is gone through each time, from a place that
; moves on by as much. Nothing while $FF, $52 or bit 2 of $E8 is set.
; WAITS: no.
; Entry: x the free record; of a only the high byte is handed on, y and v too.
; Exit: a, x (its low byte), y and v as the search leaves them.
    %at($C0DFD4, $C0DFD4)
ObjectPlacesLookAhead:
    sep #$20
    lda.b leave_state
    ora.b logo_stage
    bne .L1
    lda.b map_arrival_kind
    and.b #$04
    bne .L1
    lda.b place_count
    bne .L2
.L1:
    rts
.L2:
    jsr.w ObjectAreaAhead
    sep #$20
    lda.b place_count
    lsr a
    lsr a
    lsr a
    inc a
    sta.b scratch_m
    clc
    adc.b place_next
    cmp.b place_count
    bcc .L3
    sbc.b place_count
.L3:
    sta.b place_next
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    tay
    jmp.w ObjectPlacesSearch

; @routine C0:E00C ObjectReplace
; WHAT IT DOES: Takes an object out of play and fills its record with the first
; object of the table that may appear anywhere.
; HOW: The place of the old one is noted in the table. The area is made as large
; as it can be, so that only the story flags decide.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0E00C, $C0E00C)
ObjectReplace:
    sep #$20
    lda.w object_state,x
    beq .L1
    stz.w object_state,x
    jsr.w ObjectNotePlace
.L1:
    sep #$20
    stz.w object_asleep,x
    lda.b place_count
    sta.b scratch_m
    ldy.w #$0000
    rep #$20
    stz.b scratch_e
    stz.b scratch_g
    lda.w #$FFFF
    sta.b scratch_i
    jsr.w ObjectPlacesSearch
    rtl

; @routine C0:E034 ObjectLoadKindFar
; WHAT IT DOES: Door to the loading of an object's shape and pictures for other
; banks.
; HOW: A call and a far return.
; WAITS: no.
; Entry: x the record's offset. Exit: y and v as the routine leaves them.
    %at($C0E034, $C0E034)
ObjectLoadKindFar:
    jsr.w ObjectLoadKind
    rtl

; @routine C0:E038 ObjectLoadKind
; WHAT IT DOES: Loads what belongs to an object's kind: its values, its shape
; and colours, its pictures.
; HOW: Three calls. The second leaves the record's offset in $14, which the
; third goes by.
; WAITS: no.
; Entry: x the record's offset, the kind at $3D of the record. Exit: a and y
; from the last call, x the offset in $14, v from the second call.
    %at($C0E038, $C0E038)
ObjectLoadKind:
    sep #$20
    phx
    lda.w object_place_kind,x
    jsl EnemyDoorLoadValues
    rep #$10
    plx
    jsr.w ObjectLoadLook
    rep #$10
    ldx.b object_now
    sep #$20
    lda.w object_place_kind,x
    phx
    jsl ActorDoorScriptStart
    plx
    rts

; @routine C0:E2E1 ObjectNotePlace
; WHAT IT DOES: Writes an object's place back into the map's table, so that it
; appears again where it was, and frees its entry.
; HOW: The place in tiles, the plane as bit 3 of the looks; bit 7 of the entry's
; first byte is cleared.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0E2E1, $C0E2E1)
ObjectNotePlace:
    rep #$20
    lda.w object_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.w #$007F
    sta.b scratch_a
    lda.w object_y,x
    lsr a
    lsr a
    lsr a
    lsr a
    xba
    and.w #$7F00
    ora.b scratch_a
    phy
    ldy.w object_place,x
    sta.w place_table+10,y
    sep #$20
    lda.w object_plane,x
    and.b #$80
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_a
    lda.w place_looks,y
    and.b #$F7
    ora.b scratch_a
    sta.w place_looks,y
    lda.w place_table,y
    and.b #$7F
    sta.w place_table,y
    ply
    rts
