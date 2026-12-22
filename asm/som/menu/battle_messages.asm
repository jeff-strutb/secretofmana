; The messages of a fight: each routine puts one or more lines into the queue.

; @routine C0:58AF TextSayRecoveryFailed
; WHAT IT DOES: "Recovery failed".
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: nothing. Exit: where the text ends.
    %at($C058AF, $C05A56)
TextSayRecoveryFailed:
    jsr.w TextQueueAddLast
    ldx.w #ver($62E2,$6374)
    jsr.w TextPutFixed
    rtl

; @routine C0:58B9 TextSayMagicFaded
; WHAT IT DOES: "(name)'s magic faded".
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: the actor's record offset. Exit: where the text ends.
    %at($C058B9, $C05A60)
TextSayMagicFaded:
    phx
    jsr.w TextQueueAddLast
    jsr.w TextPutActorName
    ldx.w #ver($62F3,$637F)
    jsr.w TextPutFixed
    plx
    rtl

; @routine C0:58C8 TextSayMoneyInside
; WHAT IT DOES: "(number) GP inside", for a chest.
; HOW: A line at the head of the queue.
; WAITS: no.
; Entry: how much money. Exit: nothing.
    %at($C058C8, $C05A6F)
TextSayMoneyInside:
    pha
    jsr.w TextQueueAddFirst
    pla
    sta.b rules_sum
    stz.b rules_sum+1
    jsr.w TextPutNumber
    ldx.w #ver($6294,$6335)
    jsr.w TextPutFixed
if !JP == 0
    rtl
else
    rts
endif

; @routine C0:58DB TextSayThingFound
; WHAT IT DOES: Names the thing found in a chest.
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: the thing's name number at $03A6. Exit: nothing.
    %at($C058DB, $C05A82)
TextSayThingFound:
    jsr.w TextQueueAddLast
    lda.b #$55
    sta.w message_queue,y
    iny
    lda.b rules_scratch_second
    sta.w message_queue,y
    iny
    ldx.w #ver($62A0,$633E)
    jsr.w TextPutFixed
if !JP == 0
    rtl
else
    rts
endif

; @routine C0:58F1 TextSayThingNoRoom
; WHAT IT DOES: "(thing) won't fit", for a chest whose thing the bag has no
; room for.
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: the thing's name number at $03A6. Exit: nothing.
    %at($C058F1, $C05A98)
TextSayThingNoRoom:
    jsr.w TextQueueAddLast
    lda.b #$55
    sta.w message_queue,y
    iny
    lda.b rules_scratch_second
    sta.w message_queue,y
    iny
    ldx.w #ver($62C6,$635E)
    jsr.w TextPutFixed
if !JP == 0
    rtl
else
    rts
endif

; @routine C0:5907 TextSayTrapName
; WHAT IT DOES: Names the trap of a chest.
; HOW: A line at the head of the queue; the texts' addresses are in a table by
; the trap's number.
; WAITS: no.
; Entry: the chest's record offset at $0385. Exit: nothing.
    %at($C05907, $C05AAE)
TextSayTrapName:
    jsr.w TextQueueAddFirst
    ldx.b rules_second
    lda.b #$00
    xba
    lda.w actor_money,x
    asl a
    tax
    rep #$20
    lda.l trap_texts,x
    tax
    sep #$20
    jsr.w TextPutFixed
if !JP == 0
    rtl
else
    rts
endif

; @routine C0:5921 TextSayStrengthChanges
; WHAT IT DOES: Tells which of attack, hit, evade and defense went up or down.
; HOW: Eight bits, the top one first, each with a text of its own that follows
; the actor's name. Lines at the end of the queue, with half the usual time.
; WAITS: no.
; Entry: the actor's record offset (also at $0385) and the eight bits. Exit:
; nothing.
    %at($C05921, $C05AC8)
TextSayStrengthChanges:
    lda.w actor_name,x
    cmp.b #$83
    bcc .L1
    rtl
.L1:
    sty.b rules_product
    lda.b #$07
    sta.b rules_scratch_fourth
    stz.b rules_scratch_fourth+1
.L2:
    clc
    rol.b rules_product
    bcs .L4
.L3:
    dec.b rules_scratch_fourth
    bpl .L2
    rtl
.L4:
    rep #$20
    lda.b rules_scratch_fourth
    asl a
    tax
    lda.l strength_texts,x
    pha
    sep #$20
    jsr.w TextQueueAddLast
    dey
    lda.w message_queue,y
    lsr a
    sta.w message_queue,y
    iny
    ldx.b rules_second
    jsr.w TextPutActorName
    plx
    jsr.w TextPutFixed
    bra .L3

