; An actor's picture: the list of its sprites, or a piece of map for the big ones.

; @routine C2:1C37 ActorMakePicture
; WHAT IT DOES: Takes a new picture for an actor: makes the list of its sprites, or writes its piece of map.
; HOW: The picture's first word tells which. With the top bit clear the low byte counts sprites of four
; bytes; the count and the finished sprites go to the actor's list in bank 7E. With it set the low byte
; counts pieces of map; two words of offsets follow. After either come the boxes the actor hits and is hit
; with. A picture without sprites skips nothing: its boxes are read from its first word on.
; WAITS: no.
; Entry: self, the actor's record. Exit: the offset of the last word read of the boxes.
    %at($C21C37, $C21C0C)
ActorMakePicture:
    lda.w actor_picture,x
    sta.b actor_source
    lda.w actor_picture+2,x
    sta.b actor_source+2
    lda.b [actor_source]
    bmi .L2
    lda.w actor_picture_shift,x
    sta.b actor_now_picture_shift
    lda.b actor_pieces_now
    sta.b actor_target
    lda.b [actor_source]
    and.w #$00FF
    sta.b (actor_target)
    beq .L1
    sta.b sprite_pieces_left
    inc.b actor_source
    inc.b actor_source
    inc.b actor_target
    stz.b actor_count_scratch
    lda.w actor_look,x
    sta.b actor_now_look
    jsr.w ActorMakeSprites
.L1:
    ldx.b actor_now
    jsr.w ActorReadBoxes
    rts
.L2:
    lda.w actor_picture_shift,x
    sta.b actor_now_picture_shift
    sep #$10
    lda.b [actor_source]
    and.w #$00FF
    sta.b actor_count_scratch
    ldy.b #$02
    lda.b [actor_source],y
    sta.w actor_layer_shift_x
    ldy.b #$04
    lda.b [actor_source],y
    sta.w actor_layer_shift_y
    lda.b actor_source
    clc
    adc.w #$0006
    sta.b actor_source
    jsr.w ActorMapPieces
    rep #$10
    ldx.b actor_now
    tya
    clc
    adc.b actor_source
    sta.b actor_source
    jsr.w ActorReadBoxes
    rts

; @routine C2:1CA4 ActorMapPieces
; WHAT IT DOES: Writes all the pieces of map a big actor's picture is made of.
; HOW: Six bytes a piece: column and row, width and height, and the address of its squares.
; WAITS: no.
; Entry: the pieces at the pointer in actor_source, their count in actor_count_scratch. Exit: how many bytes were read, in 8
; bits.
    %at($C21CA4, $C21C79)
ActorMapPieces:
    ldx.b #$00
    ldy.b #$00
.L1:
    lda.b [actor_source],y
    sta.b picture_scratch_3
    iny
    iny
    lda.b [actor_source],y
    sta.b picture_scratch_4
    iny
    iny
    lda.b picture_scratch_4+1
    and.w #$00FF
    sta.w unread_map_piece_height
    lda.b [actor_source],y
    sta.b actor_script
    iny
    iny
    phx
    phy
    jsr.w ActorWriteMapPiece
    ply
    plx
    inx
    cpx.b actor_count_scratch
    bne .L1
    rts

; @routine C2:1CCF ActorWriteMapPiece
; WHAT IT DOES: Writes one piece of a big actor's picture into the map at 7F:BC00 and scrolls its layer so
; that the picture stands where the actor is.
; HOW: Squares are two bytes for an actor without bit 2 of its look, one byte with it; the number put in
; $0FAE, 1 or 2, tells the vertical blank which. The layer's scroll is the camera's place less the actor's
; and the picture's own offset; on a map that joins up with itself the camera's place down is first taken one
; map height back if it is near the end. The squares lie in bank C1; their first byte tells whether they are
; packed.
; WAITS: no.
; Entry: column and row in picture_scratch_3, width and height in picture_scratch_4, the squares' address in actor_script. Exit:
; nothing.
    %at($C21CCF, $C21CA4)
