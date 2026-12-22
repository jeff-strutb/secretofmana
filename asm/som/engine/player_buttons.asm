; What the players' buttons do on a map.

; @routine C0:B136 PlayerObeyMenuButtons
; WHAT IT DOES: Obeys the buttons that are not for fighting: Y opens the ring of the player's own hero,
; X that of another one, Select changes heroes, Start lets a player in or out.
; HOW: Nothing while $CF00 is 0, during a fade, a way out of the map or an event, and while bit 2 of
; $E8, $F1 or $52 say no. The first player with something to do is the only one served. While he
; holds B all his new presses but B are thrown away. A player without a hero
; can only use Start. Hidden: without an event each new R while A and L are held too, and
; nothing else of that byte, counts $2B up.
; WAITS: as opening a ring does.
; Entry: a, of which only the high byte is handed on. Exit: nothing.
    %at($C0B136, $C0B136)
PlayerObeyMenuButtons:
    sep #$30
    lda.l event_flags
    bne .L1
    rts
.L1:
    lda.b event_state
    bne .L2
    lda.b #$10
    trb.b pads_pressed
    beq .L2
    eor.b pads_held
    eor.b #$A0
    bne .L2
    inc.b secret_presses
.L2:
    lda.b screen_effects
    asl a
    asl a
    ora.b map_arrival_kind
    and.b #$04
    ora.b hold_marks
    ora.b leave_state
    ora.b event_state
    ora.b logo_stage
    beq .L3
    rts
.L3:
    ldx.b #$00
    bit.b pads_held+1
    bpl .L4
    lda.b #$F7
    trb.b pads_pressed
    bra .L7
.L4:
    lda.b player_hero_bits
    beq .L7
    lda.b #$04
    trb.b pads_pressed
    beq .L5
    brl .L19
.L5:
    lda.b #$40
    trb.b pads_pressed
    beq .L6
    brl .L21
.L6:
    lda.b #$02
    trb.b pads_pressed
    beq .L7
    ldy.b #$00
    brl HeroChangeForPlayer
.L7:
    lda.b #$01
    trb.b pads_pressed
    beq .L8
    brl PartyJoinOrLeave
.L8:
    ldx.b #$01
    bit.b pads_held+3
    bpl .L9
    lda.b #$F7
    trb.b pads_pressed+1
    bra .L12
.L9:
    lda.b player_hero_bits+1
    beq .L12
    lda.b #$04
    trb.b pads_pressed+1
    beq .L10
    brl .L19
.L10:
    lda.b #$40
    trb.b pads_pressed+1
    beq .L11
    brl .L21
.L11:
    lda.b #$02
    trb.b pads_pressed+1
    beq .L12
    ldy.b #$01
    brl HeroChangeForPlayer
.L12:
    lda.b #$01
    trb.b pads_pressed+1
    beq .L13
    brl PartyJoinOrLeave
.L13:
    ldx.b #$02
    bit.b pads_held+5
    bpl .L14
    lda.b #$F7
    trb.b pads_pressed+2
    bra .L17
.L14:
    lda.b player_hero_bits+2
    beq .L17
    lda.b #$04
    trb.b pads_pressed+2
    beq .L15
    brl .L19
.L15:
    lda.b #$40
    trb.b pads_pressed+2
    beq .L16
    brl .L21
.L16:
    lda.b #$02
    trb.b pads_pressed+2
    beq .L17
    ldy.b #$02
    brl HeroChangeForPlayer
.L17:
    lda.b #$01
    trb.b pads_pressed+2
    beq .L18
    brl PartyJoinOrLeave
.L18:
    rts
.L19:
    lda.b player_hero_bits,x
    and.b #$06
    xba
    lda.b #$00
    rep #$30
    tax
    tay
.L20:
    brl MenuOpenRingOverMap
.L21:
    jsl low(ObjectFindOtherHero)
    bcc .L20
    rts

; @routine C0:B69C PlayerSteerHeroes
; WHAT IT DOES: Hands each player's buttons to his hero, or forgets all buttons while nobody may
; steer.
; HOW: Buttons are forgotten during a fade, a way out of the map, while bit 6 of $F1 or bit 2 of $E8 is set
; or $52 is not 0; with only bit 7 of $F1 nothing happens at all. Otherwise the buttons for
; fighting come first, then for each player with a hero (his bit at $D9, without
; bit 7) the held buttons are put at $10 and $12 and the bit at $11 for the walking.
; WAITS: no.
; Entry: a only handed back. Exit: a the last byte worked on.
    %at($C0B69C, $C0B69C)
PlayerSteerHeroes:
    sep #$30
    bit.b hold_marks
    bvs .L1
    bmi .L2
    lda.b leave_state
    ora.b logo_stage
    bne .L1
    lda.b screen_effects
    and.b #$01
    bne .L1
    lda.b map_arrival_kind
    and.b #$04
    beq .L3
.L1:
    rep #$20
    stz.b pads_held
    stz.b pads_held+2
    stz.b pads_held+4
    sep #$20
    stz.b pads_pressed
    stz.b pads_pressed+1
    stz.b pads_pressed+2
.L2:
    rts
.L3:
    jsr.w ObjectActOnButtons
    sep #$30
    phb
    lda.b #$7E
    pha
    plb
    lda.b pads_held
    sta.b work_c
    lda.b pads_held+1
    sta.b work_a
    lda.b player_hero_bits
    beq .L4
    bmi .L4
    sta.b work_b
    jsr.w ObjectSteerHero
.L4:
    sep #$30
    lda.b pads_held+2
    sta.b work_c
    lda.b pads_held+3
    sta.b work_a
    lda.b player_hero_bits+1
    beq .L5
    bmi .L5
    sta.b work_b
    jsr.w ObjectSteerHero
.L5:
    sep #$30
    lda.b pads_held+4
    sta.b work_c
    lda.b pads_held+5
    sta.b work_a
    lda.b player_hero_bits+2
    beq .L6
    bmi .L6
    sta.b work_b
    jsr.w ObjectSteerHero
.L6:
    plb
    rts
