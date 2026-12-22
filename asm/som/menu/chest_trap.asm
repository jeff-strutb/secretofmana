; What a chest left by an enemy holds, and what its trap does (Japanese version;
; the American one has this code in another bank).

if !JP
; @routine_jp C0:54C1 EnemyChestReturn
; WHAT IT DOES: The common way out of the chest routines.
; HOW: The original pulls the flags, the data bank and the direct page that the
; routine jumping here had saved. Nothing of that is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C054C1, $C054C1)
EnemyChestReturn:
    plp
    plb
    pld
    rtl
endif

if !JP
; @routine_jp C0:54C5 EnemyChestGive
; WHAT IT DOES: Gives the party what the chest holds: money, a thing for the
; bag or a weapon's orb.
; HOW: A byte of the drop record has a chance of 0 to 7 in 64 (bits 3 to 5) and
; a kind (bits 6 and 7). A random number picks the record's first or second
; thing, and the kind says which of the two are money. A number of $80 or more
; is a weapon's orb: it is noted in the actor's record with result 8, unless
; the weapon has all the orbs it may have now, when thing $40 is given instead.
; If the bag has no room, a message says so.
; WAITS: no.
; Entry: offset of the drop record. Exit: nothing.
    %at($C054C5, $C054C5)
EnemyChestGive:
    lda.l drop_rule,x
    sta.b rules_new_conditions
    and.b #$38
    lsr a
    lsr a
    lsr a
    sta.b rules_scratch
    jsr.w StatusRandom
    and.b #$3F
    cmp.b rules_scratch
    php
    lda.b rules_new_conditions
    and.b #$C0
    beq .J10
    cmp.b #$40
    beq .J2
    cmp.b #$80
    beq .J4
    plp
    bcc .J1
    lda.l drop_first,x
    bra .J6
.J1:
    lda.l drop_second,x
    bra .J12
.J2:
    plp
    bcc .J3
    lda.l drop_first,x
    bra .J6
.J3:
    lda.l drop_second,x
    bra .J6
.J4:
    plp
    bcc .J5
    lda.l drop_first,x
    bra .J12
.J5:
    lda.l drop_second,x
.J6:
    sta.b rules_scratch
    cmp.b #$00
    bmi .J7
    jsl SaveBagAddDoor
    lda.w pack_or_money_refusal
    bne .J9
    lda.b rules_scratch
    clc
    adc.b #$48
    sta.b rules_scratch_second
    jsr.w TextSayThingFound
    rts
.J7:
    ldx.b rules_second
    sec
    sbc.b #$80
    sta.w actor_money+1,x
    rep #$20
    and.w #$00FF
    sep #$20
    tay
    lda.w weapon_orbs_most,y
    sta.b rules_scratch_second
    lda.w weapon_orbs,y
    inc a
    cmp.b rules_scratch_second
    bcc .J8
    lda.b #$40
    bra .J6
.J8:
    lda.b #$08
    sta.w actor_money,x
    rts
.J9:
    lda.b rules_scratch
    clc
    adc.b #$48
    sta.b rules_scratch_second
    jsr.w TextSayThingNoRoom
    rts
.J10:
    plp
    bcc .J11
    lda.l drop_first,x
    bra .J12
.J11:
    lda.l drop_second,x
.J12:
    rep #$20
    and.w #$00FF
    phx
    pha
    jsl StatusMoneyChange
    pla
    plx
    sep #$20
    jsr.w TextSayMoneyInside
    rts
endif

if !JP
; @routine_jp C0:557F EnemyChestSpring
; WHAT IT DOES: The end of a chest being opened: the chest's trap, or its orb,
; works on the character who opened it.
; HOW: The opener is the one of the three characters with bit 2 of $E1FB set;
; with none marked, the one given. The old damage and the two low status bits
; are cleared, the trap's strength is twice the chest's level, and a jump table
; indexed by the chest's $E1C8 does the rest. The new ailments are then put
; into force.
; WAITS: no.
; Entry: the opener's and the chest's record offsets. Exit: nothing.
    %at($C0557F, $C0557F)
EnemyChestSpring:
    phd
    phb
    php
    phx
    phy
    plx
    ply
    jsr.w StatusTakePair
    lda.b #$03
    sta.b rules_scratch
    ldx.w #$0000
    stx.b rules_seed
.J1:
    ldx.b rules_seed
    lda.w actor_marks,x
    bit.b #$04
    beq .J2
    lda.b rules_seed+1
    lsr a
    sta.b rules_second_number
    stx.b rules_second
    bra .J3
.J2:
    inc.b rules_seed+1
    inc.b rules_seed+1
    dec.b rules_scratch
    bne .J1
