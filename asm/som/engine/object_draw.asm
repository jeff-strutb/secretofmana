; Drawing all objects into the sprite table, in the order in which they cover each other.

; @routine C0:E324 SpritePutPiecesFar
; WHAT IT DOES: Door for other banks to the routine that puts pieces of a picture
; into the sprite table.
; HOW: A call and a far return.
; WAITS: no.
; Entry: x the address of the pieces in bank 7E, their number in $02, the origin
; in $04 and $06. Exit: nothing.
    %at($C0E324, $C0E324)
SpritePutPiecesFar:
    jsr.w SpritePutPieces
    rtl

; @routine C0:E328 ObjectDrawForMenuFar
; WHAT IT DOES: Door for other banks to the drawing of the objects behind a menu.
; HOW: A call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0E328, $C0E328)
ObjectDrawForMenuFar:
    jsr.w ObjectDrawForMenu
    rtl

; @routine C0:E32C ObjectDrawForMenu
; WHAT IT DOES: Draws the objects once more, leaving the first 64 sprites free.
; HOW: Sets $ED to $40 for the time, so that nothing held is drawn, and starts
; the sprite table at sprite 64.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0E32C, $C0E32C)
ObjectDrawForMenu:
    sep #$20
    lda.b map_has_fights
    pha
    lda.b #$40
    sta.b map_has_fights
    jsr.w SpriteTableClear
    sep #$20
    lda.b #$01
    sta.b sprite_next+1
    stz.b sprite_next
    lda.b #$10
    sta.b sprite_high_byte
    lda.b #$01
    sta.b sprite_high_bit
    jsr.w ObjectDrawAll
    sep #$20
    pla
    sta.b map_has_fights
    rts

; @routine C0:E351 SpriteTableClearFar
; WHAT IT DOES: Door for other banks to the clearing of the sprite table.
; HOW: A call and a far return.
; WAITS: no.
; Entry: nothing. Exit: a as the routine leaves it.
    %at($C0E351, $C0E351)
SpriteTableClearFar:
    jsr.w SpriteTableClear
    rtl

; @routine C0:E355 SpriteTableClear
; WHAT IT DOES: Empties the sprite table and sorts the objects for drawing.
; HOW: All 128 sprites go to line 224, below the picture. The table of ninth x
; bits is cleared, and $20 bytes more behind it. The first free sprite is number
; 0. The bit for the first sprite is stored as 0, although 1 had been loaded for
; it. The sorting follows.
; WAITS: no.
; Entry: nothing. Exit: a and x as the sorting leaves them.
    %at($C0E355, $C0E355)
SpriteTableClear:
    rep #$30
    ldx.w #$0000
    lda.w #$E0FF
.L1:
    sta.w sprite_table,x
    inx
    inx
    inx
    inx
    cpx.w #$0200
    bcc .L1
    sep #$30
    ldx.b #$3F
    lda.b #$00
.L2:
    sta.w sprite_high_table,x
    dex
    bpl .L2
    stz.b sprite_next
    stz.b sprite_next+1
    stz.b sprite_high_byte
    lda.b #$01
    stz.b sprite_high_bit
    jmp.w ObjectSortDrawOrder

; @routine C0:E382 ObjectCountHidden
; WHAT IT DOES: Counts down the time for which an object is hidden.
; HOW: By two each time; at 0 or below the object is drawn again.
; WAITS: no.
; Entry: a the count, x the record's offset. Exit: carry set while it is hidden.
    %at($C0E382, $C0E382)
ObjectCountHidden:
    dec a
    dec a
    sta.w object_hidden,x
    bmi .L1
    cmp.b #$01
    rts
.L1:
    clc
    rts

; @routine C0:E38E ObjectDrawAll
; WHAT IT DOES: Draws the heroes' icons and all objects into the sprite table.
; HOW: The sprites that come first cover the others, so each list is gone through
; from its end, where the objects lowest on the screen are; the objects of the
; upper plane come before the others. A boss in play (bit 7 of $5C) has a
; routine of its own afterwards.
; WAITS: no.
; Entry: the lists sorted. Exit: y as the last loop or the boss's routine leaves
; it.
    %at($C0E38E, $C0E38E)
ObjectDrawAll:
    jsl low(ScreenIconsDrawFar)
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$10
    ldy.w draw_list_1_bytes
    beq .L2
    dey
    dey
