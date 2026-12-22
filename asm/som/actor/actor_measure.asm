; Questions an actor's routine asks: was it struck, how far and where is a character, how is he.

; @routine C2:0501 ActorWasStruck
; WHAT IT DOES: Tells whether an actor was struck since it was last asked, or has fallen.
; HOW: The top bit of $0191 is the one for having fallen; it leaves the mark alone. The mark is bit 0 of $34
; and is cleared.
; WAITS: no.
; Entry: self, the actor's record. Exit: true if so.
    %at($C20501, $C20501)
ActorWasStruck:
    sep #$20
    lda.w actor_conditions+1,x
    bmi .L1
    lda.w actor_struck_marks,x
    bit.b #$01
    beq .L2
    and.b #$FE
    sta.w actor_struck_marks,x
.L1:
    rep #$20
    sec
    rts
.L2:
    rep #$20
    clc
    rts

; @routine C2:051C ActorTakeSecondMark
; WHAT IT DOES: Tells whether the byte at $35 of an actor's record is set, and clears it.
; HOW: It is only written if it was not 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: true if it was set.
    %at($C2051C, $C2051C)
ActorTakeSecondMark:
    sep #$20
    lda.w actor_second_mark,x
    beq .L1
    stz.w actor_second_mark,x
    rep #$20
    sec
    rts
.L1:
    rep #$20
    clc
    rts

; @routine C2:08BC ActorNearnessOfHero
; WHAT IT DOES: How near a character is to the running actor, from 0 near to 4 far.
; HOW: The distance in steps of 16 dots less one, kept between 0 and 4.
; WAITS: no.
; Entry: number, the character's. Exit: the step and the actor's record; $0299 is the distance.
    %at($C208BC, $C208BC)
ActorNearnessOfHero:
    jsr.w ActorDistanceToHero
    sta.b actor_scratch_3
    lsr a
    lsr a
    lsr a
    lsr a
    sec
    sbc.w #$0001
    bmi .L1
    cmp.w #$0004
    bcs .L2
    rts
.L1:
    lda.w #$0000
    rts
.L2:
    lda.w #$0004
    rts

; @routine C2:08D9 ActorDistanceSteps
; WHAT IT DOES: The distance from the running actor to a character in steps of 16 dots.
; HOW: Across and down added up, divided by 16.
; WAITS: no.
; Entry: number, the character's. Exit: the steps and the actor's record; $0299 is the distance.
    %at($C208D9, $C208D9)
ActorDistanceSteps:
    jsr.w ActorDistanceToHero
    sta.b actor_scratch_3
    lsr a
    lsr a
    lsr a
    lsr a
    rts

; @routine C2:08E3 ActorDistanceToHero
; WHAT IT DOES: The distance from the running actor to a character.
; HOW: Works out the record from the number and measures to that.
; WAITS: no.
; Entry: number, the character's. Exit: the distance and the actor's record.
    %at($C208E3, $C208E3)
ActorDistanceToHero:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    jsr.w ActorDistanceToRecord
    rts

; @routine C2:08F1 ActorDistanceToRecord
; WHAT IT DOES: The distance from the running actor to someone, across and down added up.
; HOW: The two parts stay in $0295 and $0297.
; WAITS: no.
; Entry: other, the record of a character. Exit: the distance and the actor's record.
    %at($C208F1, $C208F1)
ActorDistanceToRecord:
    lda.w hero_x,x
    sta.b actor_scratch_1
    lda.w hero_y,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.w actor_map_x,x
    sec
    sbc.b actor_scratch_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sec
    sbc.b actor_scratch_2
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b actor_scratch_2
    clc
    adc.b actor_scratch_1
    rts

; @routine C2:091D ActorHeroDirection4
; WHAT IT DOES: In which of 4 directions a character is seen from the running actor.
; HOW: Hands both places to the routine that works the direction out.
; WAITS: no.
; Entry: number, the character's. Exit: the direction and the actor's record.
    %at($C2091D, $C2091D)
ActorHeroDirection4:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b multiply_a
    lda.w hero_y,x
    sta.b multiply_b
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b product_low
    lda.w actor_map_y,x
    sta.b remainder
    jsr.w ActorDirectionOf4
    rts

; @routine C2:0941 ActorHeroDirection8
; WHAT IT DOES: In which of 8 directions a character is seen from the running actor.
; HOW: Hands both places to the routine that works the direction out.
; WAITS: no.
; Entry: number, the character's. Exit: the direction and the actor's record.
    %at($C20941, $C20941)
