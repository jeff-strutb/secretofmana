; Who hits whom. An actor's record holds boxes of four signed bytes each: the middle, across and down from
; the actor's place, then half the width and half the height. $C0 is the box that strikes, $C8 the body
; and $CC the guard. They are laid out as words, on the map: the striking box at $0256, the body at $0246,
; the guard at $024E, each across, down, half width, half height. In $59 of a record there is a bit for
; each one that has struck it, in $5A one for each it has struck.

; @routine C2:052E EnemyCheckStruck
; WHAT IT DOES: Finds whether a character strikes the actor whose turn it is and notes it with both.
; HOW: If the search finds a character, the actor's bit is set in $5A of the character and the character's
; bit in $59 of the actor.
; WAITS: no.
; Entry: y, a leftover. Exit: the registers as they are left, x the actor's record.
    %at($C2052E, $C2052E)
EnemyCheckStruck:
    jsr.w EnemyFindStriker
    bcc .L1
    ldx.b actor_now_number
    lda.b strike_hero
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    ldx.b strike_hero
    ldy.b actor_now
    lda.l bit_of_number,x
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    rep #$20
    ldx.b actor_now
    sec
.L1:
    rts

; @routine C2:055E EnemyFindStriker
; WHAT IT DOES: Looks for a character whose blow lands on the actor whose turn it is.
; HOW: Lays out the actor's body and guard, then for each of the three characters the striking box; passes on
; to the next one if he does not strike, is on another plane, is stopped by the guard, or misses the
; body. An original slip: the guard's routine wants the character's number and is given the difference of
; the two heights, so it looks at the right record only when that is the same number.
; WAITS: no.
; Entry: y, a leftover. Exit: the actor's record, true if one was found, his number in $0224, and leftovers.
    %at($C2055E, $C2055E)
EnemyFindStriker:
    ldx.b actor_now
    jsr.w EnemyLayOutBody
    bcs .L3
    stz.b strike_hero
.L1:
    ldy.b strike_hero
    jsr.w ActorLayOutHeroBlow
    bcs .L2
    lda.b strike_hero
    jsr.w ActorHeroOutOfHeight
    bcs .L2
    jsr.w EnemyGuardStopsBlow
    bcs .L2
    jsr.w ActorBlowMeetsBody
    bcc .L2
    ldx.b actor_now
    rts
.L2:
    inc.b strike_hero
    lda.b strike_hero
    cmp.w #$0003
    bcc .L1
.L3:
    ldx.b actor_now
    clc
    rts

; @routine C2:058F EnemyCheckStrikes
; WHAT IT DOES: Finds whether the actor whose turn it is strikes a character and notes it with both.
; HOW: If the search finds a character, the actor's bit is set in $59 of the character and the character's
; bit in $5A of the actor.
; WAITS: no.
; Entry: y, a leftover. Exit: a leftover, the actor's record if a character was struck.
    %at($C2058F, $C2058F)
EnemyCheckStrikes:
    jsr.w EnemyFindStruckHero
    bcc .L1
    ldx.b actor_now_number
    lda.b strike_hero
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    ldx.b strike_hero
    ldy.b actor_now
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    ldx.b actor_now
    sec
.L1:
    rts

; @routine C2:05BF EnemyFindStruckHero
; WHAT IT DOES: Looks for a character on whom the blow of the actor whose turn it is lands.
; HOW: Lays out the actor's striking box, then for each of the three characters the body and the guard;
; passes on to the next one if he is out of it, on another plane, guarded, or not reached.
; WAITS: no.
; Entry: y, a leftover. Exit: the actor's record, true if one was found, his number in $0224, and a leftover.
    %at($C205BF, $C205BF)
EnemyFindStruckHero:
    ldx.b actor_now
    jsr.w EnemyLayOutBlow
    bcs .L3
    stz.b strike_hero
