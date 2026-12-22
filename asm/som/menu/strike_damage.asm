; The sums behind a blow: attack, defence, critical hits, and the long multiplications they need.

; @routine C0:51E7 StatusAttackRoll
; WHAT IT DOES: Works out the strength of a blow before the defence is taken away.
; HOW: The attack times 4 plus twice the charge, divided by 4; for the first character the Mana Sword's
; strength is added to the charge first. Magic on the attacker makes that a quarter more or less. Magic on
; the weapon (low half of $E1AE, 1 to 9) adds the first result divided by 10 less that number. Then comes the
; factor of the elements, in halves. A tiny attacker does 1. If a number up to 100 is below the hit
; percentage, the square of the extra force and up to a sixteenth of the sum are added; else only that
; percentage of the strength counts. 999 at the most. The result is at $0389 and $0396.
; WAITS: no.
; Entry: the attacker's record offset; his number at $0382, hit percentage at $038D, factor at $038F. Exit:
; nothing.
    %at($C051E7, $C0514B)
StatusAttackRoll:
    lda.b rules_first_number
    bne .L1
    lda.w mana_sword_strength
    beq .L1
    clc
    adc.w actor_charge,y
    sta.w actor_charge,y
.L1:
    lda.w actor_attack,y
    sta.b rules_factor
    stz.b rules_factor+1
    sep #$20
    lda.w actor_charge,y
    asl a
    sta.b blow_charge_twice
    clc
    adc.b #$04
    sta.b rules_sum
    jsr.w StatusMultiply
    rep #$20
    lda.b rules_product
    lsr a
    lsr a
    sta.b blow_strength
    sta.l WRDIVL
    lsr a
    lsr a
    sta.b rules_share
    lda.w actor_magic,y
    bit.w #$0080
    beq .L2
    lda.b blow_strength
    sec
    sbc.b rules_share
    sta.b blow_strength
    bra .L3
.L2:
    bit.w #$0040
    beq .L3
    lda.b blow_strength
    clc
    adc.b rules_share
    sta.b blow_strength
.L3:
    sep #$20
    lda.w actor_weapon_magic,y
    and.b #$0F
    beq .L4
    sta.b rules_scratch
    lda.b #$0A
    sec
    sbc.b rules_scratch
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    clc
    adc.b blow_strength
    sta.b blow_strength
.L4:
    rep #$20
    lda.b blow_element_factor
    and.w #$00FF
    sta.b rules_scratch
    lda.w #$0000
.L5:
    clc
    adc.b blow_strength
    dec.b rules_scratch
    bne .L5
    lsr a
    cmp.w #$03E7
    bcc .L6
    lda.w #$03E7
.L6:
    sta.b blow_strength
    lda.w actor_condition_now+1,y
    bit.w #$0002
    beq .L7
    lda.w #$0001
    sta.b blow_strength
.L7:
    sep #$20
    lda.b #$65
    jsl StatusRandomBelowFar
    cmp.b blow_hit_percent
    bcs .L8
    lda.w actor_extra_force,y
    sta.l WRMPYA
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    clc
    adc.b blow_strength
    sta.b blow_strength
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    jsl StatusRandomBelowFar
    rep #$20
    and.w #$00FF
    clc
    adc.b blow_strength
    bra .L9
.L8:
    lda.b blow_hit_percent
    sta.b rules_scratch_second
    rep #$20
    lda.b blow_strength
    sta.b rules_scratch_third
    sep #$20
    jsr.w StatusPercentOf
    rep #$20
    lda.b rules_scratch
.L9:
    cmp.w #$03E7
    bcc .L10
    lda.w #$03E7
.L10:
    sta.b blow_strength
    sta.b blow_strength_kept
    sep #$20
    rts

; @routine C0:52E7 StatusDefenceRoll
; WHAT IT DOES: Works out how much defence there is against this blow.
; HOW: If a number below 100 is below the evade percentage, the whole defence and up to a sixteenth more;
; else only that percentage of it. For the second case the original works out a quarter more, then throws
; that away by loading the percentage. 999 at the most.
; WAITS: no.
; Entry: the defence at $0394, the evade percentage at $038E. Exit: nothing; the result is at $0394.
    %at($C052E7, $C0524B)
StatusDefenceRoll:
    lda.b #$64
    jsl StatusRandomBelowFar
    cmp.b blow_evade_percent
    rep #$20
    bcs .L1
    lda.b blow_defence
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    jsl StatusRandomBelowFar
    rep #$20
    and.w #$00FF
    clc
    adc.b blow_defence
    bra .L2
.L1:
    lda.b blow_defence
    sta.b rules_scratch_third
    lsr a
    lsr a
    clc
    adc.b rules_scratch_third
    sep #$20
    lda.b blow_evade_percent
    sta.b rules_scratch_second
    jsr.w StatusPercentOf
    rep #$20
    lda.b rules_scratch
.L2:
    cmp.w #$03E7
    bcc .L3
    lda.w #$03E7
.L3:
    sta.b blow_defence
    sep #$20
    rts

; @routine C0:532C StatusCriticalRoll
; WHAT IT DOES: Rolls for a critical hit, which doubles the blow's strength, or weakens a blow made while the
; weapon recharges.
; HOW: The high half of $E1AE counts blows that are sure to be critical. Else the chance is that of the
; attacker in 256, twice as much against one asleep, and for a character 5 more, 10 for the second one. A
; critical hit is told in a message. While $E1ED counts there is no critical hit: the strength is half, and
; of that as much as the weapon has recharged. The full time is $50 plus half of what the agility lacks to
; 99.
; WAITS: no.
; Entry: the record offsets of the one struck and of the attacker; the strength at $0389. Exit: both offsets.
    %at($C0532C, $C05290)
