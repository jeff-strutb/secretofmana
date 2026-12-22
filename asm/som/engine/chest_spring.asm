; What the trap of an opened chest does. The Japanese version has this code in the bank of the fighting
; rules.

if !JP == 0
; @routine C8:E1ED StatusChestSpring
; WHAT IT DOES: The end of a chest being opened: the chest's trap, or its orb, works on the character who
; opened it.
; HOW: The opener is the one of the three characters with bit 2 of $E1FB set; with none marked, the one
; given. His old damage and the two bits of a fall are cleared, the strength that ailments get their time
; from is twice his level, and a jump table by the chest's $E1C8 does the rest. The new ailments are then
; put into force.
; WAITS: as the event for an orb does.
; Entry: the record offsets of the opener and of the chest. Exit: nothing.
    %at($C8E1ED, $C8E1ED)
StatusChestSpring:
    phd
    phb
    php
    phx
    phy
    plx
    ply
    jsl StatusTakePairFar
    lda.b #$03
    sta.b rules_scratch
    ldx.w #$0000
    stx.b chest_member
.L1:
    ldx.b chest_member
    lda.w actor_marks,x
    bit.b #$04
    beq .L2
    lda.b chest_member+1
    lsr a
    sta.b rules_second_number
    stx.b rules_second
    bra .L3
.L2:
    inc.b chest_member+1
    inc.b chest_member+1
    dec.b rules_scratch
    bne .L1
.L3:
    ldx.b rules_second
    lda.b rules_first_number
    sta.w actor_killer,x
    lda.w actor_condition_now,x
    and.b #$FC
    sta.w actor_condition_now,x
    stz.w actor_damage,x
    stz.w actor_damage+1,x
    stz.w object_hit_by,x
    lda.w actor_marks,x
    and.b #$FB
    sta.w actor_marks,x
    rep #$20
    lda.w actor_level,x
    asl a
    and.w #$00FF
    sta.b rules_strength
    sep #$20
    lda.w actor_chest_outcome,y
    asl a
    tax
    jsr.w (StatusChestTrapTable,x)
    ldx.b rules_second
    jsl StatusAilmentsEnforce
    jmp.w StatusChestReturn
endif

if !JP == 0
; @routine C8:E26B StatusTrapNone
; WHAT IT DOES: Nothing: the chests whose trap does no harm of its own.
; HOW: An empty entry of the trap table (numbers 0 and 7).
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E26B, $C8E26B)
StatusTrapNone:
    rts
endif

if !JP == 0
; @routine C8:E26C StatusTrapGas
; WHAT IT DOES: The gas trap: gives the opener one of three ailments.
; HOW: The high byte of a random byte times 3 is 0 to 2 and picks a word of ailment bits from a table.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E26C, $C8E26C)
StatusTrapGas:
    jsl StatusRandomByteFar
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
    lda.l trap_gas_ailments,x
    ldx.b rules_second
    ora.w actor_condition_now,x
    sta.w actor_condition_now,x
    sep #$20
    rts
endif

if !JP == 0
; @routine C8:E29C StatusTrapHurt
; WHAT IT DOES: The two traps that do damage (numbers 2 and 4 of the table).
; HOW: The opener's level plus 1 to 8, as damage still to be taken.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E29C, $C8E29C)
StatusTrapHurt:
    ldx.b rules_second
    jsl StatusRandomByteFar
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

if !JP == 0
; @routine C8:E2B5 StatusTrapPoison
; WHAT IT DOES: The poison trap: poisons the opener.
; HOW: Sets ailment bit 13.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E2B5, $C8E2B5)
StatusTrapPoison:
    ldx.b rules_second
    lda.w actor_condition_now+1,x
    ora.b #$20
    sta.w actor_condition_now+1,x
    rts
endif

if !JP == 0
; @routine C8:E2C0 StatusTrapStone
; WHAT IT DOES: The stone trap: petrifies the opener.
; HOW: Sets ailment bit 6.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E2C0, $C8E2C0)
StatusTrapStone:
    ldx.b rules_second
    lda.b #$40
    ora.w actor_condition_now,x
    sta.w actor_condition_now,x
    rts
endif

if !JP == 0
; @routine C8:E2CB StatusTrapDoom
; WHAT IT DOES: The doom trap: kills the opener once in eight times, else leaves one hit point and the
; message that he is still alive.
; HOW: Death is damage as great as the hit points left, with any healing forgotten.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E2CB, $C8E2CB)
StatusTrapDoom:
    ldx.b rules_second
    jsl StatusRandomByteFar
    bit.b #$07
    bne .L1
    rep #$20
    lda.w object_hit_points,x
    sta.w actor_damage,x
    stz.w actor_healing,x
    sep #$20
    rts
.L1:
    lda.b #$01
    sta.w object_hit_points,x
    stz.w object_hit_points+1,x
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    jsl TextSayStillAlive
    rts
endif

if !JP == 0
; @routine C8:E2F6 StatusChestShowOrb
; WHAT IT DOES: The chest held a weapon's orb: starts the event that gives it.
; HOW: The events for the eight weapons start at $500.
; WAITS: as the event does.
; Entry: the chest's record offset. Exit: nothing.
    %at($C8E2F6, $C8E2F6)
StatusChestShowOrb:
    lda.b #$05
    xba
    lda.w actor_drop_weapon,y
    jsl low(EventDoorStart)
    rts
endif

; The jump table of StatusChestSpring.
if !JP == 0
    %at($C8E259, $C8E259)
StatusChestTrapTable:
    dw lo16(StatusTrapNone)
    dw lo16(StatusTrapGas)
    dw lo16(StatusTrapHurt)
    dw lo16(StatusTrapPoison)
    dw lo16(StatusTrapHurt)
    dw lo16(StatusTrapStone)
    dw lo16(StatusTrapDoom)
    dw lo16(StatusTrapNone)
    dw lo16(StatusChestShowOrb)
endif