; @routine C0:595F TextSayMagicRepelled
; WHAT IT DOES: "Repelled the magic", unless that is already waiting.
; HOW: The line's last byte is set to 1 as a mark, and eleven places of the
; queue are searched for it first. A line at the head of the queue.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0595F, $C05B06)
TextSayMagicRepelled:
    ldx.w #$FFE2
    lda.b #$0B
    sta.b rules_count
.L1:
    rep #$20
    txa
    clc
    adc.w #$001E
    tax
    sep #$20
    lda.w message_queue,x
    beq .L2
    lda.w message_queue+29,x
    cmp.b #$01
    bne .L2
    rtl
.L2:
    dec.b rules_count
    bne .L1
    jsr.w TextQueueAddFirst
    lda.b #$01
    sta.w message_queue+28,y
    ldx.w #ver($62A3,$6348)
    jsr.w TextPutFixed
    rtl

; @routine C0:5990 TextSayGetsWhacked
; WHAT IT DOES: "(name) gets whacked".
; HOW: A line at the head of the queue.
; WAITS: no.
; Entry: the actor's record offset. Exit: nothing.
    %at($C05990, $C05B37)
TextSayGetsWhacked:
    jsr.w TextQueueAddFirst
    jsr.w TextPutActorName
    ldx.w #ver($62B7,$6354)
    jsr.w TextPutFixed
    rtl

; @routine C0:599D TextSayAnalyzed
; WHAT IT DOES: What the analyzing spell tells: hit points and magic points,
; now and at most, an enemy's experience and money, and the spirits it fears.
; HOW: Lines at the end of the queue with half the usual time. The weak points
; are eight bits in $E1A1, the top one first, each with a text that follows the
; actor's name. Experience and money are left out for the party.
; WAITS: no.
; Entry: only the high byte of the word means anything; the actor's record
; offset (also at $0385). Exit: only the high byte means anything.
    %at($C0599D, $C05B44)
TextSayAnalyzed:
    lda.w actor_name,x
    cmp.b #$83
    bcc .L1
    rtl
.L1:
    phy
    phx
    jsr.w TextQueueAddLast
    jsr.w TextQueueStayShort
    ldx.w #ver($628C,$632D)
    jsr.w TextPutFixed
    ldx.b rules_second
    rep #$20
    lda.w object_hit_points,x
    sta.b rules_sum
    sep #$20
    jsr.w TextPutNumber
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.w message_queue,y
    iny
    ldx.b rules_second
    rep #$20
    lda.w object_hit_points_most,x
    sta.b rules_sum
    sep #$20
    jsr.w TextPutNumber
    jsr.w TextQueueAddLast
    jsr.w TextQueueStayShort
    ldx.w #ver($6290,$6331)
    jsr.w TextPutFixed
    ldx.b rules_second
    lda.w object_magic_points,x
    sta.b rules_sum
    jsr.w TextPutTwoDigits
if !JP == 0
    lda.b #$C1
else
    lda.b #$F8
endif
    sta.w message_queue,y
    iny
    ldx.b rules_second
    lda.w actor_marks,x
    php
    lda.w object_magic_points_most,x
    sta.b rules_sum
    jsr.w TextPutTwoDigits
    plp
    bmi .L2
    jsr.w TextQueueAddLast
    jsr.w TextQueueStayShort
    ldx.w #ver($62D2,$6366)
    jsr.w TextPutFixed
    ldx.b rules_second
    rep #$20
    lda.w actor_experience,x
    sta.b rules_sum
    sep #$20
    jsr.w TextPutNumber
    jsr.w TextQueueAddLast
    jsr.w TextQueueStayShort
    ldx.b rules_second
    rep #$20
    lda.w actor_money,x
    sta.b rules_sum
    sep #$20
    jsr.w TextPutNumber
    ldx.w #ver($62D7,$636B)
    jsr.w TextPutFixed
.L2:
    ldx.b rules_second
    lda.w actor_weak_elements+1,x
    sta.b rules_work_number
    ldy.w #ver($5DDB,$5FA1)
    sty.b rules_seed
    lda.b #$07
    sta.b rules_sum
    lda.b #$80
    sta.b rules_product
    lda.b #$C0
    sta.b rules_table_bank
.L3:
    lda.b rules_product
    bit.b rules_work_number
    bne .L5
.L4:
    dec.b rules_sum
    lsr.b rules_product
    bne .L3
    ply
    plx
    rtl
