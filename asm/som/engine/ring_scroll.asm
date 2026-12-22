; Scrolling the map so that there is room: for the ring menu, and at the game's opening.

; @routine C0:BEFC MenuOpenRingOverMap
; WHAT IT DOES: Opens the ring menu of a hero and goes back to the map after it.
; HOW: A hero who is busy has none. The map is scrolled down as far as the heroes
; need room above them, the sprites are drawn and ordered once more, and after
; the menu they are emptied and the map is scrolled back, unless bit 2 of $E8 was
; set meanwhile.
; WAITS: for the vertical blank, and as long as the menu is open.
; Entry: x the record of the hero whose player asked, y that of the hero whose
; ring it is. Exit: nothing.
    %at($C0BEFC, $C0BEFC)
MenuOpenRingOverMap:
    sep #$20
    phx
    phy
    plx
    phx
    lda.l object_deed,x
    ora.l object_effect,x
    beq .L1
    plx
    ply
    rts
.L1:
    stx.b led_hero
    lda.b #$01
    tsb.b blank_wanted
.L2:
    bit.b blank_wanted
    bne .L2
    clc
    jsr.w MapScrollForRing
    jsr.w ObjectDrawForMenu
    rep #$10
    ply
    plx
    jsl low(MenuOpenRing)
    jsr.w SpriteTableClear
    sep #$20
    lda.b #$04
    bit.b map_arrival_kind
    bne .L3
    sec
    brl MapScrollForRing
.L3:
    rts

; @routine C0:BFA2 MapScrollForRing
; WHAT IT DOES: Scrolls the map down until the heroes have room for the ring menu,
; or back again.
; HOW: The highest line of the hero concerned and of those nobody leads should be
; 100 or more; what is missing, 28 dots at most, is kept at $1F and scrolled in
; one step below 15 dots and in two steps from there on. Back it goes by the same
; number.
; WAITS: for the vertical blank after each step.
; Entry: x the hero's record, carry clear to make room, set to go back. Exit:
; nothing.
    %at($C0BFA2, $C0BFA2)
MapScrollForRing:
    sep #$20
    bcs .L7
    lda.l object_screen_y,x
    sta.b work_p
    lda.l object_state
    beq .L1
    bmi .L1
    lda.l object_player
    bne .L1
    lda.l object_screen_y
    cmp.b work_p
    bcs .L1
    sta.b work_p
.L1:
    lda.l girl_state
    beq .L2
    bmi .L2
    lda.l girl_player
    bne .L2
    lda.l girl_screen_y
    cmp.b work_p
    bcs .L2
    sta.b work_p
.L2:
    lda.l sprite_child_state
    beq .L3
    bmi .L3
    lda.l sprite_child_player
    bne .L3
    lda.l sprite_child_screen_y
    cmp.b work_p
    bcs .L3
    sta.b work_p
.L3:
    lda.b work_p
    cmp.b #$64
    bcc .L4
    lda.b #$00
    sta.b work_p
    clc
    rts
.L4:
    lda.b #$64
    sec
    sbc.b work_p
    cmp.b #$1C
    bcc .L5
    lda.b #$1C
.L5:
    sta.b work_p
    cmp.b #$0F
    bcs .L6
    ora.b #$80
    bra MapScrollDownAndShow
.L6:
    lda.b #$8E
    jsr.w MapScrollDownAndShow
    lda.b work_p
    sec
    sbc.b #$0E
    ora.b #$80
    brl MapScrollDownAndShow
.L7:
    lda.b work_p
    bne .L8
    rts
.L8:
    cmp.b #$0F
    bcc MapScrollDownAndShow
    lda.b #$0E
    jsr.w MapScrollDownAndShow
    lda.b work_p
    sec
    sbc.b #$0E

; @routine C0:C037 MapScrollDownAndShow
; WHAT IT DOES: Scrolls the map up or down by one step and shows it.
; HOW: The step goes to $86; new rows are fetched, the objects are drawn and the
; sprites left over are hidden.
; WAITS: for the vertical blank.
; Entry: a the dots, bit 7 for upwards. Exit: nothing.
    %at($C0C037, $C0C037)
MapScrollDownAndShow:
    sta.b scroll_step_y
    stz.b scroll_step_x
    jsr.w MapScrollFirstLeadsDoor
    jsr.w MapScrollFindEdges
    jsr.w SpriteBeginFrame
    jsr.w ObjectDrawAll
    jsr.w SpriteHideLeftOver
    jsr.w SpriteBeginFrame
    sep #$20
    lda.b #$01
    sta.b blank_wanted
.L1:
    bit.b blank_wanted
    bne .L1
    sec
    rts

; @routine C0:C059 MapScrollAtOpening
; WHAT IT DOES: Behind the game's logo, moves the picture 1024 dots to the left, on
; to the next part of the opening scene.
; HOW: Only for the door number $80FF. The heroes are put 1024 dots further left
; and the map follows in 128 steps of 8 dots, with the heroes kept hidden.
; WAITS: for the vertical blank, 128 times.
; Entry: nothing. Exit: nothing.
    %at($C0C059, $C0C059)
MapScrollAtOpening:
    sep #$20
    lda.w door_number+1
    eor.b #$80
    bne .L1
    lda.w door_number
    cmp.b #$FF
    beq .L2
.L1:
    rts
.L2:
    jsl low(PartyShiftLeft)
    sep #$20
    lda.b #$80
    sta.b work_p
.L3:
    lda.b #$88
    sta.b scroll_step_x
    stz.b scroll_step_y
    jsr.w MapScrollFirstLeadsDoor
    jsr.w MapScrollFindEdges
    jsr.w SpriteBeginFrame
    jsr.w ObjectDrawAll
    jsr.w SpriteHideLeftOver
    sep #$20
    lda.b #$08
    sta.l object_hidden
    sta.l girl_hidden
    sta.l sprite_child_hidden
    lda.b #$01
    sta.b blank_wanted
.L4:
    bit.b blank_wanted
    bne .L4
    dec.b work_p
    bne .L3
    sep #$30
    rts
