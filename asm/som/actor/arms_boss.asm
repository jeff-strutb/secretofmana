; A boss with two arms on chains of links: the body, which watches the characters and orders the arms.

if !JP == 0
; @routine C2:56DB EnemyChainArmsStartMarked
; WHAT IT DOES: Start of the boss in the US version.
; HOW: Writes $C7 to field $A2, then goes on as the Japanese version does.
; WAITS: no.
; Entry: self, the actor's record. Exit: false, the actor stays.
    %at($C256DB, $C256DB)
EnemyChainArmsStartMarked:
    jsr.w ActorSetPictureC7
endif

; @routine C2:56DE EnemyChainArmsStart
; WHAT IT DOES: Start of the boss: its own record, and the three actors that belong to it.
; HOW: A pause of 32 frames; the second form ($42) gets 2 in the low bits of $98. The first extra actor is
; one of the common follower, the other two are the arms, made in the order 1, 0; an arm has its number in
; $7A and the body's record in $B0, and the body keeps the arms' records in $B0 and $B2. If no actor is
; free the maker hands back 9 in place of a record and the words go to low memory. Ends with animation $18,
; the routine for each frame, and the attack values of weapon number $60.
; WAITS: no.
; Entry: self, the actor's record. Exit: false, the actor stays.
    %at($C256DE, $C256F6)
EnemyChainArmsStart:
    lda.w #$0020
    sta.w actor_attack_choice,x
    lda.w actor_variant,x
    bne .L1
    bra .L2
.L1:
    lda.w actor_look,x
    and.w #$FFFC
    ora.w #$0002
    sta.w actor_look,x
.L2:
    jsr.w EnemyChainArmsBodySetLimit
    jsr.w ActorSetAttackWait
    stz.w actor_altitude,x
    stz.w actor_feet,x
    lda.w #$0004
    sta.w actor_shadow_size,x
    sta.w actor_body_size,x
    lda.w #$0001
    sta.w actor_in_use,x
    ldy.w #$3801
    ldx.w #lo16(ActorShadowUpdate)
    jsr.w ActorMake
    lda.b actor_now
    sta.w actor_owner,x
    lda.w #$0004
    sta.w actor_shadow_size,x
    lda.w #$0001
    sta.b boss_scratch_2
.L3:
    ldx.w #lo16(EnemyChainArmGrow)
    ldy.w #$3821
    jsr.w ActorMake
    lda.b boss_scratch_2
    sta.w actor_step,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    lda.w #$0001
    sta.w actor_plane,x
    lda.b actor_now
    sta.w actor_owner,x
    lda.b boss_scratch_2
    asl a
    clc
    adc.b actor_now
    tay
    txa
    sta.w actor_owner,y
    dec.b boss_scratch_2
    bpl .L3
    ldx.b actor_now
    lda.w #$0018
    jsr.w ActorSetAnimation
    ldx.b actor_now
    lda.w #lo16(EnemyChainArmsBodyUpdate)
    sta.w actor_routine,x
    inc.w actor_state,x
    lda.w #$0060
    jsl StatusDoorActorSetKind
    clc
    rts

; @routine C2:5775 EnemyChainArmsBodyUpdate
; WHAT IT DOES: One frame of the body: look at the characters, attack, see to hits taken.
; HOW: Each of the three steps is left out while an arm still has an order it has not taken up.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C25775, $C2578D)
EnemyChainArmsBodyUpdate:
    jsr.w EnemyChainArmsBodyLook
    jsr.w EnemyChainArmsOrderWaiting
    bcs .L1
    jsr.w EnemyChainArmsBodyAttack
    jsr.w EnemyChainArmsOrderWaiting
    bcs .L1
    jsr.w EnemyChainArmsBodyHurt
.L1:
    clc
    rts

; @routine C2:578A EnemyChainArmsOrderWaiting
; WHAT IT DOES: Tells whether an arm still has an order waiting.
; HOW: Looks at $81 in the records of both arms.
; WAITS: no.
; Entry: self, the body's record. Exit: true if an order waits.
    %at($C2578A, $C257A2)
EnemyChainArmsOrderWaiting:
    ldy.w actor_owner,x
    lda.w actor_spell_waits+1,y
    bne .L1
    ldy.w actor_script_place,x
    lda.w actor_spell_waits+1,y
    bne .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C2:579E EnemyChainArmsBodyLook
; WHAT IT DOES: Turns the body to the nearest character.
; HOW: While its condition ($190, $60) forbids it, while the pause in $B8 runs, or with a speed ($2D) of 0,
; it looks straight ahead. Else the direction to the character, one of 8, picks a word: the low digit is
; added to animation $18, bits 14 and 15 say how the picture is turned over (bits 6 and 7 of $98).
; WAITS: no.
; Entry: nothing. Exit: the body's record.
    %at($C2579E, $C257B6)
EnemyChainArmsBodyLook:
    jsr.w ActorFindNearestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    lda.w actor_conditions,x
    bit.w #$8003
    bne .L1
    lda.w actor_effect,x
    bit.w #$00E0
    bne .L1
    lda.w actor_attack_choice,x
    bne .L3
    lda.w actor_pause,x
    lsr a
    lsr a
    cmp.w actor_pause,x
    bcc .L4
