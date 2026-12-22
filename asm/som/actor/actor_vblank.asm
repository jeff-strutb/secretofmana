; What the actors of this bank send to the screen in the vertical blank.

; @routine C2:0266 ActorBlankTransfers
; WHAT IT DOES: Sends the actors' new pictures and the map of a big enemy's layer to video memory.
; HOW: First $02CA picture pieces of 2 by 2 tiles from the list at $0E7D (source, then target): the upper 64
; bytes over channel 6, the lower 64, $200 further on, over channel 7 to the row below. Then what $0FAE asks
; for: bit 1 the turning layer, else the scrolled layer's map if it is near the screen. Then one block of
; $800 high bytes if $0352 is set, and the burst's picture to $6200 if $0351 is set and the game is not
; halted by bit 6 of $1D04. That last request is cleared with a byte. Last the random numbers go on by one.
; WAITS: no; it must be called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C20266, $C20266)
ActorBlankTransfers:
    php
    phd
    phb
    rep #$20
    sep #$10
    lda.w #$0200
    tcd
    ldx.b #$00
    phx
    plb
    ldx.b tile_copies
    beq .L2
    ldx.b #$01
    stx.w DMAP6
    stx.w DMAP7
    ldx.b #$18
    stx.w BBAD6
    stx.w BBAD7
    ldx.b #$7F
    stx.w A1B6
    stx.w A1B7
    ldy.b #$00
.L1:
    tya
    asl a
    asl a
    tax
    lda.w #$0040
    sta.w DAS6L
    sta.w DAS7L
    lda.l tile_copy_from,x
    sta.w A1T6L
    clc
    adc.w #$0200
    sta.w A1T7L
    lda.l tile_copy_to,x
    sta.w VMADDL
    ldx.b #$40
    stx.w MDMAEN
    clc
    adc.w #$0100
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    iny
    cpy.b tile_copies
    bne .L1
.L2:
    lda.w actor_layer_wanted
    beq .L5
    bit.w #$0002
    bne .L3
    lda.w actor_layer_scroll_x
    clc
    adc.w #$0120
    bmi .L4
    sec
    sbc.w #$01C0
    bpl .L4
    jsr.w ScreenSendLayerMap
    bra .L4
.L3:
    jsr.w ScreenSendTurnLayer
.L4:
    stz.w actor_layer_wanted
.L5:
    ldx.w picture_copy_wanted
    beq .L6
    ldx.b #$00
    stx.w DMAP7
    ldx.b #$19
    stx.w BBAD7
    ldx.b #$7F
    stx.w A1B7
    lda.w #$0800
    sta.w DAS7L
    lda.w picture_copy_from
    sta.w A1T7L
    lda.w picture_copy_to
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    ldx.b #$00
    stx.w picture_copy_wanted
.L6:
    ldx.w burst_copy_wanted
    beq .L7
    lda.w text_status
    bit.w #$0040
    bne .L7
    ldx.b #$01
    stx.w DMAP7
    ldx.b #$18
    stx.w BBAD7
    ldx.b #$7F
    stx.w A1B7
    lda.w #$0800
    sta.w DAS7L
    lda.w #$6000
    sta.w A1T7L
    lda.w #$6200
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    ldx.b #$00
    stx.w burst_copy_wanted
.L7:
    ldx.b #$01
    stx.w DMAP7
    jsr.w ActorRandom
    plb
    pld
    plp
    rtl

; @routine C2:03D1 ScreenSendLayerMap
; WHAT IT DOES: Sends the map of the layer a big enemy is drawn on, 16 rows of 32 tiles, to $3800.
; HOW: The place of the layer from the top, $0FBC, is moved on by 8 dots a row; a row out of sight is sent as
; 64 bytes of blank tiles from C2:04C1, the others come from $7F:BC00. $0FBC stays 128 higher.
; WAITS: no; it must be called in the vertical blank.
; Entry: nothing. Exit: the low byte of the new $0FBC.
    %at($C203D1, $C203D1)
ScreenSendLayerMap:
    ldx.b #$18
    stx.w BBAD7
    ldy.b #$00
.L1:
    lda.w #$0040
    sta.w DAS7L
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w actor_layer_wanted
    clc
    adc.w #$3800
    sta.w VMADDL
    lda.w actor_layer_screen_y
    clc
    adc.w #$0010
    bmi .L2
    sec
    sbc.w #$0100
    bpl .L2
    ldx.b #$01
    stx.w DMAP7
    ldx.b #$7F
    stx.w A1B7
    lda.w actor_layer_wanted
    asl a
    clc
    adc.w #$BC00
    sta.w A1T7L
    bra .L3
.L2:
    ldx.b #$01
    stx.w DMAP7
    ldx.b #$C2
    stx.w A1B7
    lda.w #$04C1
    sta.w A1T7L
.L3:
    ldx.b #$80
    stx.w MDMAEN
    lda.w actor_layer_screen_y
    clc
    adc.w #$0008
    sta.w actor_layer_screen_y
    iny
    cpy.b #$10
    bne .L1
    rts

; @routine C2:0439 ScreenSendTurnLayer
; WHAT IT DOES: Sets the turning layer's numbers and sends the big enemy's tile map to it.
; HOW: The matrix and the centre, $02CD to $02D8, go out byte by byte, low then high. The map is 16 rows
; of 32 bytes from $7F:BC00, sent to the low bytes of video memory at every 128th word. The video memory
; counter is set to step on low bytes for that and set back.
; WAITS: no; it must be called in the vertical blank.
; Entry: nothing. Exit: the low byte of the last source address.
    %at($C20439, $C20439)
ScreenSendTurnLayer:
    ldx.w turn_matrix_a
    stx.w M7A
    ldx.w turn_matrix_a+1
    stx.w M7A
    ldx.w turn_matrix_b
    stx.w M7B
    ldx.w turn_matrix_b+1
    stx.w M7B
    ldx.w turn_matrix_c
    stx.w M7C
    ldx.w turn_matrix_c+1
    stx.w M7C
    ldx.w turn_matrix_d
    stx.w M7D
    ldx.w turn_matrix_d+1
    stx.w M7D
    ldx.w turn_centre_x
    stx.w M7X
    ldx.w turn_centre_x+1
    stx.w M7X
    ldx.w turn_centre_y
    stx.w M7Y
    ldx.w turn_centre_y+1
    stx.w M7Y
    ldx.b #$00
    stx.w VMAIN
    ldx.b #$18
    stx.w BBAD7
    ldy.b #$00
.L1:
    lda.w #$0020
    sta.w DAS7L
    tya
    xba
    lsr a
    sta.w actor_layer_wanted
    sta.w VMADDL
    ldx.b #$00
    stx.w DMAP7
    ldx.b #$7F
    stx.w A1B7
    lda.w actor_layer_wanted
    lsr a
    clc
    adc.w #$BC00
    sta.w A1T7L
    ldx.b #$80
    stx.w MDMAEN
    iny
    cpy.b #$10
    bne .L1
    ldx.b #$80
    stx.w VMAIN
    rts
