; The boss drawn on the turning layer, whose size goes with its hit points: its states, spells and end.

; @routine C2:8455 EnemyZoomBossUpdate
; WHAT IT DOES: Runs the boss's state for this frame, and keeps its magic full.
; HOW: Both magic bytes ($186) are set to 99 every frame. The state number ($94) picks the routine: start,
; wander, attack, hit, three steps of the end.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the boss is done.
    %at($C28455, $C2844A)
EnemyZoomBossUpdate:
    lda.w #$6363
    sta.w actor_magic_points,x
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyZoomBossStateTable,x)

; @routine C2:8471 EnemyZoomBossStart
; WHAT IT DOES: State 0: brings the boss into play with the follower that draws it and two actors for
; colours.
; HOW: Animation $10B, fields $70 and $1E at 8, no spell remembered, $62 at -12 and $45 at 12. The follower
; gets the boss's place, 16 higher, its form and its record; the boss keeps the follower's in $B4. Then the
; size the picture begins with, the glow and one more actor, and state 1 at once. If no actor is free the
; maker hands back 9 in place of a record and the words go to that offset.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C28471, $C28466)
EnemyZoomBossStart:
    ldx.b actor_now
    sep #$20
    lda.b #$FF
    sta.w hero_stun,x
    rep #$20
    inc.w actor_state,x
    lda.w #$010B
    jsr.w ActorSetAnimation
    lda.w #$0008
    sta.w actor_flags,x
    lda.w #$0008
    sta.w actor_body_size,x
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
    stz.w actor_owner,x
    stz.w actor_move_choice,x
    lda.w #$FFF4
    sta.w actor_burst_offset,x
    eor.b word_ones
    inc a
    sta.w actor_height,x
    lda.b word_ones
    sta.w actor_messages_off
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sec
    sbc.w #$0010
    sta.b actor_scratch_2
    lda.w actor_variant,x
    sta.b actor_scratch_3
    txa
    sta.b actor_scratch_4
    ldx.w #lo16(EnemyZoomFollowerUpdate)
    ldy.w #$290D
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_variant,x
    lda.b actor_scratch_4
    sta.w actor_move_choice,x
    txa
    ldx.b actor_now
    sta.w actor_start_routine,x
    jsr.w EnemyZoomBossSetSize
    ldx.w #lo16(EffectGlowUpdate)
    ldy.w #$B821
    jsr.w ActorMake
    ldx.w #lo16(ActorHelperFarUpdate)
    ldy.w #$2A20
    jsr.w ActorMake

; @routine C2:84FC EnemyZoomBossWander
; WHAT IT DOES: State 1: goes slowly after the farthest character until it is time to attack.
; HOW: A hit sends it to state 3. When the count $AD is up to the waiting time in $2D it goes to state 2,
; without a step in that frame. The first form changes its nature after each thing it has sent out ($B6).
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C284FC, $C284F1)
EnemyZoomBossWander:
    ldx.b actor_now
    jsr.w EnemyZoomBossHit
    bcs .L2
    lda.w actor_rested,x
    cmp.w actor_pause,x
    bcc .L1
    inc.w actor_state,x
    clc
    rts
.L1:
    lda.w actor_variant,x
    bne .L2
    lda.w actor_move_choice,x
    cmp.w #$0001
    bcc .L2
    stz.w actor_move_choice,x
    jsr.w EnemyZoomBossChangeNature
.L2:
    jsr.w EnemyZoomBossStep
    clc
    rts

; @routine C2:8528 EnemyZoomBossChangeNature
; WHAT IT DOES: The boss takes on another nature, seen in its colour, with a sound.
; HOW: One of four by chance; the one it has already changes nothing. The nature is kept in $B0 and picks the
; word for $192 from a table. Its palette ($5B and up) is noted for colour set 7, where an actor made for it
; brings the colours in, and goes into colour set 13 at once. Sound $86.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C28528, $C2851D)
EnemyZoomBossChangeNature:
    stz.w actor_frames,x
    lda.w #$0003
    jsr.w ActorRandom
    ldx.b actor_now
    cmp.w actor_owner,x
    beq .L1
    sta.w actor_owner,x
    asl a
    tax
    lda.l enemy_zoom_boss_natures,x
    ldx.b actor_now
    sta.w actor_family_and_elements,x
    lda.w actor_owner,x
    clc
    adc.w #$005B
    ldx.w #$0007
    sep #$20
    sta.w colour_row_palettes,x
    rep #$20
    txy
    tax
    lda.w #$0010
    jsr.w EffectFadeStart
    lda.w #$0086
    jsr.w SoundActorEffect
    ldx.b actor_now
    lda.w actor_owner,x
    clc
    adc.w #$005B
    ldx.w #$000D
    jsr.w EffectColorsSet
