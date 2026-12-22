; The shared store of sprite tiles. Actors with many pictures do not have their tiles in video memory all the
; time: a picture asks for the blocks of 16 x 16 dots it needs, and each gets one of 77 slots.

; @routine C2:1A81 ActorAskTiles
; WHAT IT DOES: Asks for the tiles of an actor's picture.
; HOW: An actor with bit 12 of its look uses the slots from the first on, others those from $30.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C21A81, $C21A56)
ActorAskTiles:
    lda.w actor_look,x
    bit.w #$1000
    beq .L1
    jsr.w ActorAskTilesFirst
    rts
.L1:
    jsr.w ActorAskTilesSecond
    rts

; @routine C2:1A91 ActorAskTilesFirst
; WHAT IT DOES: Asks for each block of an actor's picture in the slots from the first on.
; HOW: Reads the count and the sprites' tiles from the picture; stops at the first that finds no slot. The
; place in the picture is counted in 8 bits.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C21A91, $C21A66)
ActorAskTilesFirst:
    lda.w actor_picture,x
    sta.b picture_scratch_4
    sep #$20
    lda.w actor_picture+2,x
    sta.b picture_scratch_5
    lda.b [picture_scratch_4]
    beq .L2
    sta.b actor_count_scratch
    rep #$20
    sep #$10
    inc.b picture_scratch_4
    ldy.b #$03
    ldx.b #$00
.L1:
    lda.b [picture_scratch_4],y
    and.w #$01FF
    phx
    jsr.w ActorAskBlockFirst
    plx
    bcs .L3
    tya
    clc
    adc.w #$0004
    tay
    inx
    cpx.b actor_count_scratch
    bne .L1
.L2:
    clc
.L3:
    rep #$30
    ldx.b actor_now
    rts

; @routine C2:1ACA ActorAskTilesSecond
; WHAT IT DOES: Asks for each block of an actor's picture in the slots from $30 on.
; HOW: As the routine before it, with the other way to ask.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record.
    %at($C21ACA, $C21A9F)
ActorAskTilesSecond:
    lda.w actor_picture,x
    sta.b picture_scratch_4
    sep #$20
    lda.w actor_picture+2,x
    sta.b picture_scratch_5
    lda.b [picture_scratch_4]
    beq .L2
    sta.b actor_count_scratch
    rep #$20
    sep #$10
    inc.b picture_scratch_4
    ldy.b #$03
    ldx.b #$00
.L1:
    lda.b [picture_scratch_4],y
    and.w #$01FF
    phx
    jsr.w ActorAskBlockSecond
    plx
    bcs .L3
    tya
    clc
    adc.w #$0004
    tay
    inx
    cpx.b actor_count_scratch
    bne .L1
.L2:
    clc
.L3:
    rep #$30
    ldx.b actor_now
    rts

; @routine C2:1B03 ActorAskBlockFirst
; WHAT IT DOES: Makes sure a block of tiles has a slot, one of those from the first on.
; HOW: Nothing to do if it is among those in use this frame; else it takes the next slot nobody holds and
; has the tiles copied there.
; WAITS: no.
; Entry: tile, 0 to $1FF. Exit: true if there is no slot, or no room for another copy this frame.
    %at($C21B03, $C21AD8)
ActorAskBlockFirst:
    jsr.w ActorBlockOfTile
    sep #$20
    jsr.w ActorFindBlockFirst
    bcc .L1
    jsr.w ActorFindSlotFirst
    bcs .L1
    jsr.w ActorTakeSlotFirst
.L1:
    rep #$20
    rts

; @routine C2:1B18 ActorAskBlockSecond
; WHAT IT DOES: Makes sure a block of tiles has a slot, one of those from $30 on.
; HOW: As the routine before it; only slots that are quite free are taken.
; WAITS: no.
; Entry: tile, 0 to $1FF. Exit: true if there is no slot, or no room for another copy this frame.
    %at($C21B18, $C21AED)
ActorAskBlockSecond:
    jsr.w ActorBlockOfTile
    sep #$20
    jsr.w ActorFindBlockSecond
    bcc .L1
    jsr.w ActorFindSlotSecond
    bcs .L1
    jsr.w ActorTakeSlotSecond
.L1:
    rep #$20
    rts

; @routine C2:1B2D ActorBlockOfTile
; WHAT IT DOES: Works out the number of the block of 16 x 16 dots a tile belongs to.
; HOW: 16 tiles make a row; two tiles across and two rows make a block, eight blocks a row.
; WAITS: no.
; Entry: tile, its number. Exit: nothing; the block in picture_scratch_1, the tile in picture_scratch_3.
    %at($C21B2D, $C21B02)
ActorBlockOfTile:
    sta.b picture_scratch_3
    and.w #$000F
    lsr a
    sta.b picture_scratch_2
    lda.b picture_scratch_3
    and.w #$01E0
    lsr a
    lsr a
    ora.b picture_scratch_2
    sta.b picture_scratch_1
    rts

; @routine C2:1B41 ActorFindBlockFirst
; WHAT IT DOES: Tells whether a block has no slot yet among the first ones in use.
; HOW: Looks from slot 0 to where those in use end, at least at one.
; WAITS: no.
; Entry: the block in picture_scratch_1. Exit: true if it is not there.
    %at($C21B41, $C21B16)
ActorFindBlockFirst:
    ldx.b #$00
    lda.b picture_scratch_1