.L1:
    ldx.w draw_list_1,y
    phy
    jsr.w ObjectDraw
    ply
    dey
    dey
    bpl .L1
.L2:
    ldy.w draw_list_0_bytes
    beq .L4
    dey
    dey
.L3:
    ldx.w draw_list_0,y
    phy
    jsr.w ObjectDraw
    ply
    dey
    dey
    bpl .L3
.L4:
    sep #$20
    bit.b boss_flags
    bpl .L5
    rep #$20
    jsl ActorDoorStepBetween
.L5:
    plb
    rts

; @routine C0:E3CF ObjectDraw
; WHAT IT DOES: Draws one object: its body, what it holds and its shadow.
; HOW: While a boss is in play the records behind the heroes belong to bank C2,
; which draws them; the first three of them may have a held picture of their own
; before that. All others are drawn here, unless bit 7 of their state is set.
; WAITS: no.
; Entry: a is not used, x the record's offset. Exit: a the last byte worked on.
    %at($C0E3CF, $C0E3CF)
ObjectDraw:
    sep #$20
    stx.b object_now
    cpx.w #$0600
    bcc .L2
    bit.b boss_flags
    bpl .L2
    lda.w object_state,x
    beq .L3
    cpx.w #$0C00
    bcs .L1
    lda.w object_effect,x
    beq .L1
    phx
    jsr.w ObjectDrawHeldAndBody
    plx
.L1:
    rep #$20
    txa
    sec
    sbc.w #$0600
    lsr a
    xba
    jsl ActorDoorShowOne
    rts
.L2:
    lda.w object_state,x
    bne .L4
.L3:
    rts
.L4:
    bmi .L3
    phx
    jsr.w ObjectDrawPlaced
    plx
    brl SpritePutShadow

; @routine C0:E40E ObjectDrawPlaced
; WHAT IT DOES: Works out where an object is on the screen, then draws its body
; and what it holds.
; HOW: The place on the map less that of the layer it is on. A hidden object
; stops here. In the flags at $0E bit 7 hides it too, and bits 0 and 1 make it
; tremble sideways and up and down in every second frame until the count at $39
; has run out. The effects of its condition ($61) are drawn unless a menu is
; open.
; WAITS: no.
; Entry: x the record's offset. Exit: nothing.
    %at($C0E40E, $C0E40E)
ObjectDrawPlaced:
    sep #$20
    lda.w object_plane,x
    bpl .L2
    rep #$20
    lda.w object_x,x
    sec
    sbc.b map_second_scroll_x
    sta.w object_screen_x,x
    bcs .L1
    adc.b map_wrap_width
    cmp.w #$0180
    bcs .L1
    sta.w object_screen_x,x
.L1:
    lda.w object_y,x
    sec
    sbc.b map_second_scroll_y
    sta.w object_screen_y,x
    bcs .L4
    adc.b map_wrap_height
    cmp.w #$0140
    bcs .L4
    sta.w object_screen_y,x
    bra .L4
.L2:
    rep #$20
    lda.w object_x,x
    sec
    sbc.b map_scroll_x
    sta.w object_screen_x,x
    bcs .L3
    adc.b map_wrap_width
    cmp.w #$0180
    bcs .L3
    sta.w object_screen_x,x
.L3:
    lda.w object_y,x
    sec
    sbc.b map_scroll_y
    sta.w object_screen_y,x
    bcs .L4
    adc.b map_wrap_height
    cmp.w #$0140
    bcs .L4
    sta.w object_screen_y,x
.L4:
    sep #$20
    lda.w object_hidden,x
    beq .L6
    jsr.w ObjectCountHidden
    bcc .L6
.L5:
    rts
.L6:
    lda.w object_look_flags,x
    beq .L8
    asl a
    bcs .L5
    and.b #$06
    beq .L8
    dec.w object_tremble_time,x
    bne .L7
    lda.w object_look_flags,x
    and.b #$F0
    sta.w object_look_flags,x
    bra .L8
.L7:
    lda.b frame_counter
    lsr a
    bcs .L8
    lda.w object_look_flags,x
    pha
    and.b #$01
    eor.w object_screen_x,x
    sta.w object_screen_x,x
    pla
    and.b #$02
    lsr a
    eor.w object_screen_y,x
    sta.w object_screen_y,x