.L1:
    lda.w #$0018
    cmp.w actor_animation,x
    beq .L2
    jsr.w ActorSetAnimation
.L2:
    rts
.L3:
    dec.w actor_attack_choice,x
    bra .L1
.L4:
    lda.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    asl a
    tax
    lda.l arms_body_looks,x
    ldx.b actor_now
    sta.b boss_scratch_1
    and.w #$000F
    clc
    adc.w #$0018
    cmp.w actor_animation,x
    beq .L5
    jsr.w ActorSetAnimation
    lda.w actor_look,x
    and.w #$FF3F
    sta.b boss_scratch_2
    lda.b boss_scratch_1+1
    and.w #$00C0
    ora.b boss_scratch_2
    sta.w actor_look,x
.L5:
    rts

; @routine C2:581D EnemyChainArmsBodyAttack
; WHAT IT DOES: When its time has come, the body attacks: an arm strikes, or it casts a spell.
; HOW: The time is up when $AD has reached the speed in $2D. With the character under 8 steps of 16 away,
; seven times in eight the arm on his side ($B2 right, $B0 left) is told to strike at him, with the attack
; values of one of four weapon numbers, $60 to $63. Else both arms are called back and by chance (two in
; three) it is a flying spell, number 9 for the first form and 0 or $1B for the second; or one from the
; common list, $0107 at all characters while it has more than a quarter of its hit points, else $020B on
; itself.
; WAITS: no.
; Entry: nothing. Exit: the body's record.
    %at($C2581D, $C25835)
EnemyChainArmsBodyAttack:
    ldx.b actor_now
    lda.w actor_pause,x
    cmp.w actor_rested,x
    bcc .L1
    rts
.L1:
    stz.w actor_rested,x
    lda.w actor_nearest_hero,x
    jsr.w ActorDistanceSteps
    ldx.b actor_now
    cmp.w #$0008
    bcs .L3
    lda.w #$0007
    jsr.w ActorRandom
    ldx.b actor_now
    cmp.w #$0000
    beq .L3
    lda.w #$0008
    sta.w actor_attack_choice,x
    lda.w #$0003
    jsr.w ActorRandom
    clc
    adc.w #$0060
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    asl a
    xba
    clc
    adc.w #$E000
    tay
    lda.w hero_x,y
    cmp.w actor_map_x,x
    bcc .L2
    ldy.w actor_script_place,x
    lda.w #$0003
    sta.w actor_spell_waits+1,y
    lda.w actor_nearest_hero,x
    sta.w actor_nearest_hero,y
    rts
.L2:
    ldy.w actor_owner,x
    lda.w #$0003
    sta.w actor_spell_waits+1,y
    lda.w actor_nearest_hero,x
    sta.w actor_nearest_hero,y
    rts
.L3:
    lda.w #$0020
    sta.w actor_attack_choice,x
    ldy.w actor_owner,x
    lda.w #$0005
    sta.w actor_spell_waits+1,y
    ldy.w actor_script_place,x
    sta.w actor_spell_waits+1,y
    lda.w #$0002
    jsr.w ActorRandom
    sta.b boss_scratch_1
    ldx.b actor_now
    cmp.w #$0000
    beq .L7
    lda.w #$0004
    sta.w actor_nearest_hero,x
    lda.w actor_variant,x
    bne .L4
    lda.w #$0009
    jsr.w EnemyChainArmsBodyCastFlying
    rts
.L4:
    dec.b boss_scratch_1
    lda.b boss_scratch_1
    beq .L5
    lda.w #$0000
    bra .L6
.L5:
    lda.w #$001B
.L6:
    jsr.w EnemyChainArmsBodyCastFlying
    rts
.L7:
    lda.w actor_hit_points_full,x
    lsr a
    lsr a
    cmp.w actor_hit_points,x
    bcs .L8
    lda.w #$0107
    jsr.w EnemyChainArmsBodyCastListed
    rts
.L8:
    lda.w #$020B
    jsr.w EnemyChainArmsBodyCastListed
    rts

; @routine C2:58EF EnemyChainArmsBodyCastFlying
; WHAT IT DOES: Sends a flying spell off from the body.
; HOW: The number is both the weapon number for the attack values and the spell. The spell starts at the
; body's own place (no shift in $0295 and $0297) for the target in $A9.
; WAITS: no.
; Entry: spell, its number. Exit: what the maker of the spell hands back, its record.
    %at($C258EF, $C25907)
EnemyChainArmsBodyCastFlying:
    sta.b boss_scratch_1
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    ldy.w actor_nearest_hero,x
    stz.b actor_scratch_1
    stz.b actor_scratch_2
    lda.b boss_scratch_1
    jsr.w EnemyMakeSpellActor
    rts