.L1:
    ldy.b strike_hero
    jsr.w ActorLayOutHeroBody
    bcs .L2
    lda.b strike_hero
    jsr.w ActorHeroOutOfHeight
    bcs .L2
    jsr.w ActorBlowMeetsGuard
    bcs .L2
    jsr.w ActorBlowMeetsBody
    bcc .L2
    ldx.b actor_now
    rts
.L2:
    inc.b strike_hero
    lda.b strike_hero
    cmp.w #$0003
    bcc .L1
.L3:
    ldx.b actor_now
    clc
    rts

; @routine C2:05F8 ActorBlowMeetsBody
; WHAT IT DOES: Tells whether the striking box and the body meet.
; HOW: On each axis the distance of the middles may be as much as the two halves together. A body without a
; size is never met.
; WAITS: no.
; Entry: nothing. Exit: true if they meet, and the low byte of the last sum.
    %at($C205F8, $C205F8)
ActorBlowMeetsBody:
    lda.b body_half_width
    ora.b body_half_height
    beq .L3
    lda.b multiply_a
    sec
    sbc.b product_low
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b remainder
    lda.b body_half_width
    clc
    adc.b product_word_2
    cmp.b remainder
    bcc .L3
    lda.b multiply_a_high
    sec
    sbc.b product_word_1
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b remainder
    lda.b body_half_height
    clc
    adc.b product_word_3
    cmp.b remainder
    bcc .L3
    rts
.L3:
    clc
    rts

; @routine C2:062D EnemyGuardStopsBlow
; WHAT IT DOES: Tells whether an actor's guard stops the blow of a character, and lets it ring once.
; HOW: If the actor's bit is already in $5A of the character's record the blow is over. If the guard meets
; the striking box the bit is set and sound 0 played. The number that comes in is not the character's, see
; the routine that calls this one; the record is worked out from it all the same.
; WAITS: as the handing over of a sound does.
; Entry: number, taken for the character's number. Exit: that record, and true if the blow does not count.
    %at($C2062D, $C2062D)
EnemyGuardStopsBlow:
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    ldx.b actor_now_number
    lda.l bit_of_number,x
    and.w actor_has_hit,y
    rep #$20
    bne .L3
    lda.b guard_half_width
    ora.b guard_half_height
    beq .L4
    lda.b multiply_b
    sec
    sbc.b product_low
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b remainder
    lda.b guard_half_width
    clc
    adc.b product_word_2
    cmp.b remainder
    bcc .L4
    lda.b multiply_b_high
    sec
    sbc.b product_word_1
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b remainder
    lda.b guard_half_height
    clc
    adc.b product_word_3
    cmp.b remainder
    bcc .L4
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    lda.w #$0000
    ldx.w #$0000
    jsr.w SoundActorEffect
.L3:
    sec
    rts
.L4:
    clc
    rts

; @routine C2:0690 ActorBlowMeetsGuard
; WHAT IT DOES: Tells whether the striking box and the guard meet.
; HOW: As for the body. A guard without a size is never met.
; WAITS: no.
; Entry: nothing. Exit: true if they meet.
    %at($C20690, $C20690)
ActorBlowMeetsGuard:
    clc
    lda.b guard_half_width
    ora.b guard_half_height
    beq .L3
    lda.b multiply_b
    sec
    sbc.b product_low
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b remainder
    lda.b guard_half_width
    clc
    adc.b product_word_2
    cmp.b remainder
    bcc .L3
    lda.b multiply_b_high
    sec
    sbc.b product_word_1
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b remainder
    lda.b guard_half_height
    clc
    adc.b product_word_3
    cmp.b remainder
    bcc .L3
    sec
.L3:
    rts

; @routine C2:06C5 ActorHeroOutOfHeight
; WHAT IT DOES: Tells whether an actor and a character are too far apart in height for a blow.
; HOW: Their heights may differ by $80 at most. If one of the two is on plane 1 and the other on plane 2, by
; the two low bits of $0B, the answer is turned round.
; WAITS: no.
; Entry: nothing; $0224 is the character's number. Exit: the difference, the character's record, true if they
; are out of reach.
    %at($C206C5, $C206C5)