ActorWriteMapPiece:
    lda.b picture_scratch_3
    and.w #$FF00
    lsr a
    lsr a
    sta.b map_piece_width
    lda.b picture_scratch_3
    and.w #$00FF
    asl a
    adc.b map_piece_width
    adc.w #$BC00
    sta.b actor_target
    sep #$20
    lda.b #$C1
    sta.b actor_script+2
    lda.b #$7F
    sta.b actor_target+2
    lda.b picture_scratch_4
    sta.b multiply_a
    lda.b picture_scratch_4+1
    sta.b multiply_b
    jsr.w ActorMultiplyBytes
    rep #$30
    ldx.b actor_now
    lda.w actor_look,x
    bit.w #$0004
    bne .L1
    lda.b picture_scratch_4
    and.w #$00FF
    asl a
    sta.b map_piece_width
    lda.b product_low
    asl a
    sta.b map_piece_left
    lda.w #$0001
    bra .L2
.L1:
    lda.b picture_scratch_4
    and.w #$00FF
    sta.b map_piece_width
    lda.b product_low
    sta.b map_piece_left
    lda.w #$0002
.L2:
    sta.w actor_layer_wanted
    lda.w actor_look,x
    and.w #$0004
    eor.w #$0004
    tax
    lda.w actor_layer_x
    clc
    adc.w actor_layer_shift_x
    sec
    sbc.w actor_shadow_size+1
    eor.w #$FFFF
    inc a
    sta.w actor_owner,x
    sta.w actor_layer_scroll_x
    lda.w actor_nearest_hero+1
    sta.b actor_scratch_1
    lda.w actor_strike_box+2
    sec
    sbc.w #$00E0
    cmp.b actor_scratch_1
    bcs .L3
    lda.w actor_nearest_hero+1
    sec
    sbc.w actor_strike_box+2
    sta.b actor_scratch_1
.L3:
    lda.w actor_layer_y
    clc
    adc.w actor_layer_shift_y
    sec
    sbc.b actor_scratch_1
    sta.w actor_layer_screen_y
    eor.w #$FFFF
    inc a
    sta.w actor_script_place,x
    ldx.b actor_now
    jsr.w ActorPlaceOnScreen
    stz.b actor_scratch_1
    sep #$30
    lda.b [actor_script]
    bne .L8
    inc.b actor_script
    bne .L4
    inc.b actor_script+1
.L4:
    ldy.b #$00
.L5:
    lda.b [actor_script]
    inc.b actor_script
    bne .L6
    inc.b actor_script+1
.L6:
    sta.b [actor_target],y
    rep #$20
    dec.b map_piece_left
    sep #$20
    beq .L7
    iny
    cpy.b map_piece_width
    bne .L5
    lda.b actor_target
    clc
    adc.b #$40
    sta.b actor_target
    lda.b actor_target+1
    adc.b #$00
    sta.b actor_target+1
    bra .L4
.L7:
    rep #$20
    rts
.L8:
    inc.b actor_script
    bne .L9
    inc.b actor_script+1
.L9:
    ldy.b #$00
.L10:
    lda.b [actor_script]
    sta.b actor_scratch_2
    inc.b actor_script
    bne .L11
    inc.b actor_script+1
.L11:
    ldx.b #$08
    stx.b actor_scratch_2+1
.L12:
    asl.b actor_scratch_2
    bcc .L13
    lda.b [actor_script]
    inc.b actor_script
    bne .L14
    inc.b actor_script+1
    bra .L14
.L13:
    lda.b actor_scratch_1+1
.L14:
    ldx.b actor_scratch_1
    stx.b actor_scratch_1+1
    sta.b actor_scratch_1
    sta.b [actor_target],y
    rep #$20
    dec.b map_piece_left
    sep #$20
    beq .L16
    iny
    cpy.b map_piece_width
    bne .L15
    ldy.b #$00
    lda.b actor_target
    clc
    adc.b #$40
    sta.b actor_target
    lda.b actor_target+1
    adc.b #$00
    sta.b actor_target+1
.L15:
    dec.b actor_scratch_2+1
    bne .L12
    bra .L10
.L16:
    rep #$20
    rts