.L1:
    rts

; @routine C2:857D EnemyZoomBossHit
; WHAT IT DOES: Sends the boss to its hit state when it has been hit.
; HOW: Two routines take the record's hit marks; the answer of the first is not looked at. State 3, $FFFF in
; $B2, which makes the picture shake faster, and the frame count from 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: the actor's record, and true if it was hit.
    %at($C2857D, $C28572)
EnemyZoomBossHit:
    jsr.w ActorTakeSecondMark
    jsr.w ActorWasStruck
    bcc .L1
    ldx.b actor_now
    lda.w #$0003
    sta.w actor_state,x
    lda.b word_ones
    sta.w actor_script_place,x
    stz.w actor_frames,x
    sec
.L1:
    rts

; @routine C2:8597 EnemyZoomBossStep
; WHAT IT DOES: One step, one dot long, towards the farthest character.
; HOW: The direction, one of eight, picks the step across and the step down from a table.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28597, $C2858C)
EnemyZoomBossStep:
    jsr.w ActorFindFarthestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    jsr.w ActorHeroDirection8
    ldx.b actor_now
    sta.w actor_hero_direction,x
    asl a
    asl a
    tax
    lda.l enemy_zoom_boss_steps,x
    sta.b actor_scratch_1
    lda.l enemy_zoom_boss_steps+2,x
    sta.b actor_scratch_2
    ldx.b actor_now
    lda.b actor_scratch_1
    clc
    adc.w actor_map_x,x
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    clc
    adc.w actor_map_y,x
    sta.w actor_map_y,x
    rts

; @routine C2:85EB EnemyZoomBossAttack
; WHAT IT DOES: State 2: one attack on the farthest character, then back to wandering.
; HOW: The first form casts a spell one time in four, else it sends out a thing of its nature and notes that
; in $B6. The second form casts back the spell last cast on it, if that is one it knows; if not, one
; time in two it casts one of four, which are all spell $07.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C285EB, $C285E0)
EnemyZoomBossAttack:
    ldx.b actor_now
    jsr.w ActorSetAttackWait
    stz.w actor_rested,x
    jsr.w ActorFindFarthestHero
    ldx.b actor_now
    sta.w actor_nearest_hero,x
    lda.w actor_variant,x
    bne .L2
    lda.w #$0003
    jsr.w ActorRandom
    bne .L1
    jsr.w EnemyZoomBossCastRandom
    ldx.b actor_now
    dec.w actor_state,x
    clc
    rts
.L1:
    jsr.w EnemyZoomBossSendOut
    ldx.b actor_now
    inc.w actor_move_choice,x
    dec.w actor_state,x
    clc
    rts
.L2:
    jsr.w EnemyZoomBossKnowsSpell
    bcs .L3
    and.w #$00FF
    ora.w #$0000
    jsr.w EnemyPrepareSpell
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L4
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
    bra .L4
.L3:
    lda.w #$0001
    jsr.w ActorRandom
    bne .L4
    lda.w #$0003
    jsr.w ActorRandom
    tax
    lda.l enemy_zoom_boss_other_spells,x
    and.w #$00FF
    ora.w #$0000
    ldx.b actor_now
    jsr.w EnemyPrepareSpell
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L4
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L4:
    ldx.b actor_now
    dec.w actor_state,x
    clc
    rts

; @routine C2:867A EnemyZoomBossKnowsSpell
; WHAT IT DOES: Tells whether the spell last cast on the boss is one it can cast back.
; HOW: The spell's number is in $0A of the record. It is looked for in a list of ten. When it is found $0A is
; set to $FF, so that each spell comes back once.
; WAITS: no.
; Entry: self, the actor's record. Exit: the spell and false when it is known, else the list's last entry and
; true; the actor's record; a word whose high byte is 0.
    %at($C2867A, $C2866F)
EnemyZoomBossKnowsSpell:
    lda.w hero_stun,x
    sep #$30
    sta.b actor_scratch_1
    ldx.b #$00
.L1:
    lda.l enemy_zoom_boss_known_spells,x
    cmp.b actor_scratch_1
    beq .L2
    inx
    cpx.b #$0A
    bcc .L1
    rep #$30
    ldx.b actor_now
    sec
    rts
