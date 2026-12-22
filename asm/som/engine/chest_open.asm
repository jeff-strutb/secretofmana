; A character opens a chest an enemy left: the lock, and what the chest gives. The Japanese version has
; this code in the bank of the fighting rules.

if !JP == 0
; @routine C8:E0B0 StatusChestOpen
; WHAT IT DOES: A character lays hands on a chest: either the trap is off and the chest gives what it holds,
; or a message names the trap.
; HOW: The opener is marked as acting on a chest and stands still for 2 turns, and the chest's number is
; noted as the one who hit him. The drop table has 5 bytes a chest number, with the lock's difficulty in the
; high half of the first byte. The trap is off if the chest's $E184 is not 0, if the difficulty times 8 is
; below the opener's agility, or else once in two times.
; WAITS: no.
; Entry: the record offsets of the opener and of the chest. Exit: nothing.
    %at($C8E0B0, $C8E0B0)
StatusChestOpen:
    phd
    phb
    php
    rep #$30
    pha
    lda.w #$0300
    tcd
    pla
    sta.b rules_first
    stx.b rules_second
    tay
    sep #$20
    lda.w actor_condition_now,y
    ora.b #$01
    sta.w actor_condition_now,y
    lda.b #$02
    sta.w actor_ailment_timers+2,y
    lda.w actor_marks,y
    ora.b #$06
    sta.w actor_marks,y
    lda.b rules_second+1
    lsr a
    sta.w actor_attacker,y
    lda.w object_hit_points_most,x
    pha
    lda.w actor_drop_number,x
    sta.l WRMPYA
    lda.b #$05
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tax
    sep #$20
    pla
    bne .L1
    lda.l drop_lock_and_trap,x
    and.b #$F0
    lsr a
    cmp.w actor_agility,y
    bcs .L2
.L1:
    phx
    ldx.b rules_second
    stz.w actor_chest_outcome,x
    lda.b #$FF
    sta.w object_hit_points+1,x
    plx
    jsr.w StatusChestGive
    bra StatusChestReturn
.L2:
    jsl StatusRandomByteFar
    bit.b #$01
    bne .L1
    ldx.b rules_second
    jsl TextSayTrapName
endif

if !JP == 0
; @routine C8:E128 StatusChestReturn
; WHAT IT DOES: The common way out of the two chest rules.
; HOW: The original pulls the flags, the data bank and the direct page that the routine jumping here had
; saved. Nothing of that is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C8E128, $C8E128)
StatusChestReturn:
    plp
    plb
    pld
    rtl
endif

if !JP == 0
; @routine C8:E12C StatusChestGive
; WHAT IT DOES: Gives the party what the chest holds: money, a thing for the bag or a weapon's orb.
; HOW: The second byte of the drop record has a chance of 0 to 7 in 64 (bits 3 to 5) and a kind (bits 6
; and 7). A random number picks the record's first or second thing, and the kind says which of the two are
; money. A number of $80 or more is a weapon's orb: it is noted in the chest's record with result 8, unless
; the weapon has all the orbs it may have now, when thing $40 is given instead. If the bag has no room, a
; message says so. A bug: the routine for the money pays instead of adding when X's low byte is $37, and X is
; still the drop record's offset here, so that money from record 11 is taken from the party.
; WAITS: no.
; Entry: the drop record's offset. Exit: nothing.
    %at($C8E12C, $C8E12C)
StatusChestGive:
    lda.l drop_rule,x
    sta.b rules_scratch_fifth
    and.b #$38
    lsr a
    lsr a
    lsr a
    sta.b rules_scratch
    jsl StatusRandomByteFar
    and.b #$3F
    cmp.b rules_scratch
    php
    lda.b rules_scratch_fifth
    and.b #$C0
    bne .L1
    jmp.w .L11
.L1:
    cmp.b #$40
    beq .L3
    cmp.b #$80
    beq .L5
    plp
    bcc .L2
    lda.l drop_first,x
    bra .L7
.L2:
    lda.l drop_second,x
    bra .L13
.L3:
    plp
    bcc .L4
    lda.l drop_first,x
    bra .L7
.L4:
    lda.l drop_second,x
    bra .L7
.L5:
    plp
    bcc .L6
    lda.l drop_first,x
    bra .L13
.L6:
    lda.l drop_second,x
.L7:
    sta.b rules_scratch
    cmp.b #$00
    bmi .L8
    jsl SaveBagAddDoor
    lda.w event_flags+15
    bne .L10
    lda.b rules_scratch
    clc
    adc.b #$48
    sta.b rules_scratch_second
    jsl TextSayThingFound
    rts
.L8:
    ldx.b rules_second
    sec
    sbc.b #$80
    sta.w actor_drop_weapon,x
    rep #$20
    and.w #$00FF
    sep #$20
    tay
    lda.w event_flags+192,y
    sta.b rules_scratch_second
    lda.w event_flags+184,y
    inc a
    cmp.b rules_scratch_second
    bcc .L9
    lda.b #$40
    bra .L7
.L9:
    lda.b #$08
    sta.w actor_chest_outcome,x
    rts
.L10:
    lda.b rules_scratch
    clc
    adc.b #$48
    sta.b rules_scratch_second
    jsl TextSayThingNoRoom
    rts
.L11:
    plp
    bcc .L12
    lda.l drop_first,x
    bra .L13
.L12:
    lda.l drop_second,x
.L13:
    rep #$20
    and.w #$00FF
    phx
    pha
    jsl StatusMoneyChange
    pla
    plx
    sep #$20
    jsl TextSayMoneyInside
    rts
endif
