; What wears off with time in an actor: ailments, magic, poison, the Mana Sword; and the players' pads.

; @routine C0:3C19 StatusTimers
; WHAT IT DOES: Counts everything in an actor that ends by itself.
; HOW: $E1B9 goes down each turn. When it reaches 0 for a dead character his look becomes $F1. The fall is
; looked at each turn, all other ailments and magic every fourth. With the first character the two
; timers of the Mana Magic on his sword are counted too. A cure that was tried and left an ailment
; behind is told in a message.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: Y as the last step leaves it.
    %at($C03C19, $C03C11)
StatusTimers:
    dec.w actor_look_timer,x
    bne .L1
    lda.w actor_condition_now+1,x
    bpl .L1
    lda.w actor_marks,x
    bpl .L1
    lda.b #$04
    ora.w actor_changes,x
    sta.w actor_changes,x
    lda.b #$F1
    sta.w actor_weapon_in_hand,x
.L1:
    jsr.w StatusFallAndDeath
    lda.w actor_look_timer,x
    and.b #$03
    bne .L4
    jsr.w StatusTimerAilments
    jsr.w StatusTimerConfusion
    jsr.w StatusTimerBits3And4
    jsr.w StatusTimerPoison
    jsr.w StatusTimerMagic
    lda.b rules_second_number
    bne .L3
    lda.w mana_magic_timers+1
    beq .L2
    dec.w mana_magic_timers+1
    bne .L2
    jsr.w StatusManaSwordEnds
.L2:
    lda.w mana_magic_timers
    beq .L3
    dec.w mana_magic_timers
    bne .L3
    jsr.w StatusManaSwordEnds
.L3:
    lda.w actor_shields,x
    bit.b #$04
    beq .L4
    and.b #$FB
    sta.w actor_shields,x
    rep #$20
    lda.w actor_condition_now,x
    sep #$20
    beq .L4
    jsl TextSayRecoveryFailed
    ldx.b rules_second
.L4:
    rts

; @routine C0:3C88 StatusManaSwordEnds
; WHAT IT DOES: The Mana Magic on the hero's sword ends: he gets the weapon back that he had before.
; HOW: Puts the kept number back in the first character's record, works his look and values out anew and
; says in a message that the magic has faded.
; WAITS: no.
; Entry: the actor record's offset. Exit: X, the offset, and Y, the message's.
    %at($C03C88, $C03C80)
StatusManaSwordEnds:
    lda.w hero_weapon_kept
    sta.w actor_first_weapon
    jsl StatusLookSetHeldFar
    lda.w actor_changes,x
    ora.b #$04
    sta.w actor_changes,x
    jsl StatusActorUpdate
    jsl TextSayMagicFaded
    ldx.b rules_second
    rts

; @routine C0:3CA5 StatusFallAndDeath
; WHAT IT DOES: Lets an actor get up again after a fall, and settles that one without hit points is dead.
; HOW: Bits 0 and 1 of $E190 mean that the actor is down. While they are set $E1B4 is counted; it waits at
; its end while a number is still to be shown. Then they are cleared, and an actor without hit points is
; dead. One that is not down dies at once: an enemy keeps only the bits of death and of the fall, and its
; end is dealt with; a character's act is $2F, and the party's points have changed.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the hit points if
; they were looked at last.
    %at($C03CA5, $C03C9D)
StatusFallAndDeath:
    lda.w actor_condition_now,x
    bit.b #$03
    beq .L5
    dec.w actor_ailment_timers+2,x
    bne .L4
    lda.w actor_show_number,x
    beq .L1
    inc.w actor_ailment_timers+2,x
    rts
.L1:
    lda.w actor_condition_now,x
    and.b #$FC
    sta.w actor_condition_now,x
    ldy.w object_hit_points,x
    bne .L4
    lda.w actor_marks,x
    bpl .L3
.L2:
    lda.b #$2F
    sta.w actor_act,x
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
.L3:
    lda.b #$80
    sta.w actor_condition_now+1,x
.L4:
    rts
.L5:
    lda.w actor_marks,x
    bpl .L6
    lda.w actor_condition_now+1,x
    bmi .L4
    ldy.w object_hit_points,x
    beq .L2
    rts