.L5:
    lda.b #$00
    xba
    lda.b rules_sum
    asl a
    phy
    tay
    rep #$20
    lda.b [rules_seed],y
    sep #$20
    ply
    tax
    jsr.w TextQueueAddLast
    jsr.w TextQueueStayShort
    phx
    ldx.b rules_second
    jsr.w TextPutActorName
    plx
    jsr.w TextPutFixed
    bra .L4

; @routine C0:5A87 TextSayAilments
; WHAT IT DOES: Tells which ailments an actor has just got.
; HOW: The word at $0398 has a bit for each, the top one first; each has a text
; that follows the actor's name. The lines, at the end of the queue, carry the
; record's offset and its status, and the top bit of their time, so that a line
; whose ailment has gone meanwhile can be dropped. Death is not told of enemies.
; WAITS: no.
; Entry: only the high byte of the word means anything; the actor's record
; offset (also at $0385). Exit: only the high byte means anything.
    %at($C05A87, $C05C2E)
TextSayAilments:
    lda.w actor_name,x
    cmp.b #$83
    bcc .L1
    rtl
.L1:
    phx
    phy
    ldy.w #ver($5DBB,$5F81)
    sty.b rules_seed
    ldy.b rules_ailments_begun
    sty.b rules_work_number
    sep #$20
    lda.w actor_marks,x
    bmi .L2
    lda.b bits_to_tell_high
    and.b #$7F
    sta.b bits_to_tell_high
.L2:
    rep #$20
    lda.w #$000F
    sta.b rules_sum
    lda.w #$8000
    sta.b rules_product
    sep #$20
    lda.b #$C0
    sta.b rules_table_bank
    rep #$20
.L3:
    lda.b rules_product
    bit.b rules_work_number
    bne .L5
.L4:
    dec.b rules_sum
    lsr.b rules_product
    bne .L3
    ply
    plx
    sep #$20
    rtl
.L5:
    lda.b rules_sum
    asl a
    phy
    tay
    lda.b [rules_seed],y
    ply
    tax
    sep #$20
    jsr.w TextQueueAddLast
    dey
    lda.b #$C0
    sta.w message_queue,y
    iny
    phx
    ldx.b rules_second
    rep #$20
    txa
    sta.w message_queue+15,y
    lda.w actor_condition_now,x
    sta.w message_queue+17,y
    sep #$20
    jsr.w TextPutActorName
    plx
    jsr.w TextPutFixed
    rep #$20
    bra .L4

; @routine C0:5AFD TextSaySpellCast
; WHAT IT DOES: "(spell) Lv(number)", as a spell is cast.
; HOW: A line at the head of the queue. In the Japanese version the fourth
; byte from the end of the fixed text is replaced by $FF. The number is ended
; with a zero.
; WAITS: no.
; Entry: the caster's record offset at $0383, the level at $039D. Exit: only
; the high byte of the word means anything; the low bytes of the fixed text's
; end and of the line's.
    %at($C05AFD, $C05CA4)
TextSaySpellCast:
    jsr.w TextQueueAddFirst
    lda.b #$56
    sta.w message_queue,y
    iny
    ldx.b rules_first
    lda.w menu_actor_spell,x
    sta.w message_queue,y
    iny
    ldx.w #ver($6251,$6308)
    jsr.w TextPutFixed
if !JP
    dey
    dey
    dey
    dey
    lda.b #$FF
    sta.w message_queue,y
    iny
    iny
    iny
    iny
endif
    lda.b blow_charge_twice
    jsr.w TextPutTwoDigits
    lda.b #$00
    sta.w message_queue,y
    rtl

; @routine C0:5B20 TextSayLevelUp
; WHAT IT DOES: "(name) reaches Lv(number)".
; HOW: A line at the end of the queue. The record holds the level less one.
; WAITS: no.
; Entry: the character's record offset. Exit: the same, and where the text ends.
    %at($C05B20, $C05CD4)
TextSayLevelUp:
    stx.b rules_seed
    jsr.w TextQueueAddLast
    jsr.w TextPutActorName
    ldx.w #ver($6256,$6308)
    jsr.w TextPutFixed
    ldx.b rules_seed
    lda.w actor_level,x
    inc a

; @routine C0:5B34 TextPutLevelEnd
; WHAT IT DOES: The end of the lines that tell of a new level: the number and
; the closing text.
; HOW: Two digits and a fixed text.
; WAITS: no.
; Entry: the level and where to write; a record offset at $03B4. Exit: that
; offset, and where the text ends.
    %at($C05B34, $C05CE8)