.L2:
    rep #$10
    ldx.b actor_now
    lda.b #$FF
    sta.w hero_stun,x
    lda.b actor_scratch_1
    rep #$20
    clc
    rts

; @routine C2:86B3 EnemyZoomBossCastRandom
; WHAT IT DOES: The first form casts a spell on its target.
; HOW: One of seven entries by chance: spell $24 or $25, three in seven each, or $26.
; WAITS: no.
; Entry: spare, only passed on to the spell. Exit: nothing.
    %at($C286B3, $C286A8)
EnemyZoomBossCastRandom:
    lda.w #$0006
    jsr.w ActorRandom
    tax
    lda.l enemy_zoom_boss_spells,x
    and.w #$00FF
    ora.w #$0000
    ldx.b actor_now
    jsr.w EnemyPrepareSpell
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    lda.b actor_now
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    rts

; @routine C2:86E4 EnemyZoomBossSendOut
; WHAT IT DOES: The first form sends out a thing of its nature at its target.
; HOW: The nature ($B0) picks the attack's number, $53 to $56. The missile starts at the boss's place and
; gets the target's number and record, the boss's record, 1 in $70 and no speed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C286E4, $C286D9)
EnemyZoomBossSendOut:
    ldx.b actor_now
    sep #$20
    stz.w actor_has_hit,x
    rep #$20
    lda.w actor_owner,x
    tax
    lda.l enemy_zoom_boss_attacks,x
    and.w #$00FF
    ldx.b actor_now
    jsl StatusDoorActorSetKind
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_nearest_hero,x
    sta.b actor_scratch_3
    xba
    asl a
    clc
    adc.w #$E000
    sta.b actor_scratch_4
    ldx.w #lo16(EnemyMissileUpdate)
    ldy.w #$AA01
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    lda.b actor_scratch_3
    sta.w actor_nearest_hero,x
    lda.b actor_now
    sta.w actor_owner,x
    lda.b actor_scratch_4
    sta.w actor_script_place,x
    lda.w #$0001
    sta.w actor_flags,x
    stz.w actor_speed_x,x
    stz.w actor_speed_y,x
    rts

; @routine C2:874A EnemyZoomBossRecover
; WHAT IT DOES: State 3: stands still for 12 frames after a hit, then goes on or begins its end.
; HOW: Beaten, it goes to state 4. Else back to state 1, the shaking of the picture slow again, and the size
; is worked out anew from the hit points left.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C2874A, $C2873F)
EnemyZoomBossRecover:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$000C
    bcc .L2
    jsr.w EnemyHasFallen
    bcc .L1
    inc.w actor_state,x
    clc
    rts
.L1:
    lda.w #$0001
    sta.w actor_state,x
    stz.w actor_script_place,x
    jsr.w EnemyZoomBossSetSize
.L2:
    clc
    rts

; @routine C2:876C EnemyZoomBossSetSize
; WHAT IT DOES: Sets the boss's size from its hit points.
; HOW: The form ($42) picks one of two routines: the first form shrinks as it loses hit points, the second
; grows.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C2876C, $C28761)
EnemyZoomBossSetSize:
    lda.w actor_variant,x
    asl a
    tax
    jmp.w (EnemyZoomBossSizeTable,x)

; @routine C2:8778 EnemyZoomBossSizeByLoss
; WHAT IT DOES: The first form's size: the more hit points it has lost, the higher the picture's size number.
; HOW: The share lost, as a part of $100, plus $80 is the goal the follower brings the size number to; a
; higher number draws a smaller picture. The number of the body's size ($1E) is 8 plus four times the
; share, 12 at most.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28778, $C2876D)
EnemyZoomBossSizeByLoss:
    ldx.b actor_now
    stz.b multiply_a
    stz.b multiply_a_high
    stz.b multiply_b_high
    lda.w actor_hit_points_full,x
    sta.b multiply_b
    sec
    sbc.w actor_hit_points,x
    sta.b multiply_a+1
    jsr.w ActorDivideLongs
    lda.b product_low
    clc
    adc.w #$0080
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_start_routine,x
    tax
    lda.b actor_scratch_1
    sta.w actor_attack_choice,x
    lda.w #$0004
    sta.b multiply_a
    lda.b product_low
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    cmp.w #$0004
    bcc .L1
    lda.w #$0004
.L1:
    ldx.b actor_now
    clc
    adc.w #$0008
    sta.w actor_body_size,x
    rts