ActorHeroOutOfHeight:
    ldx.b actor_now
    lda.b strike_hero
    xba
    asl a
    clc
    adc.w #$E000
    tay
    sep #$20
    lda.w actor_plane,y
    ora.w actor_plane,x
    and.b #$03
    cmp.b #$03
    bne .L2
    rep #$20
    jsr.w ActorHeightsApart
    bcs .L1
    sec
    rts
.L1:
    clc
    rts
.L2:
    rep #$20
    jsr.w ActorHeightsApart
    rts

; @routine C2:06EF ActorHeightsApart
; WHAT IT DOES: The difference of the two heights noted for a blow.
; HOW: Subtracts $0264, the striker's, from $0262, the other's, and drops the sign.
; WAITS: no.
; Entry: nothing. Exit: the difference, and true if it is above $80.
    %at($C206EF, $C206EF)
ActorHeightsApart:
    lda.b strike_body_height
    sec
    sbc.b strike_height
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    cmp.w #$0081
    rts

; @routine C2:06FE EnemyLayOutBody
; WHAT IT DOES: Lays out the body and the guard of the actor whose turn it is.
; HOW: Widens the signed bytes at $C8 and $CC to words and adds the actor's place; its height at $66 counts
; half on the way down and is kept for the test of heights.
; WAITS: no.
; Entry: self, the actor's record; y, a leftover. Exit: true if neither box has a size, and leftovers.
    %at($C206FE, $C206FE)
EnemyLayOutBody:
    lda.w actor_body_box+2,x
    ora.w actor_guard_box+2,x
    bne .L1
    sec
    rts
.L1:
    lda.w actor_map_x,x
    sta.b remainder
    lda.w actor_altitude,x
    lsr a
    eor.w #$FFFF
    inc a
    clc
    adc.w actor_map_y,x
    sta.b remainder_high
    lda.w actor_altitude,x
    sta.b strike_body_height
    txy
    sep #$20
    ldx.w #$0000
.L2:
    lda.w actor_body_box,y
    sta.b multiply_a,x
    bpl .L3
    lda.b #$FF
    sta.b multiply_a+1,x
    bra .L4
.L3:
    stz.b multiply_a+1,x
.L4:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L2
    ldy.b actor_now
    ldx.w #$0000
.L5:
    lda.w actor_guard_box,y
    sta.b multiply_b,x
    bpl .L6
    lda.b #$FF
    sta.b multiply_b+1,x
    bra .L7
.L6:
    stz.b multiply_b+1,x
.L7:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L5
    rep #$20
    lda.b remainder
    clc
    adc.b multiply_a
    sta.b multiply_a
    lda.b remainder_high
    clc
    adc.b multiply_a_high
    sta.b multiply_a_high
    lda.b remainder
    clc
    adc.b multiply_b
    sta.b multiply_b
    lda.b remainder_high
    clc
    adc.b multiply_b_high
    sta.b multiply_b_high
    clc
    rts

; @routine C2:0779 EnemyLayOutBlow
; WHAT IT DOES: Lays out the striking box of the actor whose turn it is.
; HOW: As for the body; the box is at $C0 and the height is kept as the striker's.
; WAITS: no.
; Entry: self, the actor's record; y, a leftover. Exit: true if the box has no size, and a leftover.
    %at($C20779, $C20779)
EnemyLayOutBlow:
    lda.w actor_strike_box+2,x
    beq .L4
    lda.w actor_map_x,x
    sta.b remainder
    lda.w actor_altitude,x
    lsr a
    eor.w #$FFFF
    inc a
    clc
    adc.w actor_map_y,x
    sta.b remainder_high
    lda.w actor_altitude,x
    sta.b strike_height
    txy
    sep #$20
    ldx.w #$0000
.L1:
    lda.w actor_strike_box,y
    sta.b product_low,x
    bpl .L2
    lda.b #$FF
    sta.b product_low+1,x
    bra .L3