.L8:
    sep #$20
    lda.w object_missiles_fly,x
    beq ObjectDrawHeldAndBody
    bit.b map_has_fights
    bvs ObjectDrawHeldAndBody
    jsl low(WeaponMissilesDraw)

; @routine C0:E4C1 ObjectDrawHeldAndBody
; WHAT IT DOES: Draws an object's body together with what it holds, throws or
; casts, in the order in which they cover each other.
; HOW: The body alone when there are no pieces, when a menu is open, for objects
; behind the heroes unless bit 7 of $ED is set, and with certain conditions
; ($C5 at $191 of the record). A weapon in the hand ($60 is 0 or $20, or $2F is
; set) is drawn before or after the body by bit 7 of $24. Other actions have a
; place of their own at $118 and $11A: seen from the object, from another whose
; record is at $10C, or on the screen itself, by bits 5 and 4 of $28. $E0 and
; some later steps of an action are left to routines of their own. Bit 5 of $0E
; leaves it out in every second frame.
; WAITS: no.
; Entry: x the record's offset, the same in $14. Exit: nothing.
    %at($C0E4C1, $C0E4C1)
ObjectDrawHeldAndBody:
    sep #$20
    lda.w object_held_pieces,x
    and.b #$0F
    sta.b scratch_c
    beq .L1
    bit.b map_has_fights
    bmi .L2
    bvs .L1
    cpx.w #$0600
    bcs .L1
    lda.w object_set_animation,x
    bne .L8
    lda.w object_effect,x
    bne .L3
    lda.w actor_condition_now+1,x
    bit.b #$C5
    bne .L8
.L1:
    brl SpritePutBodyUnlessDone
.L2:
    lda.w object_effect,x
    beq .L8
.L3:
    cmp.b #$E0
    bne .L4
    jmp.w SpritePutHeldParts
.L4:
    cmp.b #$20
    beq .L8
    cmp.b #$40
    beq .L7
    cmp.b #$80
    beq .L7
    lda.w object_look_flags,x
    bit.b #$20
    beq .L5
    lda.b frame_counter
    lsr a
    bcc .L5
    bcs .L1
.L5:
    lda.w shot_kind,x
    cmp.b #$05
    bcc .L6
    bit.w object_held_motion,x
    bvc .L6
    brl SpritePutHeldFlipped
.L6:
    lda.w object_flags,x
    bit.b #$20
    bne .L10
.L7:
    rep #$20
    lda.w object_free_x,x
    clc
    adc.w object_screen_x,x
    sta.b scratch_e
    lda.w object_height,x
    and.w #$007F
    clc
    adc.w object_lift,x
    eor.w #$FFFF
    sec
    adc.w object_free_y,x
    adc.w object_screen_y,x
    sta.b scratch_g
    txa
    ora.w #$E0D0
    tax
    jsr.w SpritePutPieces
    brl SpritePutBodyUnlessDone
.L8:
    lda.w object_held_form,x
    bpl .L9
    rep #$20
    txa
    ora.w #$E0D0
    tay
    jsr.w SpritePutPiecesAtObject
    brl SpritePutObjectBody
.L9:
    jsr.w SpritePutObjectBody
    rep #$20
    ldx.b object_now
    lda.w object_held_pieces,x
    and.w #$000F
    sta.b scratch_c
    txa
    ora.w #$E0D0
    tay
    brl SpritePutPiecesAtObject
.L10:
    bit.b #$10
    beq .L11
    rep #$20
    ldy.w object_spell_caster,x
    lda.w object_free_x,x
    clc
    adc.w object_screen_x,y
    sta.b scratch_e
    lda.w object_height,y
    and.w #$007F
    clc
    adc.w object_lift,y
    eor.w #$FFFF
    sec
    adc.w object_free_y,x
    adc.w object_screen_y,y
    sta.b scratch_g
    txa
    ora.w #$E0D0
    tax
    jsr.w SpritePutPieces
    brl SpritePutBodyUnlessDone
.L11:
    rep #$20
    lda.w object_free_x,x
    clc
    adc.w #$0080
    sta.b scratch_e
    lda.w object_free_y,x
    clc
    adc.w #$0070
    sta.b scratch_g
    txa
    ora.w #$E0D0
    tax
    jsr.w SpritePutPieces
    brl SpritePutBodyUnlessDone