; @routine C2:1E06 ActorReadBoxes
; WHAT IT DOES: Reads the three boxes that belong to an actor's picture into its record.
; HOW: Two words each: the size, 0 for no box, and only for a box that is there its place, a signed byte
; across and one down. The places are turned over with the picture. The place of a box that is not there
; keeps its old value, which is turned over too.
; WAITS: no.
; Entry: self, the actor's record; the boxes at the pointer in actor_source. Exit: the offset of the last word
; read.
    %at($C21E06, $C21DDB)
ActorReadBoxes:
    ldy.w #$0000
    lda.b [actor_source],y
    sta.w actor_body_box+2,x
    beq .L1
    iny
    iny
    lda.b [actor_source],y
    sta.w actor_body_box,x
.L1:
    iny
    iny
    lda.b [actor_source],y
    sta.w actor_strike_box+2,x
    beq .L2
    iny
    iny
    lda.b [actor_source],y
    sta.w actor_strike_box,x
.L2:
    iny
    iny
    lda.b [actor_source],y
    sta.w actor_guard_box+2,x
    beq .L3
    iny
    iny
    lda.b [actor_source],y
    sta.w actor_guard_box,x
.L3:
    sep #$20
    lda.w actor_look,x
    bit.b #$40
    beq .L4
    lda.w actor_strike_box,x
    eor.b #$FF
    inc a
    sta.w actor_strike_box,x
    lda.w actor_body_box,x
    eor.b #$FF
    inc a
    sta.w actor_body_box,x
    lda.w actor_guard_box,x
    eor.b #$FF
    inc a
    sta.w actor_guard_box,x
.L4:
    lda.w actor_look,x
    bit.b #$80
    beq .L5
    lda.w actor_strike_box+1,x
    eor.b #$FF
    inc a
    sta.w actor_strike_box+1,x
    lda.w actor_body_box+1,x
    eor.b #$FF
    inc a
    sta.w actor_body_box+1,x
    lda.w actor_guard_box+1,x
    eor.b #$FF
    inc a
    sta.w actor_guard_box+1,x
.L5:
    rep #$20
    rts

; @routine C2:1E80 ActorMakeSprites
; WHAT IT DOES: Makes the list of an actor's sprites out of its picture, turned over as the actor is.
; HOW: Each sprite's place across, place down and tile with look, four bytes in all. The size of a sprite, by
; which its place moves when the picture is turned over, comes from a table by bit 5 of its last byte; for an
; actor with the top bit of its look set it is always 16.
; WAITS: no.
; Entry: the picture's sprites at the pointer in actor_source, the list in actor_target, their count in sprite_pieces_left,
; 0 in actor_count_scratch, the actor's look in actor_now_look. Exit: nothing.
    %at($C21E80, $C21E55)
ActorMakeSprites:
    lda.b actor_now_look
    bit.w #$8000
    bne .L2
.L1:
    sep #$30
    ldy.b #$03
    lda.b [actor_source],y
    asl a
    asl a
    asl a
    rol a
    and.b #$01
    tax
    lda.l sprite_sizes,x
    sta.b picture_scratch_5
    jsr.w ActorSpriteAcross
    jsr.w ActorSpriteDown
    jsr.w ActorSpriteLook
    rep #$30
    lda.b actor_source
    clc
    adc.w #$0004
    sta.b actor_source
    lda.b actor_target
    clc
    adc.w #$0004
    sta.b actor_target
    inc.b actor_count_scratch
    lda.b actor_count_scratch
    cmp.b sprite_pieces_left
    bcc .L1
    rts
.L2:
    lda.w #$0010
    sta.b picture_scratch_5
.L3:
    sep #$30
    jsr.w ActorSpriteAcross
    jsr.w ActorSpriteDown
    jsr.w ActorSpriteLook
    rep #$30
    lda.b actor_source
    clc
    adc.w #$0004
    sta.b actor_source
    lda.b actor_target
    clc
    adc.w #$0004
    sta.b actor_target
    inc.b actor_count_scratch
    lda.b actor_count_scratch
    cmp.b sprite_pieces_left
    bcc .L3
    rts

; @routine C2:1EEB ActorSpriteAcross
; WHAT IT DOES: Makes a sprite's place across, seen from the actor.
; HOW: The picture's byte plus the shift of the picture; turned over it is minus the sum of that and the
; sprite's size.
; WAITS: no.
; Entry: pointers and size as the list's maker sets them. Exit: nothing.
    %at($C21EEB, $C21EC0)
