; The three heroes as they come onto a map: where they stand, and how they walk in.

; @routine C1:DC8F PartyEnterMap
; WHAT IT DOES: Makes the three heroes ready for a map just loaded.
; HOW: The list of ready speeds comes into work RAM and two tables at $0C00 and $D000 are emptied. Each
; hero gets his room in the lists of tiles to send, his tiles and colours (with $98 as a mask), his place
; in the middle of the view, and the player who leads him. Then the ground under them is looked up, they
; begin to walk in, and those whom no player leads begin their scripts. On the map behind door 0 they
; are not shown.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1DC8F, $C1DC8F)
PartyEnterMap:
    jsl low(ObjectStepTableCopy)
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$CB00
    ldx.w #$03FE
.L1:
    sta.w hero_body_tile_lists,x
    dex
    dex
    bpl .L1
    ldx.w #$01FE
.L2:
    stz.w missile_kind,x
    dex
    dex
    bpl .L2
    rep #$20
    lda.w #$0C00
    sta.w object_body_tiles
    lda.w #$0C20
    sta.w girl_body_tiles
    lda.w #$0C40
    sta.w sprite_child_body_tiles
    lda.w #$0C60
    sta.w object_held_tiles
    lda.w #$0CB0
    sta.w girl_held_tiles
    lda.w #$0D00
    sta.w sprite_child_held_tiles
    lda.w #$23C0
    eor.b object_tiles_flip
    sta.w object_body_tile
    lda.w #$25C8
    eor.b object_tiles_flip
    sta.w girl_body_tile
    lda.w #$27E0
    eor.b object_tiles_flip
    sta.w sprite_child_body_tile
    lda.w #$0144
    eor.b object_tiles_flip
    sta.w object_held_tile
    lda.w #$0168
    eor.b object_tiles_flip
    sta.w girl_held_tile
    lda.w #$018C
    eor.b object_tiles_flip
    sta.w sprite_child_held_tile
    jsr.w PartySetColourPlaces
    ldx.w #$0000
    jsr.w PartyPlaceHero
    ldx.w #$0200
    jsr.w PartyPlaceHero
    ldx.w #$0400
    jsr.w PartyPlaceHero
    sep #$20
    lda.b #$08
    sta.w hero_unread_number
    lda.b #$04
    sta.w girl_unread_number
    lda.b #$00
    sta.w sprite_child_unread_number
    lda.b #$01
    jsr.w PartyPlayerOfHero
    sta.w object_player
    lda.b #$02
    jsr.w PartyPlayerOfHero
    sta.w girl_player
    lda.b #$04
    jsr.w PartyPlayerOfHero
    sta.w sprite_child_player
    jsr.w ObjectLookUpGroundParty
    jsr.w PartyWalkIn
    jsr.w PartyStartScripts
    rep #$20
    lda.w door_number
    bne .L3
    sep #$20
    lda.b #$80
    sta.w object_look_flags
    sta.w girl_look_flags
    sta.w sprite_child_look_flags
.L3:
    plb
    rtl

; @routine C1:DD66 PartyWalkIn
; WHAT IT DOES: Starts the heroes' first steps on a map, by the way they came.
; HOW: $E1 is the way of the door: 0 no steps, 1 to 4 in from an edge of the view, 5 and more only some
; steps. The edge follows from the direction, given in $E0 or else the one the leader faces. If one of
; the low two bits of $E8 is set instead, all are held for a while and the two who follow step aside to
; the left, one behind the other.
; WAITS: no.
; Entry: a its high byte handed through. Exit: a, only the high byte of which counts.
    %at($C1DD66, $C1DD66)
PartyWalkIn:
    sep #$20
    rep #$10
    ldx.b led_hero
    lda.b map_arrival_kind
    and.b #$03
    bne .L10
    lda.b map_walk_way
    bne .L1
    rts
.L1:
    pha
    lda.b #$20
    sta.b leave_state
    pla
    cmp.b #$05
    bcs .L9
    lda.b leave_way_and_facing
    bmi .L2
    lda.w object_facing,x
    bmi .L8
    beq .L3
    lsr a
    bcs .L5
    bcc .L7
.L2:
    and.b #$60
    bne .L4
.L3:
    brl PartyWalkInBottom
.L4:
    cmp.b #$20
    bne .L6
.L5:
    brl PartyWalkInTop
.L6:
    cmp.b #$40
    bne .L8
.L7:
    brl PartyWalkInLeft
.L8:
    brl PartyWalkInRight
.L9:
    brl PartyWalkInSteps
.L10:
    and.b #$02
    bne .L11
    lda.b #$28
    bra .L12
.L11:
    lda.b #$A8
.L12:
    sta.w object_hidden
    sta.w girl_hidden
    sta.w sprite_child_hidden
    lda.b led_hero+1
    beq .L14
    cmp.b #$02
    beq .L13
    lda.b #$82
    sta.w girl_speed_x
    sta.w object_speed_x
    lda.b #$08
    sta.w object_stun
    lda.b #$12
    sta.w girl_stun
    rts