; @routine C2:5906 EnemyChainArmsBodyCastListed
; WHAT IT DOES: Casts a spell from the common list if the body has magic points left.
; HOW: Hands the spell on, then notes the caster at $0360. Without magic points it pulls the return address
; and returns for its caller, who had nothing more to do anyway.
; WAITS: no.
; Entry: spell, its number, with who it is for in the high byte. Exit: the body's record; drop when it
; returned for its caller too.
    %at($C25906, $C2591E)
EnemyChainArmsBodyCastListed:
    ldx.b actor_now
    sta.b boss_scratch_1
    sep #$20
    lda.w actor_magic_points,x
    rep #$20
    beq .L1
    lda.b boss_scratch_1
    jsr.w EnemyPrepareSpell
    lda.b actor_now
    sta.w spell_caster
    rts
.L1:
    pla
    rts

; @routine C2:5920 EnemyChainArmsBodySetLimit
; WHAT IT DOES: Works out at how many hit points the body next folds an arm.
; HOW: What it has now less a part of its full number: half for the first form, a sixth for the second; not
; below 0. The division is done by the hardware. The result goes to $BE.
; WAITS: no; the six NOPs give the divider its time.
; Entry: self, the body's record. Exit: nothing.
    %at($C25920, $C25938)
EnemyChainArmsBodySetLimit:
    lda.w actor_hit_points_full,x
    sta.l WRDIVL
    sep #$20
    lda.w actor_variant,x
    bne .L1
    lda.b #$02
    bra .L2
.L1:
    lda.b #$06
.L2:
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    rep #$20
    lda.w actor_hit_points,x
    sec
    sbc.l RDDIVL
    bpl .L3
    lda.w #$0000
.L3:
    sta.w actor_struck_script,x
    rts

; @routine C2:5951 EnemyChainArmsBodyHurt
; WHAT IT DOES: Sees to the hits the body has taken: folds an arm, sets the arms waving, or starts its end.
; HOW: Down to the limit in $BE, the next limit is set and one arm that is not folded folds up: arm 0 is
; tried first when a comparison meant for the character's place says so, else arm 1, then arm 0. The place
; looked at is $7E:0002 plus the number times $200, without the $E000 where the records are, so it is not
; the character's place: a slip in the original. Otherwise a hit since the last frame sets both arms
; waving. When bit 15 of $190 shows that the body is beaten, both arms end too and the body goes to its
; last states.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C25951, $C25969)
EnemyChainArmsBodyHurt:
    ldx.b actor_now
    lda.w actor_struck_script,x
    beq .L3
    cmp.w actor_hit_points,x
    bcc .L3
    jsr.w EnemyChainArmsBodySetLimit
    lda.w actor_struck_choice,x
    sta.w actor_first_script,x
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    asl a
    xba
    tay
    lda.w hero_x,y
    cmp.w actor_map_x,x
    bcc .L1
    ldy.w actor_owner,x
    lda.w actor_mood+1,y
    bmi .L1
    lda.w #$0006
    sta.w actor_spell_waits+1,y
    bra .L4
.L1:
    ldy.w actor_script_place,x
    lda.w actor_mood+1,y
    bmi .L2
    lda.w #$0006
    sta.w actor_spell_waits+1,y
    bra .L4
.L2:
    ldy.w actor_owner,x
    lda.w actor_mood+1,y
    bmi .L3
    lda.w #$0006
    sta.w actor_spell_waits+1,y
    bra .L4
.L3:
    jsr.w ActorWasStruck
    bcc .L4
    ldx.b actor_now
    ldy.w actor_owner,x
    lda.w #$0002
    sta.w actor_spell_waits+1,y
    ldy.w actor_script_place,x
    sta.w actor_spell_waits+1,y
.L4:
    ldx.b actor_now
    lda.w actor_conditions,x
    bmi .L5
    rts
.L5:
    ldy.w actor_owner,x
    lda.w #$0004
    sta.w actor_spell_waits+1,y
    ldy.w actor_script_place,x
    sta.w actor_spell_waits+1,y
    lda.w #lo16(EnemyChainArmsEndUpdate)
    sta.w actor_routine,x
    stz.w actor_state,x
    rts

; @routine C2:59DD EnemyChainArmsEndUpdate
; WHAT IT DOES: One frame of the beaten body.
; HOW: The state in $94 picks the routine: 0 to 2 are the common end of a boss. The six words after those
; are the arms' routines, which the arms find through the same table by the number of an order.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go.
    %at($C259DD, $C259F5)
EnemyChainArmsEndUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyChainArmsEndStateTable,x)

; The jump table of EnemyChainArmsEndUpdate.
    %at($C259E5, $C259FD)
EnemyChainArmsEndStateTable:
    dw lo16(EnemyDefeatBegin)
    dw lo16(EnemyDefeatSparks)
    dw lo16(EnemyDefeatVanish)
    dw lo16(EnemyChainArmHang)
    dw lo16(EnemyChainArmWave)
    dw lo16(EnemyChainArmStrike)
    dw lo16(EnemyChainArmEnd)
    dw lo16(EnemyChainArmReturn)
    dw lo16(EnemyChainArmFold)
