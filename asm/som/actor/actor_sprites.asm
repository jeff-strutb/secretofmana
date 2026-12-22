; An actor's picture put into the sprite table, piece by piece.
; A piece is four bytes: signed shift across, signed shift down, tile, attributes. The attributes'
; bit 13 is no part of the tile word: it asks for the large sprite size.

; @routine C2:206D ActorPieceInFront
; WHAT IT DOES: Puts one piece of an actor's picture into the sprite table, with the usual priority.
; HOW: Place across, place down, then tile and high table; a piece outside the screen is left out.
; WAITS: no.
; Entry: nothing in registers; the sprite's number in $0295, the piece's address in $0279.
; Exit: true when the piece was left out and the sprite is still free.
    %at($C2206D, $C22042)
ActorPieceInFront:
    lda.b actor_scratch_1
    asl a
    asl a
    tax
    jsr.w ActorPieceAcross
    bcs .L1
    jsr.w ActorPieceDown
    bcs .L1
    jsr.w ActorPieceTileInFront
    clc
.L1:
    rts

; @routine C2:2081 ActorPieceBehind
; WHAT IT DOES: Puts one piece of an actor's picture into the sprite table, one priority step lower.
; HOW: As ActorPieceInFront, with the other routine for the tile word.
; WAITS: no.
; Entry: nothing in registers; the sprite's number in $0295, the piece's address in $0279.
; Exit: true when the piece was left out and the sprite is still free.
    %at($C22081, $C22056)
ActorPieceBehind:
    lda.b actor_scratch_1
    asl a
    asl a
    tax
    jsr.w ActorPieceAcross
    bcs .L1
    jsr.w ActorPieceDown
    bcs .L1
    jsr.w ActorPieceTileBehind
    clc
.L1:
    rts

; @routine C2:2095 ActorPieceAcross
; WHAT IT DOES: Works out where a piece stands across the screen and writes it, if any of it can be seen.
; HOW: The piece's signed shift plus the actor's place. From 32 dots left of the screen to its right
; edge counts as seen. The 16-bit store also touches the sprite's second byte, written next. The place
; is kept in $0299, whose high byte gives the ninth bit later.
; WAITS: no.
; Entry: sprite, the sprite's offset in the table. Exit: true when it is out of sight; the count of
; pieces in $0285 is then one less.
    %at($C22095, $C2206A)
ActorPieceAcross:
    lda.b (actor_source)
    and.w #$00FF
    bit.w #$0080
    beq .L1
    ora.w #$FF00
.L1:
    clc
    adc.b actor_now_screen_x
    sta.b actor_scratch_2
    clc
    adc.w #$0020
    bmi .L2
    sec
    sbc.w #$0120
    bpl .L2
    lda.b actor_scratch_2
    sta.w sprite_table,x
    sta.b actor_scratch_3
    clc
    rts
.L2:
    dec.b sprite_pieces_left
    sec
    rts

; @routine C2:20C0 ActorPieceDown
; WHAT IT DOES: Works out where a piece stands down the screen and writes it, if any of it can be seen.
; HOW: The piece's signed shift plus the actor's place; 32 dots above the screen to its lower edge
; counts as seen. A piece out of sight is put on line 224, below the picture. The 16-bit store also
; touches the tile number, written next.
; WAITS: no.
; Entry: sprite, the sprite's offset in the table. Exit: true when it is out of sight; the count of
; pieces in $0285 is then one less.
    %at($C220C0, $C22095)
ActorPieceDown:
    lda.b (actor_source)
    and.w #$FF00
    bpl .L1
    ora.w #$00FF
.L1:
    xba
    clc
    adc.b actor_now_screen_y
    sta.b actor_scratch_2
    clc
    adc.w #$0020
    bmi .L2
    sec
    sbc.w #$0100
    bpl .L2
    lda.b actor_scratch_2
    sta.w sprite_table+1,x
    clc
    rts
.L2:
    lda.w #$00E0
    sta.w sprite_table+1,x
    dec.b sprite_pieces_left
    sec
    rts

; @routine C2:20ED ActorPieceTileInFront
; WHAT IT DOES: Writes a piece's tile and attributes, with the usual priority, and its bits in the
; high table.
; HOW: The priority bit is put in; the size bit that stood in its place goes to the high table.
; WAITS: no.
; Entry: sprite, the sprite's offset in the table. Exit: nothing.
    %at($C220ED, $C220C2)
ActorPieceTileInFront:
    ldy.w #$0002
    lda.b (actor_source),y
    sta.b actor_scratch_4
    ora.w #$2000
    sta.b actor_scratch_2
    lda.b actor_scratch_2
    sta.w sprite_table+2,x
    sep #$30
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_high_keep,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    and.w sprite_high_table,x
    sta.w sprite_high_table,x
    lda.b actor_scratch_3+1
    asl a
    bcc .L1
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_x_bits,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    ora.w sprite_high_table,x
    sta.w sprite_high_table,x
.L1:
    lda.b actor_scratch_4+1
    bit.b #$20
    beq .L2
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_size_bits,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    ora.w sprite_high_table,x
    sta.w sprite_high_table,x
.L2:
    rep #$30
    rts

; @routine C2:2150 ActorPieceTileBehind
; WHAT IT DOES: Writes a piece's tile and attributes, one priority step lower, and its bits in the
; high table.
; HOW: As ActorPieceTileInFront, but the priority bit is taken out.
; WAITS: no.
; Entry: sprite, the sprite's offset in the table. Exit: nothing.
    %at($C22150, $C22125)
ActorPieceTileBehind:
    ldy.w #$0002
    lda.b (actor_source),y
    sta.b actor_scratch_4
    and.w #$DFFF
    sta.b actor_scratch_2
    lda.b actor_scratch_2
    sta.w sprite_table+2,x
    sep #$30
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_high_keep,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    and.w sprite_high_table,x
    sta.w sprite_high_table,x
    lda.b actor_scratch_3+1
    asl a
    bcc .L1
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_x_bits,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    ora.w sprite_high_table,x
    sta.w sprite_high_table,x
.L1:
    lda.b actor_scratch_4+1
    bit.b #$20
    beq .L2
    lda.b actor_scratch_1
    and.b #$03
    tax
    lda.l sprite_size_bits,x
    tay
    lda.b actor_scratch_1
    lsr a
    lsr a
    tax
    tya
    ora.w sprite_high_table,x
    sta.w sprite_high_table,x
.L2:
    rep #$30
    rts