StatusCriticalRoll:
    lda.w actor_weapon_magic,y
    bit.b #$F0
    bne .L4
    lda.w actor_recharge,y
    bne .L6
    lda.w actor_critical,y
    sta.b rules_scratch
    lda.w actor_condition_now,x
    bit.b #$10
    beq .L1
    asl.b rules_scratch
.L1:
    lda.w actor_marks,y
    bpl .L3
    lda.b rules_first_number
    cmp.b #$01
    bne .L2
    lda.b rules_scratch
    clc
    adc.b #$0A
    sta.b rules_scratch
    bra .L3
.L2:
    lda.b rules_scratch
    clc
    adc.b #$05
    sta.b rules_scratch
.L3:
    jsl StatusRandomByteFar
    cmp.b rules_scratch
    bcc .L5
    rts
.L4:
    sec
    sbc.b #$10
    sta.w actor_weapon_magic,y
    bra .L5
.L5:
    jsl TextSayGetsWhacked
    ldx.b rules_second
    ldy.b rules_first
    rep #$20
    asl.b blow_strength
    sep #$20
    rts
.L6:
    rep #$20
    lsr.b blow_strength
    stz.b rules_product
    stz.b rules_work_number
    sep #$20
    stz.b rules_product+2
    stz.b rules_work_number+2
    lda.w actor_agility,y
    sta.b rules_new_conditions
    lda.b #$63
    sec
    sbc.b rules_new_conditions
    lsr a
    clc
    adc.b #$50
    sta.b rules_new_conditions
    lda.w actor_recharge,y
    sta.b rules_scratch_third
    lda.b rules_new_conditions
    sec
    sbc.b rules_scratch_third
    sta.l WRMPYA
    lda.b blow_strength
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    sta.b rules_product
    sep #$20
    lda.b blow_strength+1
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    clc
    adc.b rules_product+1
    sta.b rules_product+1
    sta.l WRDIVL
    sep #$20
    lda.b rules_new_conditions
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    sta.b bits_to_tell_high
    sep #$20
    lda.l RDMPYL
    xba
    lda.b rules_product
    rep #$20
    sta.l WRDIVL
    sep #$20
    lda.b rules_new_conditions
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    clc
    adc.b rules_work_number
    sta.b blow_strength
    sep #$20
    rts

; @routine C0:541B StatusWallAgainstBlow
; WHAT IT DOES: A wall around the one struck takes a fixed amount off the blow.
; HOW: With bit 4 of $E1B1 the byte at $0390 is taken from the strength, and the defence does not count.
; WAITS: no.
; Entry: the record offset of the one struck; the strength at $0389. Exit: nothing.
    %at($C0541B, $C0537F)
StatusWallAgainstBlow:
    lda.w actor_shields,x
    bit.b #$10
    beq .L1
    rep #$20
    lda.b blow_wall
    and.w #$00FF
    sta.b rules_scratch
    lda.b blow_strength
    sec
    sbc.b rules_scratch
    sta.b blow_strength
    stz.b blow_defence
    sep #$20
.L1:
    rts

; @routine C0:5437 StatusPercentOfFar
; WHAT IT DOES: Takes a percentage of a number; the far way in.
; HOW: A call.
; WAITS: no.
; Entry: the percentage at $03A6, the number at $03A8. Exit: nothing; the result is at $03A4.
    %at($C05437, $C0539B)
StatusPercentOfFar:
    jsr.w StatusPercentOf
    rtl

; @routine C0:543B StatusPercentOf
; WHAT IT DOES: Takes a percentage of a number.
; HOW: A byte times a word gives 24 bits at $03CC. The upper 16 are divided by 100, then what is left of them
; together with the lowest byte; the two results are put together at $03D0.
; WAITS: no.
; Entry: the percentage at $03A6, the number (16 bits) at $03A8. Exit: nothing; the result is at $03A4.
    %at($C0543B, $C0539F)
StatusPercentOf:
    stz.b rules_product+2
    lda.b rules_scratch_second
    sta.l WRMPYA
    lda.b rules_scratch_third
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    sta.b rules_product
    sep #$20
    lda.b rules_scratch_third+1
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    clc
    adc.b rules_product+1
    sta.b rules_product+1
    sta.l WRDIVL
    sep #$20
    lda.b #$64
    sta.l WRDIVB
    stz.b rules_sum
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    sta.b rules_sum+1
    sep #$20
    lda.l RDMPYL
    xba
    lda.b rules_product
    rep #$20
    sta.l WRDIVL
    sep #$20
    lda.b #$64
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.l RDDIVL
    clc
    adc.b rules_sum
    sta.b rules_scratch
    sep #$20
    rts

; @routine C0:54B2 StatusMultiplyFar
; WHAT IT DOES: Multiplies a byte by a word; the far way in.
; HOW: A call.
; WAITS: no.
; Entry: the byte at $03D0, the word at $03D4. Exit: nothing; the result is at $03CC.
    %at($C054B2, $C05416)
StatusMultiplyFar:
    jsr.w StatusMultiply
    rtl

; @routine C0:54B6 StatusMultiply
; WHAT IT DOES: Multiplies a byte by a word.
; HOW: Two multiplications by the hardware, the second added one byte up.
; WAITS: no.
; Entry: the byte at $03D0, the word at $03D4. Exit: nothing; the result, 24 bits, is at $03CC.
    %at($C054B6, $C0541A)
StatusMultiply:
    lda.b rules_sum
    sta.l WRMPYA
    lda.b rules_factor
    sta.l WRMPYB
    rep #$20
    stz.b rules_product+1
    nop
    nop
    lda.l RDMPYL
    sta.b rules_product
    sep #$20
    lda.b rules_factor+1
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    clc
    adc.b rules_product+1
    sta.b rules_product+1
    sep #$20
    rts