.L13:
    lda.b #$82
    sta.w sprite_child_speed_x
    sta.w object_speed_x
    lda.b #$08
    sta.w object_stun
    lda.b #$12
    sta.w sprite_child_stun
    rts
.L14:
    lda.b #$82
    sta.w girl_speed_x
    sta.w sprite_child_speed_x
    lda.b #$08
    sta.w sprite_child_stun
    lda.b #$12
    sta.w girl_stun
    rts

; @routine C1:DE00 PartyStartScripts
; WHAT IT DOES: Starts the scripts of the heroes whom no player leads.
; HOW: One hero after the other.
; WAITS: no.
; Entry: a its high byte handed through. Exit: nothing.
    %at($C1DE00, $C1DE00)
PartyStartScripts:
    rep #$10
    ldx.w #$0000
    jsr.w PartyStartScript
    ldx.w #$0200
    jsr.w PartyStartScript
    ldx.w #$0400

; @routine C1:DE11 PartyStartScript
; WHAT IT DOES: Starts the script of one hero, if he is in play and no player leads him.
; HOW: The script goes by his kind.
; WAITS: no.
; Entry: a its high byte handed through, x the hero's record. Exit: a, only the high byte of which counts.
    %at($C1DE11, $C1DE11)
PartyStartScript:
    sep #$20
    lda.w object_state,x
    beq .L1
    bmi .L1
    lda.w object_player,x
    bne .L1
    lda.w object_body_kind,x
    jsl ActorDoorScriptStart
.L1:
    rts

; @routine C1:DE27 PartyWalkInSteps
; WHAT IT DOES: Lets all heroes take 12 frames of steps where they stand.
; HOW: By the way of the door: 11 up, 12 down, 13 down to the left, 14 up to the right, 15 down to the
; right, the others up to the left. The word is the speed across in the low byte and down in the high one.
; WAITS: no.
; Entry: a the way, 5 or more. Exit: a, only the high byte of which counts: the speed down.
    %at($C1DE27, $C1DE27)
PartyWalkInSteps:
    rep #$10
    ldy.w #$8200
    cmp.b #$0B
    beq .L1
    ldy.w #$0200
    cmp.b #$0C
    beq .L1
    ldy.w #$0282
    cmp.b #$0D
    beq .L1
    ldy.w #$8202
    cmp.b #$0E
    beq .L1
    ldy.w #$0202
    cmp.b #$0F
    beq .L1
    ldy.w #$8282
.L1:
    rep #$20
    tya
    sta.w object_speed_x
    sta.w girl_speed_x
    sta.w sprite_child_speed_x
    sep #$20
    lda.b #$0C
    sta.w object_stun
    sta.w girl_stun
    sta.w sprite_child_stun
    rts

; @routine C1:DE69 PartyWalkInTop
; WHAT IT DOES: Lets the heroes walk in from the upper edge of the view, downwards.
; HOW: All get the view's upper line as their place down.
; WAITS: no.
; Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
    %at($C1DE69, $C1DE69)
PartyWalkInTop:
    rep #$10
    ldx.b led_hero
    lda.w object_plane,x
    asl a
    rep #$20
    lda.b map_scroll_y
    bcc .L1
    lda.b map_second_scroll_y
.L1:
    sta.w object_y
    sta.w girl_y
    sta.w sprite_child_y
    lda.w #$0200
    bra PartyWalkInStart

; @routine C1:DE87 PartyWalkInBottom
; WHAT IT DOES: Lets the heroes walk in from the lower edge of the view, upwards.
; HOW: All get the line 224 dots below the view's upper one, brought back onto the map.
; WAITS: no.
; Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
    %at($C1DE87, $C1DE87)
PartyWalkInBottom:
    rep #$10
    ldx.b led_hero
    lda.w object_plane,x
    asl a
    rep #$20
    lda.b map_scroll_y
    bcc .L1
    lda.b map_second_scroll_y
.L1:
    clc
    adc.w #$00E0
    cmp.b map_wrap_height
    bcc .L2
    sbc.b map_wrap_height
.L2:
    sta.w object_y
    sta.w girl_y
    sta.w sprite_child_y
    lda.w #$8200
    bra PartyWalkInStart

; @routine C1:DEAF PartyWalkInLeft
; WHAT IT DOES: Lets the heroes walk in from the left edge of the view, to the right.
; HOW: All get the view's left column as their place across.
; WAITS: no.
; Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
    %at($C1DEAF, $C1DEAF)
PartyWalkInLeft:
    rep #$10
    ldx.b led_hero
    lda.w object_plane,x
    asl a
    rep #$20
    lda.b map_scroll_x
    bcc .L1
    lda.b map_second_scroll_x
.L1:
    sta.w object_x
    sta.w girl_x
    sta.w sprite_child_x
    lda.w #$0002
    bra PartyWalkInStart

