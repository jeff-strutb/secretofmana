; What a change of an actor's condition does to its picture, to what it is doing and to the player who leads it.

; @routine C1:939C ObjectConditionChanged
; WHAT IT DOES: Shows what the fighting rules have changed about an actor: its shape, its colours, its ailments.
; HOW: Bit 0 of the changes: the actor has become another kind; its script starts again, the icons of the party are
; sent anew for a hero, then colours, values and shape are loaded. Bit 2: its look alone is loaded, with the
; colours of its kind. Bit 1: its ailments have changed, and Y has them. With bit 15 it is dead: it is brought to
; rest, a player who led it is taken out (his place in $D9 is cleared), and when no hero is in play and alive
; the led hero is forgotten and event $7FF starts. Bit 13 loads its colours again. While a hero has one of the
; ailments $4160 nobody leads him: his player's number waits in $E08C and his script starts again. When he has
; none left the number goes back to $E02C, if nobody else has him and the player still plays; then $D9 gets his bit.
; The ailments of the record count for that, not those in Y.
; WAITS: with bit 0 for a hero, until the vertical blank interrupt has cleared bit 1 of $EC.
; Entry: a the changes, its high byte passed along; x the actor's record; y ailments; the overflow flag. Exit: x the
; record; a, y and the flag as the last step leaves them.
    %at($C1939C, $C1939C)
ObjectConditionChanged:
    phy
    bit.b #$01
    beq .L2
    pha
    phx
    jsr.w ObjectClearAction
    sep #$20
    lda.w object_body_kind,x
    jsl ActorDoorScriptStart
    plx
    cpx.w #$0600
    bcs .L1
    phx
    phb
    lda.b #$00
    pha
    plb
    jsl low(ScreenIconsRefreshFar)
    plb
    rep #$10
    plx
.L1:
    jsr.w ObjectLoadColours
    jsr.w ObjectCopyKindValues
    jsl low(ObjectSetShapeFar)
    sep #$20
    pla
.L2:
    bit.b #$04
    beq .L3
    pha
    phx
    stz.w object_colours,x
    jsr.w ObjectClearAction
    jsl low(ObjectLoadLookFar)
    sep #$20
    plx
    pla
.L3:
    ply
    bit.b #$02
    bne .L5
.L4:
    rts
.L5:
    rep #$20
    tya
    sep #$20
    xba
    bpl .L14
    jsr.w ObjectClearAction
    cpx.w #$0600
    bcs .L6
    jsl low(PartyClearCharge)
.L6:
    lda.w actor_condition_now+1,x
    bpl .L9
    stz.w object_walking,x
    cpx.w #$0600
    bcs .L4
    lda.w object_player,x
    bne .L7
    lda.w object_player_waits,x
    beq .L9
.L7:
    stz.w object_player,x
    stz.w object_player_waits,x
    phx
    sep #$10
    dec a
    cmp.b #$03
    bcc .L8
    lda.b #$02
.L8:
    tax
    stz.b player_hero_bits,x
    jsl low(PartyJoinOrLeaveFar)
    rep #$10
    plx
.L9:
    lda.w object_state
    beq .L10
    bmi .L10
    lda.w actor_condition_now+1
    bpl .L13
.L10:
    lda.w girl_state
    beq .L11
    bmi .L11
    lda.w girl_condition+1
    bpl .L13
.L11:
    lda.w sprite_child_state
    beq .L12
    bmi .L12
    lda.w sprite_child_condition+1
    bpl .L13
.L12:
    phx
    rep #$20
    stz.b led_hero
    lda.w #$07FF
    jsl low(EventStartFar)
    rep #$10
    plx
.L13:
    rts
.L14:
    bit.b #$20
    beq .L15
    pha
    xba
    pha
    jsr.w ObjectLoadColours
    sep #$20
    pla
    xba
    pla
.L15:
    bit.b #$41
    bne .L16
    xba
    bit.b #$60
    beq .L25
.L16:
    cpx.w #$0600
    bcs .L18
    lda.w actor_condition_now+1,x
    bit.b #$41
    bne .L17
    lda.w actor_condition_now,x
    bit.b #$60
    beq .L20
.L17:
    lda.w object_player_waits,x
    bne .L18
    lda.w object_player,x
    bne .L19
.L18:
    rts
.L19:
    sta.w object_player_waits,x
    stz.w object_player,x
    stz.w object_order_done,x
    stz.w object_walk_length,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    phx
    lda.w object_body_kind,x
    jsl ActorDoorScriptStart
    plx
    rts
.L20:
    lda.w object_player_waits,x
    bne .L22
.L21:
    rts
.L22:
    stz.w object_player_waits,x
    sta.b scratch_a
    lda.w object_player,x
    bne .L21
    lda.b #$00
    xba
    lda.b scratch_a
    dec a
    cmp.b #$03
    bcc .L23
    lda.b #$02
.L23:
    tay
    lda.w player_hero_bits,y
    beq .L21
    lda.b scratch_a
    sta.w object_player,x
    stz.w object_slant,x
    phx
    pla
    pla
    bne .L24
    lda.b #$01
.L24:
    sta.w player_hero_bits,y
.L25:
    rts

; @routine C1:94EA ObjectClearAction
; WHAT IT DOES: Breaks off everything an actor does: movement, animation, blow, spell and the script's order.
; HOW: ObjectBringToRest first, then the fields of the animation, the held picture, the effect, the walk ordered
; and the time until it can act again are cleared.
; WAITS: no.
; Entry: a and y, passed along; x the actor's record. Exit: a the effect it was under in the low byte, y and the
; overflow flag as ObjectBringToRest leaves them.
    %at($C194EA, $C194EA)
ObjectClearAction:
    jsr.w ObjectBringToRest
    lda.w object_effect,x
    beq .L1
    sep #$20
.L1:
    stz.w object_deed,x
    stz.w object_animation,x
    stz.w object_held_pieces,x
    stz.w object_effect,x
    stz.w object_missiles_fly,x
    stz.w object_order_done,x
    stz.w object_walk_length,x
    stz.w object_stun,x
    rts