ActorSpriteAcross:
    lda.b [actor_source]
    clc
    adc.b actor_now_picture_shift
    sta.b picture_scratch_3
    lda.b actor_now_look
    bit.b #$40
    beq .L1
    lda.b picture_scratch_5
    clc
    adc.b picture_scratch_3
    eor.b #$FF
    inc a
    sta.b picture_scratch_3
.L1:
    lda.b picture_scratch_3
    sta.b (actor_target)
    rts

; @routine C2:1F07 ActorSpriteDown
; WHAT IT DOES: Makes a sprite's place down, seen from the actor.
; HOW: As the place across, from the second byte and the second shift.
; WAITS: no.
; Entry: pointers and size as the list's maker sets them. Exit: nothing.
    %at($C21F07, $C21EDC)
ActorSpriteDown:
    ldy.b #$01
    lda.b [actor_source],y
    clc
    adc.b actor_now_picture_shift+1
    sta.b picture_scratch_3
    lda.b actor_now_look
    bit.b #$80
    beq .L1
    lda.b picture_scratch_5
    clc
    adc.b picture_scratch_3
    eor.b #$FF
    inc a
    sta.b picture_scratch_3
.L1:
    lda.b picture_scratch_3
    sta.b (actor_target),y
    rts

; @routine C2:1F25 ActorSpriteLook
; WHAT IT DOES: Makes a sprite's tile and look: its tile number, palette and which way it is turned.
; HOW: For an actor whose tiles are in the shared store the tile is that of the slot its block has now. The
; actor's own word of palette and tile is added with its bytes changed over and doubled, and the two mirror
; bits of the look turn those of the sprite over.
; WAITS: no.
; Entry: pointers as the list's maker sets them, the actor's look in actor_now_look. Exit: nothing.
    %at($C21F25, $C21EFA)
ActorSpriteLook:
    lda.b actor_now_look+1
    bit.b #$80
    bne .L1
    rep #$20
    ldy.b #$02
    lda.b [actor_source],y
    sta.b picture_scratch_3
    bra .L2
.L1:
    rep #$20
    ldy.b #$02
    lda.b [actor_source],y
    sta.b picture_scratch_4
    and.w #$000F
    lsr a
    sta.b picture_scratch_2
    lda.b picture_scratch_4
    and.w #$01E0
    lsr a
    lsr a
    ora.b picture_scratch_2
    tax
    lda.w tile_block_slots,x
    asl a
    tax
    lda.b picture_scratch_4
    and.w #$FE00
    sta.b picture_scratch_4
    lda.l tile_slot_tiles,x
    ora.b picture_scratch_4
    sta.b picture_scratch_3
.L2:
    rep #$10
    ldx.b actor_now
    lda.w actor_tile_and_palette,x
    sep #$10
    xba
    asl a
    clc
    adc.b picture_scratch_3
    sta.b picture_scratch_3
    lda.b actor_now_look
    xba
    and.w #$C000
    eor.b picture_scratch_3
    ldy.b #$02
    sta.b (actor_target),y
    sep #$20
    rts

; @routine C2:1F80 ActorShow
; WHAT IT DOES: Puts an actor's sprites into the sprite table for the coming frame.
; HOW: Works out where the actor is on the screen, finds its list by its number (from $F800, $80 bytes each)
; and has the sprites written from the next free one on. The count of free sprites goes on by as many as were
; used; a list with none is left at once.
; WAITS: no.
; Entry: the actor's record in actor_now, the next free sprite in actor_next_sprite. Exit: nothing.
    %at($C21F80, $C21F55)
ActorShow:
    ldx.b actor_now
    jsr.w ActorPlaceOnScreen
    lda.b actor_now
    sec
    sbc.w #$E600
    lsr a
    lsr a
    clc
    adc.w #$F800
    sta.b actor_source
    lda.b (actor_source)
    and.w #$00FF
    beq .L1
    sta.b sprite_pieces_left
    inc.b actor_source
    stz.b actor_count_scratch
    lda.w actor_look,x
    sta.b actor_now_look
    lda.b actor_next_sprite
    sta.b actor_scratch_1
    jsr.w ActorWriteSprites
    lda.b actor_next_sprite
    clc
    adc.b sprite_pieces_left
    sta.b actor_next_sprite
    rts