.L6:
    lda.w actor_condition_now+1,x
    bmi .L4
    ldy.w object_hit_points,x
    bne .L4
    lda.b #$80
    sta.w actor_condition_now+1,x
    lda.w actor_changes,x
    ora.b #$02
    sta.w actor_changes,x
    rep #$20
    lda.w #$0000
    sta.w actor_condition_in_force,x
    sta.w actor_condition_before,x
    lda.w actor_condition_now,x
    and.w #$8003
    sta.w actor_condition_now,x
    jsr.w StatusActorDies
    rts

; @routine C0:3D1C StatusTimerAilments
; WHAT IT DOES: Counts the time of the ailments in bits 1 to 6 of $E190.
; HOW: $E1B2 is their common timer; at its end bits 2 to 6 are cleared.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C03D1C, $C03D14)
StatusTimerAilments:
    lda.w actor_condition_now,x
    bit.b #$7E
    beq .L1
    dec.w actor_ailment_timers,x
    bne .L1
    lda.w actor_condition_now,x
    and.b #$83
    sta.w actor_condition_now,x
.L1:
    rts

; @routine C0:3D31 StatusTimerConfusion
; WHAT IT DOES: Counts the time of the ailments in bit 7 of $E190 and bit 0 of $E191; the first is the one
; that turns a player's directions round.
; HOW: $E1B3 is their common timer; at its end both are cleared.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C03D31, $C03D29)
StatusTimerConfusion:
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$0180
    sep #$20
    beq .L1
    dec.w actor_ailment_timers+1,x
    bne .L1
    rep #$20
    and.w #$FE7F
    sta.w actor_condition_now,x
    sep #$20
.L1:
    rts

; @routine C0:3D4D StatusTimerBits3And4
; WHAT IT DOES: Counts the time of the ailments in bits 3 and 4 of $E191.
; HOW: $E1B5 is their common timer; at its end both are cleared.
; WAITS: no.
; Entry: the actor record's offset. Exit: nothing.
    %at($C03D4D, $C03D45)
StatusTimerBits3And4:
    lda.w actor_condition_now+1,x
    bit.b #$18
    beq .L1
    dec.w actor_ailment_timers+3,x
    bne .L1
    and.b #$E7
    sta.w actor_condition_now+1,x
.L1:
    rts

; @routine C0:3D5F StatusTimerPoison
; WHAT IT DOES: Takes a hit point at a time from an actor with one of the ailments in bits 5 and 6 of $E191.
; HOW: $E1B6 is their common timer. Each time one point goes, with a sound, but never the last one: at one
; point left, or at the timer's end, the ailments are cleared.
; WAITS: as the sound code does.
; Entry: the actor record's offset. Exit: nothing.
    %at($C03D5F, $C03D57)
StatusTimerPoison:
    lda.w actor_condition_now+1,x
    bit.b #$60
    beq .L1
    dec.w actor_ailment_timers+4,x
    beq .L2
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    rep #$20
    lda.w object_hit_points,x
    beq .L2
    dec a
    beq .L2
    sta.w object_hit_points,x
    sep #$20
    lda.b #$39
    jsr.w StatusPlaySound
.L1:
    rts
.L2:
    sep #$20
    lda.w actor_condition_now+1,x
    and.b #$9F
    sta.w actor_condition_now+1,x
    rts

; @routine C0:3D91 StatusTimerMagic
; WHAT IT DOES: Counts the time of the four kinds of magic that raise or lower an actor's values.
; HOW: Each kind has two bits in $E1B0 and a timer. When the last of them has ended a message says that the
; magic has faded.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the message's if
; there was one.
    %at($C03D91, $C03D89)
StatusTimerMagic:
    lda.w actor_magic,x
    php
    bit.b #$03
    beq .L1
    dec.w actor_defence_magic_time,x
    bne .L1
    and.b #$FC
    sta.w actor_magic,x
.L1:
    bit.b #$0C
    beq .L2
    dec.w actor_evade_magic_time,x
    bne .L2
    and.b #$F3
    sta.w actor_magic,x
.L2:
    bit.b #$30
    beq .L3
    dec.w actor_hit_magic_time,x
    bne .L3
    and.b #$CF
    sta.w actor_magic,x
.L3:
    bit.b #$C0
    beq .L4
    dec.w actor_attack_magic_time,x
    bne .L4
    and.b #$3F
    sta.w actor_magic,x
.L4:
    plp
    beq .L5
    lda.w actor_magic,x
    bne .L5
    jsl TextSayMagicFaded
    ldx.b rules_second
