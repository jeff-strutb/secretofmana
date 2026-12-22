; Showing the actors of this bank: as sprites, or as a layer of the screen for the large ones.

; @routine C2:023A ActorShowOneFar
; WHAT IT DOES: Draws one actor for a caller in another bank.
; HOW: The original saves the registers and sets this bank's direct page around the drawing.
; WAITS: no.
; Entry: record, the actor's record counted from $E000. Exit: what the drawing hands back.
    %at($C2023A, $C2023A)
ActorShowOneFar:
    php
    phd
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$0200
    tcd
    jsr.w ActorShowOne
    plb
    pld
    plp
    rtl

; @routine C2:0250 ActorStepBetweenFar
; WHAT IT DOES: Moves and draws the actors that take turns, for a caller in another bank.
; HOW: The original saves the registers and sets this bank's direct page around the drawing.
; WAITS: no.
; Entry: nothing. Exit: a leftover of the drawing.
    %at($C20250, $C20250)
ActorStepBetweenFar:
    php
    phd
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$0200
    tcd
    jsr.w ActorStepBetween
    plb
    pld
    plp
    rtl

; @routine C2:0F91 ActorShowOne
; WHAT IT DOES: Draws one actor.
; HOW: Makes it the running actor. With flag 8 it is a layer, whose place is set first. While bit 6 of $ED
; is clear an actor without flag $1000 is not drawn any further. Its orders for the colours and its movement
; routine are run. With bit 2 of $70 it flickers: bit 1 is turned over each time and the sprites are only
; made every second time. The sprites go on from the game's own count, whose two values, the next sprite
; and the bit and byte for its ninth x bit, are taken over and handed back; $0FAC tells that this was
; done.
; WAITS: no.
; Entry: record, the actor's record counted from $E000. Exit: a leftover.
    %at($C20F91, $C20F66)
ActorShowOne:
    txa
    sta.b actor_now_number
    clc
    adc.w #$E000
    sta.b actor_now
    tax
    sec
    sbc.w #$E600
    lsr a
    lsr a
    clc
    adc.w #$F800
    sta.b actor_pieces_now
    lda.w actor_look,x
    sta.b actor_now_look
    bit.w #$0008
    beq .L1
    jsr.w ActorPlaceLayer
.L1:
    ldx.b actor_now
    lda.w map_has_fights
    bit.w #$0040
    beq .L2
    lda.w actor_look,x
    bit.w #$1000
    bne .L2
    rts
.L2:
    jsr.w ActorRunColourOrders
    jsr.w ActorStep
    ldx.b actor_now
    lda.w actor_flags,x
    bit.w #$0004
    beq .L4
    bit.w #$0002
    beq .L3
    lda.w #$0002
    eor.w actor_flags,x
    sta.w actor_flags,x
    rts
.L3:
    lda.w #$0002
    ora.w actor_flags,x
    sta.w actor_flags,x
.L4:
    lda.w actor_step_flags
    lsr a
    lsr a
    sta.b actor_next_sprite
    lda.w actor_hit_by
    sta.b unread_sprite_high_place
    lda.w #$0080
    sta.b unread_sprite_constant
    jsr.w ActorShow
    lda.b actor_next_sprite
    asl a
    asl a
    sta.w actor_step_flags
    lda.b actor_next_sprite
    and.w #$0003
    tax
    lda.b actor_next_sprite
    lsr a
    lsr a
    tay
    sep #$20
    lda.l sprite_x_bits,x
    sta.w actor_hit_by
    tya
    sta.w actor_has_hit
    rep #$20
    lda.w #$0001
    sta.w unread_actors_drawn_mark
    rts

; @routine C2:102B ActorPlaceLayer
; WHAT IT DOES: Scrolls the layer an actor is drawn on so that the actor stands in its place on the map.
; HOW: The place with half the height taken off goes to $0FB0 and $0FB2. Flag 4 chooses the layer: set the
; first pair of scroll values at $B0, clear the second at $B4. Both are the negative of the actor's place on
; the screen, moved by $0FB4 and $0FB6. On the second layer an actor out of sight to a side gets -$110, so
; that the layer does not come round. Down it is allowed for that the screen may be at the seam of a map
; that joins up with itself. $0FBE keeps the value across, $0FBC the place down.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2102B, $C21000)
ActorPlaceLayer:
    lda.w actor_map_x,x
    sta.w actor_layer_x
    lda.w actor_altitude,x
    lsr a
    eor.b word_ones
    inc a
    clc
    adc.w actor_map_y,x
    sta.w actor_layer_y
    lda.b actor_now_look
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
    lda.b actor_now_look
    bit.w #$0004
    bne .L2
    lda.w actor_layer_scroll_x
    clc
    adc.w #$0110
    bmi .L1
    sec
    sbc.w #$01A0
    bmi .L2
.L1:
    lda.w #$FEF0
    sta.w actor_owner,x
.L2:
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
    rts

; @routine C2:10AC ActorRunColourOrders
; WHAT IT DOES: Carries out the orders for the colours that stand in an actor's record.
; HOW: Two orders of two bytes, the order and a number, at $0100 and $0102. The second is only looked at when
; there is a first, and it is carried out before it.
; WAITS: no.
; Entry: self, the actor's record. Exit: the record.
    %at($C210AC, $C21081)
ActorRunColourOrders:
    sep #$20
    lda.w actor_colour_order,x
    beq .L2
    lda.w actor_second_colour_order,x
    beq .L1
    xba
    lda.w actor_second_order_number,x
    xba
    txy
    iny
    iny
    jsr.w ActorColourOrder
.L1:
    lda.w actor_colour_order,x
    xba
    lda.w actor_colour_order_number,x
    xba
    txy
    jsr.w ActorColourOrder
.L2:
    rep #$20
    rts