ActorHeroDirection8:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b multiply_a
    lda.w hero_y,x
    sta.b multiply_b
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b product_low
    lda.w actor_map_y,x
    sta.b remainder
    jsr.w ActorDirectionOf8
    rts

; @routine C2:0965 ActorHeroDirection256
; WHAT IT DOES: In which of 256 directions a character is seen from the running actor.
; HOW: Hands both places to the routine that works the direction out.
; WAITS: no.
; Entry: number, the character's. Exit: the direction.
    %at($C20965, $C20965)
ActorHeroDirection256:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w hero_x,x
    sta.b multiply_a
    lda.w hero_y,x
    sta.b multiply_b
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b product_low
    lda.w actor_map_y,x
    sta.b remainder
    jsr.w ActorDirectionOf256
    rts

; @routine C2:0989 ActorHeroLossUnused
; WHAT IT DOES: How badly off a character is: 0 to 4 for how many times half his full hit points hold what he
; has left. Nothing calls it.
; HOW: 0 for one who has fallen; else the division's answer, halved, 4 at most. As nobody takes the answer
; the C keeps only what the routine leaves in memory.
; WAITS: no.
; Entry: number, the character's. Exit: nothing anybody uses.
    %at($C20989, $C20989)
ActorHeroLossUnused:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_conditions,x
    bpl .L1
    lda.b word_zero
    rts
.L1:
    lda.w actor_hit_points,x
    sta.b multiply_b
    lda.w actor_hit_points_full,x
    sta.b multiply_a
    jsr.w ActorDivideWords
    lda.b product_low
    lsr a
    cmp.w #$0004
    bcc .L2
    lda.w #$0004
.L2:
    rts

; @routine C2:09B4 ActorOwnLoss
; WHAT IT DOES: How badly off the running actor is: 1 while it has more than half, up to 4; 0 if
; it has fallen.
; HOW: How many times its full hit points hold what it has left, 4 at most. With none left the division does
; nothing and what was in $0256 before counts.
; WAITS: no.
; Entry: nothing. Exit: the number, and a leftover: the actor's record if it has fallen or has no hit points.
    %at($C209B4, $C209B4)
ActorOwnLoss:
    ldx.b actor_now
    lda.w actor_conditions,x
    bpl .L1
    lda.b word_zero
    rts
.L1:
    lda.w actor_hit_points,x
    sta.b multiply_b
    lda.w actor_hit_points_full,x
    sta.b multiply_a
    jsr.w ActorDivideWords
    lda.b product_low
    cmp.w #$0004
    bcc .L2
    lda.w #$0004
.L2:
    rts

; @routine C2:09D6 ActorHeroConditionUnused
; WHAT IT DOES: Which group of conditions a character is under, out of those asked for. Nothing calls it.
; HOW: The groups in their order are the bits $8000 (0), $0200 (1), $007F (2), $0180 (3), $1C00 (4) and
; $6000 (5); $FFFF for none. As nobody takes the answer the C keeps only what the routine leaves in
; memory: the bits asked for in $0295, narrowed to those the character has if he has any at all.
; WAITS: no.
; Entry: number, the character's; wanted, the conditions asked for. Exit: nothing anybody uses.
    %at($C209D6, $C209D6)
ActorHeroConditionUnused:
    sty.b actor_scratch_1
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_conditions,x
    beq .L6
    and.b actor_scratch_1
    sta.b actor_scratch_1
    bit.w #$8000
    beq .L1
    lda.w #$0000
    rts
.L1:
    bit.w #$0200
    beq .L2
    lda.w #$0001
    rts
.L2:
    bit.w #$007F
    beq .L3
    lda.w #$0002
    rts
.L3:
    bit.w #$0180
    beq .L4
    lda.w #$0003
    rts
.L4:
    bit.w #$1C00
    beq .L5
    lda.w #$0004
    rts
.L5:
    bit.w #$6000
    beq .L6
    lda.w #$0005
    rts
.L6:
    lda.w #$FFFF
    rts

; @routine C2:0A25 ActorHeroChargeUnused
; WHAT IT DOES: 0 if the byte at $019B of a character's record is set, $FFFF if not. Nothing calls it.
; HOW: Only reads, and nobody takes the answer, so nothing is left of it.
; WAITS: no.
; Entry: number, the character's. Exit: nothing anybody uses.
    %at($C20A25, $C20A25)
ActorHeroChargeUnused:
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_strike_charge,x
    and.w #$00FF
    beq .L1
    lda.w #$0000
    rts
.L1:
    lda.w #$FFFF
    rts