.J3:
    ldx.b rules_second
    lda.b rules_first_number
    sta.w actor_killer,x
    lda.w actor_condition_now,x
    and.b #$FC
    sta.w actor_condition_now,x
    stz.w actor_damage,x
    stz.w actor_damage+1,x
    stz.w menu_actor_hit_by,x
    lda.w actor_marks,x
    and.b #$FB
    sta.w actor_marks,x
    rep #$20
    lda.w actor_level,x
    asl a
    and.w #$00FF
    sta.b blow_strength_kept
    sep #$20
    lda.w actor_money,y
    asl a
    tax
    jsr.w (EnemyChestTrapTable,x)
    ldx.b rules_second
    jsl StatusAilmentsEnforce
    jmp.w EnemyChestReturn
endif

if !JP
; @routine_jp C0:55FC EnemyChestTrapNone
; WHAT IT DOES: Nothing: the chests whose trap does no harm of its own.
; HOW: An empty entry of the trap table (numbers 0 and 7).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C055FC, $C055FC)
EnemyChestTrapNone:
    rts
endif

if !JP
; @routine_jp C0:55FD EnemyChestTrapRiotGas
; WHAT IT DOES: Riot gas: gives the opener one of three ailments.
; HOW: A random byte times 3, of which the high byte is 0 to 2, picks a word of
; status bits from a table.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C055FD, $C055FD)
EnemyChestTrapRiotGas:
    jsr.w StatusRandom
    sta.l WRMPYA
    lda.b #$03
    sta.l WRMPYB
    lda.b #$00
    xba
    nop
    nop
    lda.l RDMPYH
    asl a
    tax
    rep #$20
    lda.l riot_gas_ailments,x
    ldx.b rules_second
    ora.w actor_condition_now,x
    sta.w actor_condition_now,x
    sep #$20
    rts
endif

if !JP
; @routine_jp C0:562C EnemyChestTrapHurt
; WHAT IT DOES: The punching glove and the bomb: damage.
; HOW: The opener's level plus 1 to 8, as damage still to be taken.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0562C, $C0562C)
EnemyChestTrapHurt:
    ldx.b rules_second
    jsr.w StatusRandom
    rep #$20
    and.w #$0007
    clc
    adc.w actor_level,x
    and.w #$00FF
    inc a
    sta.w actor_damage,x
    sep #$20
    rts
endif

if !JP
; @routine_jp C0:5644 EnemyChestTrapPoison
; WHAT IT DOES: The poison needles: poisons the opener.
; HOW: Sets status bit 13.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05644, $C05644)
EnemyChestTrapPoison:
    ldx.b rules_second
    lda.w actor_condition_now+1,x
    ora.b #$20
    sta.w actor_condition_now+1,x
    rts
endif

if !JP
; @routine_jp C0:564F EnemyChestTrapStone
; WHAT IT DOES: The stone trap: petrifies the opener.
; HOW: Sets status bit 6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0564F, $C0564F)
EnemyChestTrapStone:
    ldx.b rules_second
    lda.b #$40
    ora.w actor_condition_now,x
    sta.w actor_condition_now,x
    rts
endif

if !JP
; @routine_jp C0:565A EnemyChestTrapDoom
; WHAT IT DOES: The doom trap: kills the opener once in eight times, else
; leaves one hit point and the message that he is still alive.
; HOW: Death is damage as great as the hit points left.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0565A, $C0565A)
EnemyChestTrapDoom:
    ldx.b rules_second
    jsr.w StatusRandom
    bit.b #$07
    bne .J1
    rep #$20
    lda.w object_hit_points,x
    sta.w actor_damage,x
    stz.w actor_healing,x
    sep #$20
    rts
.J1:
    lda.b #$01
    sta.w object_hit_points,x
    stz.w object_hit_points+1,x
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    jsr.w TextSayStillAlive
    rts
endif

if !JP
; @routine_jp C0:5683 EnemyChestShowOrb
; WHAT IT DOES: The chest held a weapon's orb: starts the event that gives it.
; HOW: Calls the routine at C1:8000 with 5 in the high byte and the weapon's
; number in the low one.
; WAITS: no.
; Entry: the chest's record offset. Exit: nothing.
    %at($C05683, $C05683)
EnemyChestShowOrb:
    lda.b #$05
    xba
    lda.w actor_money+1,y
    jsl low(EventDoorStart)
    rts
endif

; The jump table of EnemyChestSpring.
if !JP
    %at($C055EA, $C055EA)
EnemyChestTrapTable:
    dw lo16(EnemyChestTrapNone)
    dw lo16(EnemyChestTrapRiotGas)
    dw lo16(EnemyChestTrapHurt)
    dw lo16(EnemyChestTrapPoison)
    dw lo16(EnemyChestTrapHurt)
    dw lo16(EnemyChestTrapStone)
    dw lo16(EnemyChestTrapDoom)
    dw lo16(EnemyChestTrapNone)
    dw lo16(EnemyChestShowOrb)
endif