.L5:
    rts

; @routine C0:3DDC StatusLeavePlaceMark
; WHAT IT DOES: Notices when a character has left the place that was marked for him.
; HOW: The mark holds within 12 dots of the place in each direction. Outside of that $CF03 is cleared and
; the character loses the flag that he has a mark.
; WAITS: no.
; Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the place's offset in
; its table if there was a mark.
    %at($C03DDC, $C03DD4)
StatusLeavePlaceMark:
    lda.w actor_shields,x
    bit.b #$20
    beq .L3
    lda.b #$00
    xba
    lda.b rules_second_number
    asl a
    asl a
    tay
    rep #$20
    lda.w marked_places,y
    clc
    adc.w #$000C
    sta.b rules_scratch
    sec
    sbc.w #$0018
    sta.b rules_scratch_second
    lda.w marked_places+2,y
    clc
    adc.w #$000C
    sta.b rules_scratch_third
    sec
    sbc.w #$0018
    sta.b rules_scratch_fourth
    lda.w object_x,x
    cmp.b rules_scratch
    bcs .L1
    cmp.b rules_scratch_second
    bcc .L1
    lda.w object_y,x
    cmp.b rules_scratch_third
    bcs .L1
    cmp.b rules_scratch_fourth
    bcc .L1
    bra .L2
.L1:
    sep #$20
    stz.w event_flags+3
    lda.w actor_shields,x
    and.b #$DF
    sta.w actor_shields,x
.L2:
    sep #$20
    ldx.b rules_second
.L3:
    rts

; @routine C0:3E35 StatusPlaceMark
; WHAT IT DOES: Marks the place where the character of the first active player stands.
; HOW: Takes the first of the three players who is active, finds his character from the bit 1, 2 or 4, sets
; the character's flag and keeps his place across and down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03E35, $C03E2D)
StatusPlaceMark:
    phd
    phb
    php
    rep #$30
    lda.w #$0300
    tcd
    sep #$20
    xba
    lda.w player_hero_bits
    bmi .L1
    lda.w player_hero_bits+1
    bmi .L1
    lda.w player_hero_bits+2
    bmi .L1
    jmp.w .L3
.L1:
    and.b #$0F
    dec a
    cmp.b #$03
    bne .L2
    dec a
.L2:
    sta.b rules_scratch
    asl a
    xba
    tax
    xba
    lda.w actor_shields,x
    ora.b #$20
    sta.w actor_shields,x
    lda.b rules_scratch
    asl a
    asl a
    tay
    rep #$20
    lda.w object_x,x
    sta.w marked_places,y
    lda.w object_y,x
    sta.w marked_places+2,y
.L3:
    plp
    plb
    pld
    rtl

; @routine C0:3F28 StatusPadsTurnFar
; WHAT IT DOES: Gives the players their controller setups, turned round for a confused character; the far
; way in.
; HOW: A call.
; WAITS: no.
; Entry: nothing. Exit: as StatusPadsTurn.
    %at($C03F28, $C03F27)
StatusPadsTurnFar:
    jsr.w StatusPadsTurn
    rtl

; @routine C0:3F2C StatusPadsTurn
; WHAT IT DOES: Gives the players their controller setups, turned round for a confused character.
; HOW: Copies the three setups the party has chosen to where the pads are read. Then for each character
; with the top bit of $E190 set whom a player moves, the third to the first, the two low bits of that
; player's setup are turned over.
; WAITS: no.
; Entry: nothing. Exit: A's high byte 0; Y, the last player's number or the first record's offset.
    %at($C03F2C, $C03F2B)
StatusPadsTurn:
    lda.w pad_setups_chosen
    sta.w pad_layouts
    lda.w pad_setups_chosen+1
    sta.w pad_layouts+1
    lda.w pad_setups_chosen+2
    sta.w pad_layouts+2
    stz.b rules_seed
    lda.b #$04
    sta.b rules_seed+1
    lda.b #$00
    xba
.L1:
    ldy.b rules_seed
    lda.w actor_condition_now,y
    bpl .L3
    lda.w object_player,y
    beq .L3
    dec a
    cmp.b #$03
    bne .L2
    dec a
.L2:
    tay
    lda.w pad_layouts,y
    eor.b #$03
    sta.w pad_layouts,y
.L3:
    dec.b rules_seed+1
    dec.b rules_seed+1
    bpl .L1
    rts
