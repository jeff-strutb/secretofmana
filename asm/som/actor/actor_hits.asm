; Who has hit whom: the marks two actors leave in each other's records.

; @routine C2:3CAB ActorMarkHitOnHero
; WHAT IT DOES: Notes that this enemy hits the character it looks at.
; HOW: The enemy's bit goes into the character's $59 (hit by), the character's bit into the enemy's $5A (has
; hit). The bits come from a table of the powers of two.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23CAB, $C23C88)
ActorMarkHitOnHero:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    txa
    sec
    sbc.w #$E600
    lsr a
    xba
    tax
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    rep #$20
    ldx.b actor_now
    tya
    sec
    sbc.w #$E000
    lsr a
    xba
    tax
    ldy.b actor_now
    sep #$20
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    ldx.b actor_now
    rts

; @routine C2:3CE8 ActorOwnerHitsHero
; WHAT IT DOES: Looks whether the actor now running touches a character, and if so counts it as a hit by its
; owner, once for each character.
; HOW: The search leaves the character's number in $0224. If the owner ($B0) has that character's bit in its
; $5A already nothing happens; else the bit is set there and the owner's bit in the character's $59.
; WAITS: no.
; Entry: nothing. Exit: true if a new hit was noted; with it the actor's record, or after a hit that was
; noted before the character's number.
    %at($C23CE8, $C23CC5)
ActorOwnerHitsHero:
    jsr.w EnemyFindStruckHero
    bcc .L1
    ldy.w actor_owner,x
    sep #$20
    ldx.b strike_hero
    lda.l bit_of_number,x
    and.w actor_has_hit,y
    bne .L1
    lda.l bit_of_number,x
    ora.w actor_has_hit,y
    sta.w actor_has_hit,y
    rep #$20
    lda.b strike_hero
    xba
    asl a
    clc
    adc.w #$E000
    tay
    ldx.b actor_now
    lda.w actor_owner,x
    sec
    sbc.w #$E600
    lsr a
    xba
    tax
    lda.l bit_of_number,x
    sep #$20
    ora.w actor_hit_by,y
    sta.w actor_hit_by,y
    rep #$20
    ldx.b actor_now
    sec
    rts
.L1:
    rep #$20
    clc
    rts

; @routine C2:3F64 ActorMissileIsOver
; WHAT IT DOES: Tells whether something an enemy has thrown is done: its owner has fallen or it hits a
; character.
; HOW: The owner's record is in $B0; the top bit of its $190 says it has fallen.
; WAITS: no.
; Entry: self, the record. Exit: true if it is done, with the owner's record if that has fallen and the
; missile's own if it hit; else false and the missile's own.
    %at($C23F64, $C23F3E)
ActorMissileIsOver:
    lda.w actor_owner,x
    tax
    lda.w actor_conditions,x
    bmi .L1
    jsr.w ActorOwnerHitsHero
    bcs .L1
    ldx.b actor_now
    clc
    rts
.L1:
    sec
    rts
