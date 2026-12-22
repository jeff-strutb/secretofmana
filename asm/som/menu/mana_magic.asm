; Magic paid for, and magic that reaches its target: the Mana Magic, and actors that wait for a spell.

if !JP == 0
; @routine C0:3F69 StatusSpellCost
; WHAT IT DOES: The end of the rule for casting a spell: says whether the magic points are enough.
; HOW: The caller has started the multiplication of the spell's number by 64, the length of its record,
; whose byte at $2ADF is the cost. With enough points the spell's name is put in the message queue; the
; points themselves are not taken here.
; WAITS: no.
; Entry: Y, handed through; the caster's offset at $0383. Exit: A's low byte 0, or $FF if the points are
; too few; X and Y as the last step leaves them.
    %at($C03F69, $C03F69)
StatusSpellCost:
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    lda.w #$0000
    sep #$20
    lda.l spell_record_cost,x
    ldx.b rules_first
    sta.b rules_scratch
    lda.w object_magic_points,x
    sec
    sbc.b rules_scratch
    bpl .L1
    lda.b #$FF
    bra StatusSpellReturn
.L1:
    jsl TextSaySpellCast
    lda.b #$00
    bra StatusSpellReturn
endif

if !JP == 0
; @routine C0:3F94 StatusSpellLand
; WHAT IT DOES: What a spell sets going when it reaches its target, besides its own effect.
; HOW: Both actors stop waiting. A target that waits for a spell keeps the spell's number in the place of its
; level and runs its own event, the number at $E03E. Otherwise the two Mana Magic spells count: while both
; of their timers run, the first character's weapon becomes the Mana Sword, the one he had is kept for
; later, his values are worked out anew and event 8 runs.
; WAITS: as the event does.
; Entry: the target's and the caster's records. Exit: A: the spell's number for other spells, 0 if only one
; of the two timers runs, else the event's.
    %at($C03F94, $C03F94)
StatusSpellLand:
    phd
    phb
    php
    jsl StatusTakePairFar
    lda.b #$00
    sta.w actor_rest,x
    sta.w actor_rest,y
    lda.w actor_marks,y
    bit.b #$10
    beq .L1
    lda.w menu_actor_spell,x
    sta.w actor_level,y
    rep #$20
    lda.w object_event,y
    and.w #$0FFF
    jsl low(EventDoorStart)
    bra StatusSpellReturn
.L1:
    ldx.b rules_second
    lda.w menu_actor_spell,x
    cmp.b #$20
    beq .L2
    cmp.b #$23
    beq .L2
    bra StatusSpellReturn
.L2:
    lda.w mana_magic_timers+1
    bne .L3
    bra StatusSpellReturn
.L3:
    lda.w mana_magic_timers
    bne .L4
    bra StatusSpellReturn
.L4:
    ldx.w #$0000
    lda.w actor_first_weapon
    cmp.b #$11
    beq .L5
    sta.w hero_weapon_kept
    lda.b #$11
.L5:
    sta.w actor_first_weapon
    jsl StatusLookSetHeldFar
    jsl StatusActorUpdate
    rep #$20
    lda.w #$0008
    jsl low(EventDoorStart)
    bra StatusSpellReturn
endif

if !JP == 0
; @routine C0:4000 StatusSpellReturn
; WHAT IT DOES: The common way out of the two routines above.
; HOW: The original pulls the flags, the data bank and the direct page saved at the start. Nothing of that
; is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C04000, $C04000)
StatusSpellReturn:
    plp
    plb
    pld
    rtl
endif