TextPutLevelEnd:
    jsr.w TextPutTwoDigits
    ldx.w #ver($6263,$630D)
    jsr.w TextPutFixed
    ldx.b rules_seed
    rts

; @routine C0:5B40 TextSayWeaponSkillUp
; WHAT IT DOES: "(name)'s Weapon Skill up", then "(weapon) reaches Lv(number)".
; HOW: Two lines at the end of the queue. The weapon's name comes from a table
; by its kind.
; WAITS: no.
; Entry: the character's record offset. Exit: where the text ends.
    %at($C05B40, $C05CF4)
TextSayWeaponSkillUp:
    stx.b rules_seed
    jsr.w TextQueueAddLast
    jsr.w TextPutActorName
    ldx.w #ver($6265,$6312)
    jsr.w TextPutFixed
    jsr.w TextQueueAddLast
    ldx.b rules_seed
    lda.w actor_weapon_skill,x
    pha
    lda.w actor_weapon_type,x
    rep #$20
    and.w #$0007
    asl a
    tax
    lda.l weapon_kind_texts,x
    tax
    sep #$20
    jsr.w TextPutFixed
    ldx.w #ver($6256,$6308)
    jsr.w TextPutFixed
    pla
    jmp.w TextPutLevelEnd

; @routine C0:5B75 TextSayMagicSkillUp
; WHAT IT DOES: "(name)'s Magic Skill up", then "(spirit) reaches Lv(number)".
; HOW: Two lines at the end of the queue. The spirit's name number is $2A more
; than its number in $E177.
; WAITS: no.
; Entry: the character's record offset; the level at $039D. Exit: nothing.
    %at($C05B75, $C05D29)
TextSayMagicSkillUp:
    stx.b rules_seed
    jsr.w TextQueueAddLast
    jsr.w TextPutActorName
    ldx.w #ver($6279,$6320)
    jsr.w TextPutFixed
    jsr.w TextQueueAddLast
    lda.b #$56
    sta.w message_queue,y
    iny
    ldx.b rules_seed
    lda.w actor_spell_spirit,x
    clc
    adc.b #$2A
    sta.w message_queue,y
    iny
    ldx.w #ver($6256,$6308)
    jsr.w TextPutFixed
    lda.b blow_charge_twice
    jsr.w TextPutLevelEnd
    rtl

; @routine C0:5BA4 TextSayRandomEffect
; WHAT IT DOES: Tells what a spell with a random outcome has done ("Raring to
; go", "All are confused", "Kupi ku po po" and so on).
; HOW: A line at the head of the queue; the texts' addresses are in a table by
; the outcome's number.
; WAITS: no.
; Entry: the outcome's number, high byte zero. Exit: nothing.
    %at($C05BA4, $C05D58)
TextSayRandomEffect:
    asl a
    tax
    rep #$20
    lda.l random_effect_texts,x
    tax
    sep #$20
    jsr.w TextQueueAddFirst
    jsr.w TextPutFixed
    rtl

; @routine C0:5BB6 TextSayNoWallUndo
; WHAT IT DOES: "Can't undo Wall".
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: nothing. Exit: only the high byte means anything.
    %at($C05BB6, $C05D6A)
TextSayNoWallUndo:
    jsr.w TextQueueAddLast
    ldx.w #ver($6310,$6394)
    jsr.w TextPutFixed
    rtl

; @routine C0:5BC0 TextSayStillAlive
; WHAT IT DOES: "Still alive", for one whom a doom trap has spared.
; HOW: A line at the end of the queue.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C05BC0, $C05D74)
TextSayStillAlive:
    jsr.w TextQueueAddLast
    ldx.w #ver($6303,$6389)
    jsr.w TextPutFixed
if !JP == 0
    rtl
else
    rts
endif

; @routine C0:5BCA TextSayEnemyAttack
; WHAT IT DOES: Names an enemy's special attack ("Fire Breath", "Sleep Gas").
; HOW: A line at the head of the queue; the texts' addresses are in a table by
; the attack's number.
; WAITS: no.
; Entry: the attack's number. Exit: nothing.
    %at($C05BCA, $C05D7E)
TextSayEnemyAttack:
    phd
    phb
    php
    rep #$30
    asl a
    tax
    lda.w #$0300
    tcd
    lda.l enemy_attack_texts,x
    tax
    sep #$20
    lda.b #$7E
    pha
    plb
    jsr.w TextQueueAddFirst
    jsr.w TextPutFixed
    plp
    plb
    pld
    rtl
