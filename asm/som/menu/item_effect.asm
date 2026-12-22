; What a used item does to the one it is used on: hit points, magic points, ailments.

if !JP
; @routine_jp C0:568E StatusItemUse
; WHAT IT DOES: Uses an item on a character.
; HOW: Marks the record as changed, forgets damage not yet taken, and jumps
; through a table by the item's number. The routines there get the number times
; 16, whose place in the table at D0:4152 holds the points the item gives back.
; WAITS: no.
; Entry: the item's number (0 to 15) and the record's offset. Exit: only the
; high byte of the word means anything; the offset's low byte.
    %at($C0568E, $C0568E)
StatusItemUse:
    phd
    phb
    php
    rep #$30
    pha
    lda.w #$0300
    tcd
    pla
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
endif

; @routine C0:5536 StatusItemHeal
; WHAT IT DOES: The items that give back some hit points.
; HOW: Adds the item's points to those still to be given. Does nothing for one
; who has no hit points left.
; WAITS: no.
; Entry: the item's offset in its table and the record's offset. Exit: the new
; sum, or 0.
    %at($C05536, $C056DD)
StatusItemHeal:
    tax
    rep #$20
    lda.w object_hit_points,y
    beq StatusItemReturn
    lda.l item_points,x
    and.w #$00FF
    clc
    adc.w actor_healing,y
    sta.w actor_healing,y

; @routine C0:554C StatusItemReturn
; WHAT IT DOES: The common way out of the item routines, and the table's entry
; for items that do nothing here.
; HOW: The original pulls the flags, the data bank and the direct page saved at
; the start. Nothing of that is left in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0554C, $C056F3)
StatusItemReturn:
    plp
    plb
    pld
    rtl

; @routine C0:5550 StatusItemHealAll
; WHAT IT DOES: The item that gives back all hit points.
; HOW: The most hit points the character can have are the points to be given.
; WAITS: no.
; Entry: the record's offset. Exit: those points.
    %at($C05550, $C056F7)
StatusItemHealAll:
    rep #$20
    lda.w object_hit_points_most,y
    sta.w actor_healing,y
    bra StatusItemReturn

; @routine C0:555A StatusItemMagic
; WHAT IT DOES: The item that gives back magic points.
; HOW: Adds the item's points to the magic points still to be given, one byte
; wide. Does nothing for one who has no hit points left.
; WAITS: no.
; Entry: the item's offset in its table and the record's offset. Exit: only the
; high byte means anything, that of the hit points.
    %at($C0555A, $C05701)
StatusItemMagic:
    rep #$20
    tax
    lda.w object_hit_points,y
    beq StatusItemReturn
    sep #$20
    lda.l item_points,x
    and.b #$FF
    clc
    adc.w actor_magic_gain,y
    sta.w actor_magic_gain,y
    bra StatusItemReturn

; @routine C0:5573 StatusItemCure
; WHAT IT DOES: The item that cures every ailment but death.
; HOW: Sets the five ailment timers to their last step and clears all status
; bits except the top one.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C05573, $C0571A)
StatusItemCure:
    lda.b #$01
    sta.w actor_ailment_timers,y
    sta.w actor_ailment_timers+1,y
    sta.w actor_ailment_timers+2,y
    sta.w actor_ailment_timers+3,y
    sta.w actor_ailment_timers+4,y
    lda.b #$00
    sta.w actor_condition_now,y
    lda.w actor_condition_now+1,y
    and.b #$80
    sta.w actor_condition_now+1,y

; @routine C0:5591 StatusItemReturnNear
; WHAT IT DOES: A step to the common way out, within a branch's reach.
; HOW: A branch.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05591, $C05738)
StatusItemReturnNear:
    bra StatusItemReturn

; @routine C0:5593 StatusItemRevive
; WHAT IT DOES: The item that brings a character back to life.
; HOW: Clears the death bit, gives all hit points at once and as points to be
; given, and forgets damage and magic points still to come.
; WAITS: no.
; Entry: the record's offset. Exit: 0.
    %at($C05593, $C0573A)
StatusItemRevive:
    lda.w actor_condition_now+1,y
    and.b #$7F
    sta.w actor_condition_now+1,y
    rep #$20
    lda.w object_hit_points_most,y
    sta.w actor_healing,y
    sta.w object_hit_points,y
    lda.w #$0000
    sta.w actor_damage,y
    sta.w actor_magic_loss,y
    jmp.w StatusItemReturn

; @routine C0:55B2 StatusItemMoogle
; WHAT IT DOES: The item that turns a character into a moogle, or back.
; HOW: Flips status bit 12; when it is now set, the ailment's timer is set to
; its longest.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C055B2, $C05759)
StatusItemMoogle:
    lda.b #$10
    eor.w actor_condition_now+1,y
    sta.w actor_condition_now+1,y
    lda.w actor_condition_now+1,y
    bit.b #$10
    beq StatusItemReturnNear
    lda.b #$FF
    sta.w actor_ailment_timers+3,y
    plp
    plb
    pld
    rtl

; @routine C0:55CA StatusItemPygmy
; WHAT IT DOES: The item that makes a character tiny, or his own size again.
; HOW: Flips status bit 9; when it is now set, the ailment's timer is set to
; its longest.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C055CA, $C05771)
StatusItemPygmy:
    lda.b #$02
    eor.w actor_condition_now+1,y
    sta.w actor_condition_now+1,y
    lda.w actor_condition_now+1,y
    bit.b #$02
    beq StatusItemReturnNear
    lda.b #$FF
    sta.w actor_ailment_timers+3,y
    jmp.w StatusItemReturn

; @routine C0:55E1 StatusItemBarrel
; WHAT IT DOES: The item that puts a character into a barrel.
; HOW: Sets status bit 10.
; WAITS: no.
; Entry: the record's offset. Exit: nothing.
    %at($C055E1, $C05788)
StatusItemBarrel:
    lda.b #$04
    ora.w actor_condition_now+1,y
    sta.w actor_condition_now+1,y
    jmp.w StatusItemReturn
