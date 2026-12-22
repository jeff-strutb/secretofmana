; The flying boss in its fighting place: the spells it casts from there.

; @routine C2:9381 FlyerFight
; WHAT IT DOES: State 11: the boss stands before the characters and casts a spell each time its wait is over.
; HOW: $AD counts up to the wait in $2D; then a new wait is set and a spell is cast. After 240 frames it
; leaves (next state). When the top bit of $190 says it is beaten, colour sets 13 and 14 fade
; to palettes $84 and $85 and state 18 follows.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C29381, $C29374)
FlyerFight:
    ldx.b actor_now
    lda.w actor_conditions,x
    bmi .L3
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L1
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
    jsr.w FlyerCastSpell
.L1:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$00F0
    bcc .L2
    inc.w actor_state,x
.L2:
    clc
    rts
.L3:
    lda.w #$0012
    sta.w actor_state,x
    stz.w actor_frames,x
    ldx.w #$0084
    ldy.w #$000D
    lda.w #$0078
    jsr.w EffectFadeStart
    ldx.w #$0085
    ldy.w #$000E
    lda.w #$0078
    jsr.w EffectFadeStart
    clc
    rts

; @routine C2:93CB FlyerCastSpell
; WHAT IT DOES: Picks the boss's spell: the first one, unless it already has its effect.
; HOW: Looks for the nearest character. With bit 6 of $1B1 of the boss's record clear it takes spell 0,
; else it chooses by the character's state.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C293CB, $C293BE)
FlyerCastSpell:
    jsr.w ActorLookAtNearestEight
    ldx.b actor_now
    lda.w actor_shield_marks,x
    bit.w #$0040
    bne FlyerCastOnHero
    lda.w #$0000
    bra FlyerCastNumber

; @routine C2:93DD FlyerCastRandom
; WHAT IT DOES: An unused way to pick the spell: one of four by chance, unless byte $1B0 of the record is
; set.
; HOW: A random number from 0 to 3, plus 1. Nothing found calls it.
; WAITS: no.
; Entry: self, the actor's record; low, the low byte of Y, which goes along. Exit: nothing.
    %at($C293DD, $C293D0)
FlyerCastRandom:
    lda.w actor_magic_marks,x
    and.w #$00FF
    bne FlyerCastOnHero
    lda.w #$0003
    jsr.w ActorRandom
    inc a
    bra FlyerCastNumber

; @routine C2:93EE FlyerCastOnHero
; WHAT IT DOES: Picks a spell by the state of the character the boss looks at.
; HOW: With bit 6 of $1B1 of the character's record set it takes spell 5. Else it takes spell 6 one time
; in three and nothing the other two times.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C293EE, $C293E1)
FlyerCastOnHero:
    lda.w actor_nearest_hero,x
    xba
    asl a
    clc
    adc.w #$E000
    tay
    lda.w actor_shield_marks,y
    bit.w #$0040
    bne .L2
    lda.w #$0002
    jsr.w ActorRandom
    beq .L1
    rts
.L1:
    lda.w #$0006
    bra FlyerCastNumber
.L2:
    lda.w #$0005

; @routine C2:9411 FlyerCastNumber
; WHAT IT DOES: Casts the spell with the given number of the boss's own list of seven.
; HOW: Jumps through a table to a routine that knows the spell.
; WAITS: no.
; Entry: number, 0 to 6; y, which goes along. Exit: nothing.
    %at($C29411, $C29404)
FlyerCastNumber:
    asl a
    tax
    jmp.w (FlyerSpellTable,x)

; @routine C2:9424 FlyerSpellFirst
; WHAT IT DOES: Casts spell $22 on the boss itself.
; HOW: The high byte 2 says that the target is the boss.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C29424, $C29417)
FlyerSpellFirst:
    lda.w #$0222
    bra FlyerSpellCast

; @routine C2:9429 FlyerSpellSecond
; WHAT IT DOES: Casts spell $05 on the boss itself.
; HOW: The high byte 2 says that the target is the boss.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C29429, $C2941C)
FlyerSpellSecond:
    lda.w #$0205
    bra FlyerSpellCast

; @routine C2:942E FlyerSpellThird
; WHAT IT DOES: Casts spell $1C on the boss itself.
; HOW: The high byte 2 says that the target is the boss.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C2942E, $C29421)
FlyerSpellThird:
    lda.w #$021C
    bra FlyerSpellCast

; @routine C2:9433 FlyerSpellFourth
; WHAT IT DOES: Casts spell $04 on the boss itself.
; HOW: The high byte 2 says that the target is the boss.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C29433, $C29426)
FlyerSpellFourth:
    lda.w #$0204
    bra FlyerSpellCast

; @routine C2:9438 FlyerSpellFifth
; WHAT IT DOES: Casts spell $29 on the boss itself.
; HOW: The high byte 2 says that the target is the boss.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C29438, $C2942B)
FlyerSpellFifth:
    lda.w #$0229
    bra FlyerSpellCast

; @routine C2:943D FlyerSpellSixth
; WHAT IT DOES: Casts spell $26 on the character the boss looks at.
; HOW: The high byte 0 says that the target is that one character.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C2943D, $C29430)
FlyerSpellSixth:
    lda.w #$0026
    bra FlyerSpellCast

; @routine C2:9442 FlyerSpellSeventh
; WHAT IT DOES: Casts spell $28 on the character the boss looks at.
; HOW: The high byte 0 says that the target is that one character.
; WAITS: no.
; Entry: y, which goes along. Exit: nothing.
    %at($C29442, $C29435)
FlyerSpellSeventh:
    lda.w #$0028

; @routine C2:9445 FlyerSpellCast
; WHAT IT DOES: Casts a spell: writes the order into the boss's record and carries it out.
; HOW: Sets the targets, then calls the spell program. If that answers 0 in its low byte, $60 of the
; record is cleared and the screen program is told, by the record's offset.
; WAITS: no.
; Entry: order, the spell and the kind of target in the high byte; y, which goes along. Exit: nothing.
    %at($C29445, $C29438)
FlyerSpellCast:
    ldx.b actor_now
    jsr.w EnemyPrepareSpell
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    ldx.b actor_now
    stz.w actor_effect,x
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    rts

; The jump table of FlyerCastNumber.
    %at($C29416, $C29409)
FlyerSpellTable:
    dw lo16(FlyerSpellFirst)
    dw lo16(FlyerSpellSecond)
    dw lo16(FlyerSpellThird)
    dw lo16(FlyerSpellFourth)
    dw lo16(FlyerSpellFifth)
    dw lo16(FlyerSpellSixth)
    dw lo16(FlyerSpellSeventh)
