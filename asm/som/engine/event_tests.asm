; Event orders that choose which way the event goes, and the ones that do nothing.

; @routine C1:EFFA EventOrderIfHeroLeads
; WHAT IT DOES: Event order $38: does the next order only if a certain hero is led.
; HOW: The byte behind the order is the hero, from 0. Otherwise two bytes more are passed.
; WAITS: no.
; Entry: a is noted at $0000. Exit: nothing.
    %at($C1EFFA, $C1EFFA)
EventOrderIfHeroLeads:
    rep #$10
    sta.b scratch_a
    ldy.b event_pointer
    iny
    iny
    lda.b led_hero+1
    lsr a
    cmp.b scratch_f
    beq .L1
    iny
    iny
.L1:
    sty.b event_pointer
    brl EventRun

; @routine C1:F06F EventOrderIfPlayer
; WHAT IT DOES: Event order $3B: does the next order only if a certain player has a certain hero.
; HOW: The byte behind the order has the player, 1 to 3, in the high digit and the hero, 1 to 3, in the
; low one, made into his bit. With player 0 the first whose byte has bit 7 is meant, but there the
; original jumps back too far: it takes that byte for the hero's bit and looks again, until something
; else clears bit 7; only the third player comes through. With hero 0 the test is whether the player has
; none. If it fails two bytes more are passed.
; WAITS: with player 0, for bit 7 of the first two players' bytes to go away.
; Entry: y handed through. Exit: nothing.
    %at($C1F06F, $C1F06F)
EventOrderIfPlayer:
    lda.b scratch_f
    and.b #$0F
    cmp.b #$03
    bne .L1
    lda.b #$04
.L1:
    sta.b scratch_c
    lda.b scratch_f
    lsr a
    lsr a
    lsr a
    lsr a
    bne .L2
    lda.b player_hero_bits
    bmi .L1
    lda.b player_hero_bits+1
    bmi .L1
    lda.b player_hero_bits+2
    bra .L5
.L2:
    dec a
    bne .L3
    lda.b player_hero_bits
    bra .L5
.L3:
    dec a
    bne .L4
    lda.b player_hero_bits+1
    bra .L5
.L4:
    lda.b player_hero_bits+2
.L5:
    sta.b scratch_d
    lda.b scratch_c
    beq .L6
    and.b scratch_d
    bne .L8
    beq .L7
.L6:
    lda.b scratch_d
    beq .L8
.L7:
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0004
    bra .L9
.L8:
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0002
.L9:
    sta.b event_pointer
    brl EventRun

; @routine C1:F0C6 EventOrderIfPlayers
; WHAT IT DOES: Event order $3C: does the next order only if a certain number of players have heroes.
; HOW: Counts the players from the first one on, up to one without a hero. If the number is not the byte
; behind the order two bytes more are passed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F0C6, $C1F0C6)
EventOrderIfPlayers:
    ldx.b #$00
    lda.b player_hero_bits
    beq .L1
    inx
    lda.b player_hero_bits+1
    beq .L1
    inx
    lda.b player_hero_bits+2
    beq .L1
    inx
.L1:
    txa
    rep #$10
    ldy.b event_pointer
    iny
    iny
    cmp.b scratch_f
    beq .L2
    iny
    iny
.L2:
    sty.b event_pointer
    brl EventRun

; @routine C1:F0E9 EventOrderNothing3D
; WHAT IT DOES: Event order $3D: nothing.
; HOW: The order is not passed either, so an event that has it stands still there.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F0E9, $C1F0E9)
EventOrderNothing3D:
    rts

; @routine C1:F0EA EventOrderNothing3E
; WHAT IT DOES: Event order $3E: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F0EA, $C1F0EA)
EventOrderNothing3E:
    rts

; @routine C1:F0EB EventOrderNothing3F
; WHAT IT DOES: Event order $3F: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F0EB, $C1F0EB)
EventOrderNothing3F:
    rts

; @routine C1:F1CB EventOrderNothing44
; WHAT IT DOES: Event order $44: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1CB, $C1F1CB)
EventOrderNothing44:
    rts

; @routine C1:F1CC EventOrderNothing45
; WHAT IT DOES: Event order $45: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1CC, $C1F1CC)
EventOrderNothing45:
    rts

; @routine C1:F1CD EventOrderNothing46
; WHAT IT DOES: Event order $46: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1CD, $C1F1CD)
EventOrderNothing46:
    rts

; @routine C1:F1CE EventOrderNothing47
; WHAT IT DOES: Event order $47: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1CE, $C1F1CE)
EventOrderNothing47:
    rts

; @routine C1:F1F1 EventOrderIfValue
; WHAT IT DOES: Event orders $49 to $4E: do the next order only if a value in somebody's record fits.
; HOW: Behind the order stand who (0 the led hero, from $80 on the event's actor, or a number from 1),
; the place in the second half of the record, and a number. $49: at least the number; $4A: at most;
; $4B: a bit in common; $4C: either is not 0; $4D: not the same; $4E: the same. If it does not fit two
; bytes more are passed, and the pointer is stored twice.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F1F1, $C1F1F1)
EventOrderIfValue:
    ldy.b #$02
    rep #$20
    lda.b [event_pointer],y
    sta.b scratch_c
    rep #$10
    ldx.b led_hero
    lda.b scratch_f
    and.w #$00FF
    beq .L1
    ldx.b event_object
    cmp.w #$0080
    bcs .L1
    dec a
    asl a
    xba
    tax
.L1:
    txa
    ora.w #$0100
    sep #$20
    lda.b scratch_c
    tax
    lda.w object_state,x
    sta.b scratch_c
    lda.b scratch_e
    and.b #$07
    dec a
    beq .L3
    dec a
    beq .L4
    dec a
    beq .L5
    dec a
    beq .L6
    dec a
    beq .L2
    lda.b scratch_c
    cmp.b scratch_d
    beq .L8
    bra .L7
.L2:
    lda.b scratch_c
    eor.b scratch_d
    bne .L8
    beq .L7
.L3:
    lda.b scratch_c
    cmp.b scratch_d
    bcs .L8
    bcc .L7
.L4:
    lda.b scratch_c
    cmp.b scratch_d
    beq .L8
    bcs .L7
    bcc .L8
.L5:
    lda.b scratch_c
    and.b scratch_d
    bne .L8
    beq .L7
.L6:
    lda.b scratch_c
    ora.b scratch_d
    bne .L8
.L7:
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0006
    sta.b event_pointer
    bra .L9
.L8:
    rep #$20
    lda.b event_pointer
    clc
    adc.w #$0004
.L9:
    sta.b event_pointer
    brl EventRun

; @routine C1:F279 EventOrderNothing4F
; WHAT IT DOES: Event order $4F: nothing.
; HOW: As the order $3D.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F279, $C1F279)
EventOrderNothing4F:
    rts
