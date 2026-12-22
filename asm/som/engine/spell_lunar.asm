; The moon spirit's spell whose outcome nobody can foresee: one of eight things, often for all at once.

; @routine C8:EEF5 MagicLunarRandom
; WHAT IT DOES: The moon spirit's spell with a random outcome.
; HOW: The strength is worked out for those outcomes that last. A random number from 0 to 7 picks the message
; and the outcome. The table has a ninth entry, more magic points, which the number never reaches.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: only the high byte means anything.
    %at($C8EEF5, $CA7CEE)
MagicLunarRandom:
    ldx.b rules_second
    jsr.w MagicElement
    jsr.w MagicStrength
    lda.b #$08
    jsl StatusRandomBelowFar
    rep #$20
    and.w #$000F
    sep #$20
    pha
    jsl TextSayRandomEffect
    lda.b #$00
    xba
    pla
    asl a
    tax
    jsr.w (MagicLunarEffectTable,x)
    rts

; @routine C8:EF2B MagicLunarHealAll
; WHAT IT DOES: Outcome 0: characters and enemies alike get all their hit points back.
; HOW: The most hit points of each become its healing, except for the dead; from the last record down.
; WAITS: no.
; Entry: only the high byte of A means anything. Exit: the last healing given, or A as it was; only the high
; byte is wanted.
    %at($C8EF2B, $CA7D24)
MagicLunarHealAll:
    ldy.w #$0A00
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now+1,y
    bmi .L2
    rep #$20
    lda.w object_hit_points_most,y
    sta.w actor_healing,y
    sep #$20
.L2:
    dec.b rules_place+1
    dec.b rules_place+1
    bpl .L1
    rts

; @routine C8:EF48 MagicLunarAllUp
; WHAT IT DOES: Outcome 1: attack, hit, evade and defence of the target go up.
; HOW: Each pair of bits in $E1B0 becomes 1; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: nothing.
    %at($C8EF48, $CA7D41)
MagicLunarAllUp:
    ldx.b rules_second
    lda.b rules_effect_time
    sta.w actor_attack_magic_time,x
    sta.w actor_hit_magic_time,x
    sta.w actor_evade_magic_time,x
    sta.w actor_defence_magic_time,x
    lda.b #$55
    sta.w actor_magic,x
    rts

; @routine C8:EF5E MagicLunarAllDown
; WHAT IT DOES: Outcome 2: attack, hit, evade and defence of the target go down.
; HOW: Each pair of bits in $E1B0 becomes 2; the time is a quarter of the spell's strength.
; WAITS: no.
; Entry: the target's offset at $0385. Exit: nothing.
    %at($C8EF5E, $CA7D57)
MagicLunarAllDown:
    ldx.b rules_second
    lda.b rules_effect_time
    sta.w actor_attack_magic_time,x
    sta.w actor_hit_magic_time,x
    sta.w actor_evade_magic_time,x
    sta.w actor_defence_magic_time,x
    lda.b #$AA
    sta.w actor_magic,x
    rts

; @routine C8:EF74 MagicLunarConfuseAll
; WHAT IT DOES: Outcome 3: characters and enemies are all confused.
; HOW: Bit 7 of $E190 in all six records, without a look at whether they are in use or guarded.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8EF74, $CA7D6D)
MagicLunarConfuseAll:
    ldy.w #$0A00
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now,y
    ora.b #$80
    sta.w actor_condition_now,y
    dec.b rules_place+1
    dec.b rules_place+1
    bpl .L1
    rts

; @routine C8:EF8A MagicLunarMoogles
; WHAT IT DOES: Outcome 4: characters and enemies all turn into moogles.
; HOW: Bit 4 of $E191 in all six records.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8EF8A, $CA7D83)
MagicLunarMoogles:
    ldy.w #$0A00
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now+1,y
    ora.b #$10
    sta.w actor_condition_now+1,y
    dec.b rules_place+1
    dec.b rules_place+1
    bpl .L1
    rts

; @routine C8:EFA0 MagicLunarTinyHeroes
; WHAT IT DOES: Outcome 5: the three characters become tiny.
; HOW: Bit 1 of $E191 in the three records.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8EFA0, $CA7D99)
MagicLunarTinyHeroes:
    ldy.w #$0400
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now+1,y
    ora.b #$02
    sta.w actor_condition_now+1,y
    dec.b rules_place+1
    dec.b rules_place+1
    bpl .L1
    rts

; @routine C8:EFB6 MagicLunarWeakEnemies
; WHAT IT DOES: Outcome 6: the three enemies change to something weaker, as the message has it.
; HOW: Bit 3 of $E191 in the three records, from the first enemy up.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8EFB6, $CA7DAF)
MagicLunarWeakEnemies:
    ldy.w #$0600
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now+1,y
    ora.b #$08
    sta.w actor_condition_now+1,y
    inc.b rules_place+1
    inc.b rules_place+1
    lda.b rules_place+1
    cmp.b #$0C
    bne .L1
    rts

; @routine C8:EFD0 MagicLunarSenseless
; WHAT IT DOES: Outcome 7: characters and enemies are all knocked senseless.
; HOW: Bit 4 of $E190 in all six records.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8EFD0, $CA7DC9)
MagicLunarSenseless:
    ldy.w #$0A00
    sty.b rules_place
.L1:
    ldy.b rules_place
    lda.w actor_condition_now,y
    ora.b #$10
    sta.w actor_condition_now,y
    dec.b rules_place+1
    dec.b rules_place+1
    bpl .L1
    rts

; @routine C8:EFE6 MagicLunarMagicPoints
; WHAT IT DOES: Outcome 8, which is never drawn; its message says that magic points come back.
; HOW: It would halve the most magic points the caster can have and give none.
; WAITS: no.
; Entry: the caster's offset at $0383. Exit: nothing.
    %at($C8EFE6, $CA7DDF)
MagicLunarMagicPoints:
    ldy.b rules_first
    lda.w object_magic_points_most,y
    lsr a
    sta.w object_magic_points_most,y
    rts

; The jump table of MagicLunarRandom.
    %at($C8EF19, $CA7D12)
MagicLunarEffectTable:
    dw lo16(MagicLunarHealAll)
    dw lo16(MagicLunarAllUp)
    dw lo16(MagicLunarAllDown)
    dw lo16(MagicLunarConfuseAll)
    dw lo16(MagicLunarMoogles)
    dw lo16(MagicLunarTinyHeroes)
    dw lo16(MagicLunarWeakEnemies)
    dw lo16(MagicLunarSenseless)
    dw lo16(MagicLunarMagicPoints)