.L1:
    cmp.w tile_slot_blocks,x
    beq .L2
    inx
    cpx.w tile_slots_first_end
    bcc .L1
    rts
.L2:
    clc
    rts

; @routine C2:1B53 ActorFindBlockSecond
; WHAT IT DOES: Tells whether a block has no slot yet among those in use from $30 on.
; HOW: Looks from slot $30 to where those in use end, at least at one.
; WAITS: no.
; Entry: the block in picture_scratch_1. Exit: true if it is not there.
    %at($C21B53, $C21B28)
ActorFindBlockSecond:
    ldx.b #$30
    lda.b picture_scratch_1
.L1:
    cmp.w tile_slot_blocks,x
    beq .L2
    inx
    cpx.w tile_slots_second_end
    bcc .L1
    rts
.L2:
    clc
    rts

; @routine C2:1B65 ActorFindSlotFirst
; WHAT IT DOES: Looks for a slot for a block that has none, from the end of the first ones in use.
; HOW: Any slot will do whose byte has its top bit set and is neither $80 nor $FE. The search goes on to the
; last of the 77 slots.
; WAITS: no.
; Entry: nothing. Exit: the slot and false, or true if there is none, with the last slot's byte.
    %at($C21B65, $C21B3A)
ActorFindSlotFirst:
    ldx.w tile_slots_first_end
.L1:
    lda.w tile_slot_blocks,x
    bpl .L2
    cmp.b #$FE
    beq .L2
    cmp.b #$80
    beq .L2
    txa
    clc
    rts
.L2:
    inx
    cpx.b #$4D
    bne .L1
    sec
    rts

; @routine C2:1B7F ActorFindSlotSecond
; WHAT IT DOES: Looks for a slot for a block that has none, from the end of those in use from $30 on.
; HOW: Takes the first whose byte is $80, as far as the last of the 77 slots.
; WAITS: no.
; Entry: nothing. Exit: the slot and false, or true if there is none, with the last slot's byte.
    %at($C21B7F, $C21B54)
ActorFindSlotSecond:
    ldx.w tile_slots_second_end
.L1:
    lda.w tile_slot_blocks,x
    cmp.b #$80
    bne .L2
    txa
    clc
    rts
.L2:
    inx
    cpx.b #$4D
    bne .L1
    sec
    rts

; @routine C2:1B93 ActorTakeSlotFirst
; WHAT IT DOES: Gives a block one of the first slots and has its tiles copied to video memory.
; HOW: Notes slot and block in the two tables. The list for the vertical blank has room for 22 copies of two
; words: where the tiles lie, 32 bytes a tile from $2000 with a gap of $2000 after the first 256, and where
; they go, by a table of each slot's tile. When the list is full the tables are filled in all the same, but
; the slot is not counted among those in use.
; WAITS: no.
; Entry: slot; the block in picture_scratch_1, the tile in picture_scratch_3. Exit: true if the list is full.
    %at($C21B93, $C21B68)
ActorTakeSlotFirst:
    ldx.b picture_scratch_1
    sta.w tile_block_slots,x
    tax
    lda.b picture_scratch_1
    sta.w tile_slot_blocks,x
    stx.b picture_scratch_2
    lda.b tile_copies
    cmp.b #$16
    bcs .L2
    asl a
    asl a
    tax
    stx.b picture_scratch_1
    inc.b tile_copies
    lda.b picture_scratch_2
    inc a
    sta.w tile_slots_first_end
    rep #$20
    lda.b picture_scratch_3
    asl a
    asl a
    asl a
    asl a
    asl a
    cmp.w #$2000
    bcc .L1
    clc
    adc.w #$2000
.L1:
    clc
    adc.w #$2000
    sta.w tile_copy_from,x
    lda.b picture_scratch_2
    asl a
    tax
    lda.l tile_slot_tiles,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    ldx.b picture_scratch_1
    sta.w tile_copy_to,x
    clc
    rts
.L2:
    sec
    rts

; @routine C2:1BE5 ActorTakeSlotSecond
; WHAT IT DOES: Gives a block one of the slots from $30 on and has its tiles copied to video memory.
; HOW: As the routine before it, with the other count of slots in use.
; WAITS: no.
; Entry: slot; the block in picture_scratch_1, the tile in picture_scratch_3. Exit: true if the list is full.
    %at($C21BE5, $C21BBA)
ActorTakeSlotSecond:
    ldx.b picture_scratch_1
    sta.w tile_block_slots,x
    tax
    lda.b picture_scratch_1
    sta.w tile_slot_blocks,x
    stx.b picture_scratch_2
    lda.b tile_copies
    cmp.b #$16
    bcs .L2
    asl a
    asl a
    tax
    stx.b picture_scratch_1
    inc.b tile_copies
    lda.b picture_scratch_2
    inc a
    sta.w tile_slots_second_end
    rep #$20
    lda.b picture_scratch_3
    asl a
    asl a
    asl a
    asl a
    asl a
    cmp.w #$2000
    bcc .L1
    clc
    adc.w #$2000
.L1:
    clc
    adc.w #$2000
    sta.w tile_copy_from,x
    lda.b picture_scratch_2
    asl a
    tax
    lda.l tile_slot_tiles,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    ldx.b picture_scratch_1
    sta.w tile_copy_to,x
    clc
    rts
.L2:
    sec
    rts