; @routine C2:87C1 EnemyZoomBossSizeByLife
; WHAT IT DOES: The second form's size: the fewer hit points it has left, the lower the picture's size
; number.
; HOW: The share left, as a part of $100, times $CC / $100 plus $33 is the goal the follower brings the size
; number to; a lower number draws a larger picture. The number of the body's size ($1E) is 12 plus four times
; that goal's share of $100, 16 at most.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C287C1, $C287B6)
EnemyZoomBossSizeByLife:
    ldx.b actor_now
    stz.b multiply_a
    stz.b multiply_a_high
    stz.b multiply_b_high
    lda.w actor_hit_points,x
    sta.b multiply_a+1
    lda.w actor_hit_points_full,x
    sta.b multiply_b
    jsr.w ActorDivideLongs
    lda.b product_low
    sta.b actor_scratch_1
    sta.b multiply_a
    lda.w #$00CC
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    clc
    adc.w #$0033
    sta.b actor_scratch_1
    ldx.b actor_now
    lda.w actor_start_routine,x
    tax
    lda.b actor_scratch_1
    sta.w actor_attack_choice,x
    lda.w #$0004
    sta.b multiply_a
    lda.b actor_scratch_1
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    cmp.w #$0004
    bcc .L1
    lda.w #$0004
.L1:
    ldx.b actor_now
    clc
    adc.w #$000C
    sta.w actor_body_size,x
    rts

; @routine C2:8817 EnemyZoomBossDeathStart
; WHAT IT DOES: State 4: starts the end every boss has.
; HOW: Waits until the low byte of field $60 is 0.
; WAITS: no.
; Entry: nothing. Exit: false, the boss stays.
    %at($C28817, $C2880C)
EnemyZoomBossDeathStart:
    ldx.b actor_now
    lda.w actor_effect,x
    and.w #$00FF
    bne .L1
    inc.w actor_state,x
    jsr.w EnemyDefeatFlash
.L1:
    clc
    rts

; @routine C2:8829 EnemyZoomBossDeathUnused
; WHAT IT DOES: A step of a boss's end that nothing uses: 48 frames of flashing and blasts.
; HOW: At frame 24 the actor is handed to the main program's routine for a beaten enemy. Up to frame 48 its
; colours run and every fourth frame there is a blast; then $A7 is cleared, the next state follows and sound
; order $8A00 is given.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C28829, $C2881E)
EnemyZoomBossDeathUnused:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bne .L1
    jsl StatusDoorActorEnd
    ldx.b actor_now
    lda.w actor_frames,x
.L1:
    cmp.w #$0030
    bcs .L3
    and.w #$0003
    bne .L2
    jsr.w EnemyDefeatMakeFlash
.L2:
    jsr.w ActorTurnRowColours
    clc
    rts
.L3:
    stz.w actor_shadow_size,x
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$8A00
    jsr.w ActorAskForMessage
    clc
    rts

; @routine C2:885F EnemyZoomBossMessageUnused
; WHAT IT DOES: The last step of a boss's end that nothing uses: starts the event that follows the fight.
; HOW: Waits while bit 7 of any of $D9 to $DB or bit 5 of $1D04 is set. The event is $72 of the record, if
; any. The original leaves carry set when it is done.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2885F, $C28854)
EnemyZoomBossMessageUnused:
    lda.w player_hero_bits
    ora.w player_hero_bits+1
    ora.w player_hero_bits+2
    bit.w #$0080
    bne .L2
    lda.w text_status
    bit.w #$0020
    bne .L2
    ldx.b actor_now
    lda.w actor_end_event,x
    beq .L1
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
.L1:
    sec
    rts
.L2:
    clc
    rts

; The jump table of EnemyZoomBossUpdate.
    %at($C28463, $C28458)
EnemyZoomBossStateTable:
    dw lo16(EnemyZoomBossStart)
    dw lo16(EnemyZoomBossWander)
    dw lo16(EnemyZoomBossAttack)
    dw lo16(EnemyZoomBossRecover)
    dw lo16(EnemyZoomBossDeathStart)
    dw lo16(EnemyDefeatSparks)
    dw lo16(EnemyDefeatVanish)

; The jump table of EnemyZoomBossSetSize.
    %at($C28774, $C28769)
EnemyZoomBossSizeTable:
    dw lo16(EnemyZoomBossSizeByLoss)
    dw lo16(EnemyZoomBossSizeByLife)