; @routine C1:DECD PartyWalkInRight
; WHAT IT DOES: Lets the heroes walk in from the right edge of the view, to the left.
; HOW: All get the column 256 dots right of the view's left one, brought back onto the map.
; WAITS: no.
; Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
    %at($C1DECD, $C1DECD)
PartyWalkInRight:
    rep #$10
    ldx.b led_hero
    lda.w object_plane,x
    asl a
    rep #$20
    lda.b map_scroll_x
    bcc .L1
    lda.b map_second_scroll_x
.L1:
    clc
    adc.w #$0100
    cmp.b map_wrap_width
    bcc .L2
    sbc.b map_wrap_width
.L2:
    sta.w object_x
    sta.w girl_x
    sta.w sprite_child_x
    lda.w #$0082

; @routine C1:DEF3 PartyWalkInStart
; WHAT IT DOES: Gives all heroes the speeds for walking in, for 36 frames.
; HOW: Writes the two speeds together and the frames in which they can not act.
; WAITS: no.
; Entry: a the speed across in the low byte, down in the high one. Exit: nothing.
    %at($C1DEF3, $C1DEF3)
PartyWalkInStart:
    sta.w object_speed_x
    sta.w girl_speed_x
    sta.w sprite_child_speed_x
    sep #$20
    lda.b #$24
    sta.w object_stun
    sta.w girl_stun
    sta.w sprite_child_stun
    rts

; @routine C1:DF0A PartyPlayerOfHero
; WHAT IT DOES: Which player leads a hero.
; HOW: Looks for the hero's bit in the three players' bytes.
; WAITS: no.
; Entry: a the hero's bit: 1, 2 or 4. Exit: a the player's bit, 0 for nobody.
    %at($C1DF0A, $C1DF0A)
PartyPlayerOfHero:
    bit.b player_hero_bits
    bne .L1
    bit.b player_hero_bits+1
    bne .L2
    bit.b player_hero_bits+2
    bne .L3
    lda.b #$00
    rts
.L1:
    lda.b #$01
    rts
.L2:
    lda.b #$02
    rts
.L3:
    lda.b #$04
    rts

; @routine C1:DF96 PartySetColourPlaces
; WHAT IT DOES: Says where in the palettes each hero's colours go.
; HOW: The body's 15 colours take a palette each from the second one on ($22, $42, $62), the few of the
; weapon five colours each in the first ($02, $0C, $16). While $98 is not 0, all of them lie in the upper
; four palettes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1DF96, $C1DF96)
PartySetColourPlaces:
    rep #$30
    lda.w #$0022
    ldy.b object_tiles_flip
    beq .L1
    eor.w #$0080
.L1:
    sta.w object_colours_at
    clc
    adc.w #$0020
    sta.w girl_colours_at
    clc
    adc.w #$0020
    sta.w sprite_child_colours_at
    lda.w #$0002
    ldy.b object_tiles_flip
    beq .L2
    eor.w #$0080
.L2:
    sta.w object_few_colours_at
    clc
    adc.w #$000A
    sta.w girl_few_colours_at
    clc
    adc.w #$000A
    sta.w sprite_child_few_colours_at
    rts

; @routine C1:E06F PartyPlaceHero
; WHAT IT DOES: Makes one hero's record ready for a new map and stands him in the middle of the view.
; HOW: His colours and the values of his kind are loaded and what he was doing is forgotten. With bit 7
; of $E0 set, bits 5 and 6 are the direction he faces (3 is to the left). The plane is bit 7 of $BF, or of
; $CD0A while bit 7 of $E8 is set. His place is 128 dots right of the view's corner and 114 below it.
; WAITS: no.
; Entry: x the hero's record. Exit: nothing.
    %at($C1E06F, $C1E06F)
PartyPlaceHero:
    jsr.w ObjectLoadColours
    jsr.w ObjectCopyKindValues
    jsl low(ObjectClearRecord)
    sep #$20
    stz.w object_set_animation,x
    stz.w actor_charge,x
    lda.b leave_way_and_facing
    bpl .L2
    asl a
    asl a
    rol a
    rol a
    and.b #$03
    cmp.b #$03
    bne .L1
    lda.b #$82
.L1:
    sta.w object_facing,x
.L2:
    sep #$20
    lda.b #$01
    sta.w object_body_pieces,x
    lda.b #$D2
    sta.w object_body_bank,x
    lda.b arrival_plane_or_entering
    bit.b map_arrival_kind
    bpl .L3
    lda.w return_plane
.L3:
    and.b #$80
    sta.w object_plane,x
    asl a
    rep #$20
    lda.b map_scroll_x
    ldy.b map_scroll_y
    bcc .L4
    lda.b map_second_scroll_x
    ldy.b map_second_scroll_y
.L4:
    clc
    adc.w #$0080
    cmp.b map_wrap_width
    bcc .L5
    sbc.b map_wrap_width
.L5:
    sta.w object_x,x
    tya
    clc
    adc.w #$0072
    cmp.b map_wrap_height
    bcc .L6
    sbc.b map_wrap_height
.L6:
    sta.w object_y,x
    rts
