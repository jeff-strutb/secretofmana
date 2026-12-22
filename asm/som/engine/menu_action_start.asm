; Starting on the field what was chosen in the ring menu: an item, a spell, another weapon.

; @routine C1:DB6B MenuActionStart
; WHAT IT DOES: Does what the ring menu ended with.
; HOW: $19F0 says what: 0 an item, 1 magic, 2 other weapons for the heroes whose bits are set in $19F2,
; $C0 opens a menu with windows. Everything else is nothing.
; WAITS: as the menu or the loading of the pictures does.
; Entry: nothing. Exit: nothing.
    %at($C1DB6B, $C1DB6B)
MenuActionStart:
    sep #$20
    lda.w menu_action
    bpl .L2
    cmp.b #$C0
    bne .L1
    stz.w text_status
    jmp.w ScreenAfterMenu
.L1:
    rts
.L2:
    bne .L3
    bra MenuActionItem
.L3:
    cmp.b #$01
    bne .L4
    brl MenuActionMagic
.L4:
    cmp.b #$02
    beq .L5
    rts
.L5:
    lda.w menu_action_who
    lsr a
    bcc .L6
    lda.b #$00
    jsr.w MenuActionShowWeapon
.L6:
    sep #$20
    lda.w menu_action_who
    and.b #$02
    beq .L7
    jsr.w MenuActionShowWeapon
.L7:
    sep #$20
    lda.w menu_action_who
    and.b #$04
    bne MenuActionShowWeapon
    rts

; @routine C1:DBAE MenuActionShowWeapon
; WHAT IT DOES: Loads the look of a hero who was given another weapon.
; HOW: Only while he is not busy ($060); his own colours go back to those of the kind. A busy hero gets
; nothing here.
; WAITS: as the loading does.
; Entry: a twice the hero's number. Exit: nothing.
    %at($C1DBAE, $C1DBAE)
MenuActionShowWeapon:
    xba
    lda.b #$00
    rep #$30
    tax
    sep #$20
    lda.w object_effect,x
    bne .L1
    stz.w object_colours,x
    stz.w part_cycle_flags,x
    jsl low(ObjectLoadLookFar)
.L1:
    rts

; @routine C1:DBC6 MenuActionItem
; WHAT IT DOES: Uses the item chosen in the ring menu.
; HOW: Item 7, the drum that calls the flying creature, is done here: the hero who beats it is brought to
; rest and gets its picture, 64 bytes from D4:2850, the heroes stand still, the frame counter gets a certain
; place in its round, and the event for the place on the world ($0C00 and the number in $DC) is started.
; The other items go to the hero they are for.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C1DBC6, $C1DBC6)
MenuActionItem:
    lda.w menu_action_what
    cmp.b #$07
    bne .L1
    lda.w menu_action_who
    and.b #$03
    asl a
    xba
    lda.b #$00
    tax
    stx.b object_now
    jsr.w ObjectBringToRest
    lda.b #$7F
    sta.w object_effect_colours,x
    stz.w part_cycle_flags,x
    lda.b #$05
    sta.w object_set_animation,x
    stz.w object_new_frame,x
    stz.w object_held_pieces,x
    stz.w object_speed_x
    stz.w object_speed_y
    stz.w girl_speed_x
    stz.w girl_speed_y
    stz.w sprite_child_speed_x
    stz.w sprite_child_speed_y
    lda.b frame_counter
    and.b #$1F
    ora.b #$20
    sta.b frame_counter
    jsr.w EffectColoursOfEffect
    rep #$30
    lda.w #$0040
    sta.b scratch_i
    lda.w #$0000
    sta.b scratch_a
    ldy.w #$2850
    lda.w #$00D4
    jsl low(ObjectTilesUnpack)
    rep #$20
    lda.b map_number
    and.w #$00FF
    ora.w #$0C00
    jsl low(EventStartFar)
    rts
.L1:
    phx
    jsr.w MenuActionGiveItem
    plx
    rts

; @routine C1:DC38 MenuActionMagic
; WHAT IT DOES: Lets the hero chosen in the ring menu begin his spell.
; HOW: Nothing if bit 7 of his number in $19F1 is set.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1DC38, $C1DC38)
MenuActionMagic:
    lda.w menu_action_what
    bpl .L1
    rts
.L1:
    and.b #$03
    asl a
    xba
    lda.b #$00
    tax
    jmp.w MagicSpellGather

; @routine C1:DC48 MenuActionGiveItem
; WHAT IT DOES: Begins the use of an item on a hero.
; HOW: Only if he is not busy. The item's number goes to $121 of his record and the record of the hero
; who uses it to $10C, then the item's picture and its colours are loaded by its 16-byte entry.
; WAITS: as the loading does.
; Entry: nothing. Exit: nothing.
    %at($C1DC48, $C1DC48)
MenuActionGiveItem:
    lda.w menu_action_target
    and.b #$03
    asl a
    xba
    lda.b #$00
    tay
    sep #$20
    lda.w object_effect,y
    beq .L1
    rts
.L1:
    lda.b #$00
    sta.w shot_kind,y
    sta.w object_spell_waits,y
    lda.w menu_action_what
    sta.w object_used_item,y
    lda.w menu_action_who
    and.b #$03
    asl a
    xba
    lda.b #$00
    rep #$20
    sta.w object_spell_caster,y
    lda.w menu_action_what
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    tax
    phx
    phy
    jsr.w EffectPictureOfItem
    ply
    plx
    jsl low(EffectBeginOnTarget)
    jmp.w EffectColoursOfEffect