.L2:
    stz.b product_low+1,x
.L3:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L1
    rep #$20
    lda.b remainder
    clc
    adc.b product_low
    sta.b product_low
    lda.b remainder_high
    clc
    adc.b product_word_1
    sta.b product_word_1
    clc
    rts
.L4:
    sec
    rts

; @routine C2:07C7 ActorLayOutHeroBody
; WHAT IT DOES: Lays out the body and the guard of a character an actor may strike.
; HOW: Only a character with 1 in the first byte of his record counts, and only if his bit is not yet in $5A
; of the actor. A character's height is a byte at $45 and is doubled to be on the scale of an actor's. That
; read takes a word, so the byte at $46 comes along in the high byte.
; WAITS: no.
; Entry: number, the character's. Exit: true if he does not count, and a leftover.
    %at($C207C7, $C207C7)
ActorLayOutHeroBody:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_in_use,y
    and.w #$00FF
    cmp.w #$0001
    bne .L7
    sep #$20
    ldx.b strike_hero
    lda.l bit_of_number,x
    ldx.b actor_now
    and.w actor_has_hit,x
    rep #$20
    bne .L7
    lda.w hero_x,y
    sta.b remainder
    lda.w hero_y,y
    sta.b remainder_high
    lda.w actor_height,y
    asl a
    sta.b strike_body_height
    phy
    sep #$20
    ldx.w #$0000
.L1:
    lda.w actor_body_box,y
    sta.b multiply_a,x
    bpl .L2
    lda.b #$FF
    sta.b multiply_a+1,x
    bra .L3
.L2:
    stz.b multiply_a+1,x
.L3:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L1
    ply
    ldx.w #$0000
.L4:
    lda.w actor_guard_box,y
    sta.b multiply_b,x
    bpl .L5
    lda.b #$FF
    sta.b multiply_b+1,x
    bra .L6
.L5:
    stz.b multiply_b+1,x
.L6:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L4
    rep #$20
    lda.b remainder
    clc
    adc.b multiply_a
    sta.b multiply_a
    lda.b remainder_high
    clc
    adc.b multiply_a_high
    sta.b multiply_a_high
    lda.b remainder
    clc
    adc.b multiply_b
    sta.b multiply_b
    lda.b remainder_high
    clc
    adc.b multiply_b_high
    sta.b multiply_b_high
    clc
    rts
.L7:
    sec
    rts

; @routine C2:0855 ActorLayOutHeroBlow
; WHAT IT DOES: Lays out the striking box of a character who may strike an actor.
; HOW: Only a character with 1 in the first byte of his record counts, whose $5A has not the actor's bit yet
; and whose box at $C0 has a size.
; WAITS: no.
; Entry: number, the character's. Exit: true if he does not count, and a leftover.
    %at($C20855, $C20855)
ActorLayOutHeroBlow:
    tya
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_in_use,y
    and.w #$00FF
    cmp.w #$0001
    bne .L4
    sep #$20
    ldx.b actor_now_number
    lda.l bit_of_number,x
    and.w actor_has_hit,y
    rep #$20
    bne .L4
    lda.w actor_strike_box+2,y
    beq .L4
    lda.w hero_x,y
    sta.b remainder
    lda.w hero_y,y
    sta.b remainder_high
    lda.w actor_height,y
    asl a
    sta.b strike_height
    sep #$20
    ldx.w #$0000
.L1:
    lda.w actor_strike_box,y
    sta.b product_low,x
    bpl .L2
    lda.b #$FF
    sta.b product_low+1,x
    bra .L3
.L2:
    stz.b product_low+1,x
.L3:
    inx
    inx
    iny
    cpx.w #$0008
    bne .L1
    rep #$20
    lda.b remainder
    clc
    adc.b product_low
    sta.b product_low
    lda.b remainder_high
    clc
    adc.b product_word_1
    sta.b product_word_1
    clc
    rts
.L4:
    sec
    rts