.L1:
    rts

; @routine C2:1FB5 ActorWriteSprites
; WHAT IT DOES: Writes an actor's sprites into the sprite table, the last of its list first.
; HOW: The actor's place down is raised by half its height over the ground and one line more. A sprite
; that is off the screen takes no place in the table: the routine that writes it then takes one from the
; count, and the number of those written stays. An actor with bit 3 of its flags has its sprites written
; by another routine.
; WAITS: no.
; Entry: self, the actor's record; the list in actor_source, its count in sprite_pieces_left, 0 in actor_count_scratch, the next free
; sprite in actor_scratch_1. Exit: nothing.
    %at($C21FB5, $C21F8A)
ActorWriteSprites:
    lda.w actor_altitude,x
    lsr a
    eor.w #$FFFF
    clc
    adc.b actor_now_screen_y
    sta.b actor_now_screen_y
    lda.b sprite_pieces_left
    dec a
    sta.b actor_scratch_2
    asl a
    asl a
    clc
    adc.b actor_source
    sta.b actor_source
    lda.w actor_flags,x
    bit.w #$0008
    bne .L3
.L1:
    jsr.w ActorPieceInFront
    bcs .L2
    inc.b actor_scratch_1
    inc.b actor_count_scratch
.L2:
    lda.b actor_source
    sec
    sbc.w #$0004
    sta.b actor_source
    lda.b actor_count_scratch
    cmp.b sprite_pieces_left
    bcc .L1
    rts
.L3:
    jsr.w ActorPieceBehind
    bcs .L4
    inc.b actor_scratch_1
    inc.b actor_count_scratch
.L4:
    lda.b actor_source
    sec
    sbc.w #$0004
    sta.b actor_source
    lda.b actor_count_scratch
    cmp.b sprite_pieces_left
    bcc .L3
    rts

; @routine C2:2005 ActorPlaceOnScreen
; WHAT IT DOES: Works out where an actor is on the screen from its place on the map.
; HOW: The low two bits of the look in actor_now_look tell with which layer the actor scrolls, 1 to 3; the layer's
; place is taken from the actor's. With 0 it stands still on the screen. On a map that joins up with itself
; the map's height is added when the layer is near its end. The line by which the drawing order goes is left
; alone for an actor with bit 5 of its look. The byte at $45 gets half the height over the ground.
; WAITS: no.
; Entry: self, the actor's record; its look in actor_now_look. Exit: nothing.
    %at($C22005, $C21FDA)
ActorPlaceOnScreen:
    lda.w actor_map_x,x
    sta.b actor_now_screen_x
    sta.w hero_x,x
    lda.b actor_now_look
    and.w #$0003
    beq .L1
    dec a
    asl a
    asl a
    tay
    lda.b actor_now_screen_x
    sec
    sbc.w actor_shadow_size+1,y
    sta.b actor_now_screen_x
.L1:
    lda.b actor_now_screen_x
    sta.w actor_screen_x,x
    lda.w actor_map_y,x
    sta.b actor_now_screen_y
    sta.w hero_y,x
    lda.b actor_now_look
    and.w #$0003
    beq .L2
    dec a
    asl a
    asl a
    tay
    lda.b actor_now_screen_y
    sec
    sbc.w actor_nearest_hero+1,y
    sta.b actor_now_screen_y
    lda.w actor_strike_box+2,y
    sec
    sbc.w #$0070
    cmp.w actor_nearest_hero+1,y
    bcs .L2
    lda.b actor_now_screen_y
    clc
    adc.w actor_strike_box+2,y
    sta.b actor_now_screen_y
.L2:
    lda.w actor_look,x
    bit.w #$0020
    bne .L3
    lda.b actor_now_screen_y
    sta.w actor_screen_y,x
.L3:
    lda.w actor_altitude,x
    lsr a
    sep #$20
    sta.w actor_height,x
    rep #$20
    rts
