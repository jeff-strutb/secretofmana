; One place, two rules: using an item (American version) or opening a chest (Japanese version).

; @routine C0:54E7 StatusItemUseOrChestOpen
; WHAT IT DOES: In the American version, uses an item on an actor. In the Japanese one, which has its item
; rule elsewhere, a character opens a chest.
; HOW: American: the record rests for 16 turns, damage and blows not yet worked in are forgotten, and a jump
; table by the item's number does the rest. The routines there get the number times 16. Japanese: the opener
; is marked as acting on a chest and stands still for 2 turns, and the chest's number is noted as the one who
; hit him. A table of 5 bytes for each enemy gives the lock's difficulty in the high half of the first byte.
; If the chest's $E184 is not 0, or the difficulty times 8 is below the opener's agility, or else once in two
; times, the trap is off and the chest gives what it holds. Else a message names the trap.
; WAITS: no.
; Entry: American: the item's number (0 to 15) and the actor record. Japanese: the opener's and the chest's
; record offsets. Exit: American: A, of which only the high byte means anything, and the low byte of the
; actor's offset. Japanese: nothing; the way here from the actor code reads no result.
    %at($C054E7, $C0544B)
StatusItemUseOrChestOpen:
    phd
    phb
    php
    rep #$30
    pha
    lda.w #$0300
    tcd
    pla
if !JP == 0
    and.w #$000F
    sta.b rules_new_conditions
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.b #$10
    sta.w actor_rest,x
    lda.b rules_flags
    ora.b #$40
    sta.b rules_flags
    lda.b rules_new_conditions
    asl a
    txy
    stz.w actor_damage,x
    stz.w actor_damage+1,x
    stz.w menu_actor_hit_by,x
    tax
    asl a
    asl a
    asl a
    jmp.w (StatusItemEffectTable,x)
else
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
    bne .J1
    lda.l drop_lock_and_trap,x
    and.b #$F0
    lsr a
    cmp.w actor_agility,y
    bcs .J2
.J1:
    phx
    ldx.b rules_second
    stz.w actor_money,x
    lda.b #$FF
    sta.w object_hit_points+1,x
    plx
    jsr.w EnemyChestGive
    bra EnemyChestReturn
.J2:
    jsr.w StatusRandom
    bit.b #$01
    bne .J1
    ldx.b rules_second
    jsr.w TextSayTrapName
endif

; The jump table of StatusItemUseOrChestOpen.
    %at($C0551C, $C056C3)
StatusItemEffectTable:
    dw lo16(StatusItemHeal)
    dw lo16(StatusItemHeal)
    dw lo16(StatusItemHealAll)
    dw lo16(StatusItemMagic)
    dw lo16(StatusItemCure)
    dw lo16(StatusItemRevive)
    dw lo16(StatusItemReturn)
    dw lo16(StatusItemReturn)
    dw lo16(StatusItemMoogle)
    dw lo16(StatusItemPygmy)
    dw lo16(StatusItemBarrel)
    dw lo16(StatusItemReturn)
    dw lo16(StatusItemReturn)
