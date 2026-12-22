; Striking with the weapon, and charging it up for a stronger blow.

; @routine C0:B21C WeaponLetGo
; WHAT IT DOES: What happens to a hero's charge once the button is not held: with a level reached he
; strikes with it, else the charge is dropped.
; HOW: Left alone while $E060 is $40. A step without a full level is only dropped when the hero
; does nothing else, and his gauge is emptied then.
; WAITS: no.
; Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
    %at($C0B21C, $C0B21C)
WeaponLetGo:
    rep #$10
    and.b #$06
    xba
    lda.b #$00
    tax
    lda.l object_effect,x
    cmp.b #$40
    beq .L1
    lda.l actor_charge,x
    bne .L2
    lda.l object_deed,x
    bne .L1
    lda.l hero_charge_step,x
    beq .L1
    lda.b #$00
    sta.l hero_charge_step,x
    brl WeaponEmptyGauge
.L1:
    rts
.L2:
    stz.b scratch_a

; @routine C0:B24A WeaponStrikeCharged
; WHAT IT DOES: Lets an actor strike the charged blow.
; HOW: Only when he is free: $E060, $E061 and $E01C of his record 0. He is stopped, his
; animation is chosen, and his moving colours end. Bit 7 of $00 is moved out into the
; carry, which tells the choice that the target is known already.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: a the last byte worked on, x the
; record's offset, y and v as the last call leaves them.
    %at($C0B24A, $C0B24A)
WeaponStrikeCharged:
    lda.l object_effect,x
    ora.l object_missiles_fly,x
    ora.l object_deed,x
    beq .L1
    rts
.L1:
    lda.b #$FF
    sta.l object_animated,x
    lda.b #$80
    sta.l object_deed,x
    lda.b #$00
    sta.l object_pace,x
    sta.l hero_buttons,x
    sta.l object_speed_x,x
    sta.l object_speed_y,x
    asl.b scratch_a
    jsl low(ObjectChooseAttack)
    sep #$20
    sta.l object_animation,x
    jsr.w WeaponEndHeroColours
    rts

; @routine C0:B287 WeaponStrikeChargedFar
; WHAT IT DOES: Door for other banks to the charged blow, against a target already chosen.
; HOW: $FF at $00 says that the target is known.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: x, y and v as that routine's.
    %at($C0B287, $C0B287)
WeaponStrikeChargedFar:
    lda.b #$FF
    sta.b scratch_a
    phb
    lda.b #$00
    pha
    plb
    jsr.w WeaponStrikeCharged
    plb
    rtl

; @routine C0:B295 WeaponStrikeFar
; WHAT IT DOES: Door for other banks to the plain blow.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: x, y and v as that routine's.
    %at($C0B295, $C0B295)
WeaponStrikeFar:
    phb
    lda.b #$00
    pha
    plb
    jsr.w WeaponStrike
    plb
    rtl

; @routine C0:B29F WeaponStrikeByHero
; WHAT IT DOES: Lets a player's hero strike the plain blow.
; HOW: Bits 1 and 2 of the hero's bit are the high byte of his record's offset.
; WAITS: no.
; Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
    %at($C0B29F, $C0B29F)
WeaponStrikeByHero:
    rep #$10
    and.b #$06
    xba
    lda.b #$00
    tax

; @routine C0:B2A7 WeaponStrike
; WHAT IT DOES: Lets an actor strike the plain blow.
; HOW: Only when $E01C and $E061 of his record are 0. He is stopped, his animation is
; chosen, by the frame counter alone (0 or 1) when bit 1 of $E191 is set, and his moving
; colours end. If his weapon is still recharging the gauge is emptied, otherwise the
; charge begins at step 1.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: a the last byte worked on, x the
; record's offset, y and v as the last call leaves them.
    %at($C0B2A7, $C0B2A7)
WeaponStrike:
    lda.l object_deed,x
    ora.l object_missiles_fly,x
    beq .L1
    rts
.L1:
    lda.b #$FF
    sta.l object_animated,x
    lda.b #$20
    sta.l object_deed,x
    lda.b #$00
    sta.l object_pace,x
    sta.l object_speed_x,x
    sta.l object_speed_y,x
    lda.l actor_condition_now+1,x
    bit.b #$02
    beq .L2
    lda.b frame_counter
    lsr a
    and.b #$01
    bra .L3
.L2:
    clc
    jsl low(ObjectChooseAttack)
    sep #$20
.L3:
    sta.l object_animation,x
    jsr.w WeaponEndHeroColours
    lda.l object_recharge,x
    bne WeaponEmptyGauge
    lda.b #$01
    sta.l hero_charge_step,x
    rts

; @routine C0:B2F6 WeaponEmptyGauge
; WHAT IT DOES: Empties the picture of a hero's gauge.
; HOW: His 16 bytes at $0A50: tiles $17 and $28 for the two figures at 6, and the first five
; bytes 0, the fourth of them written twice.
; WAITS: no.
; Entry: x the record's offset. Exit: a 0, y the offset of his 16 bytes.
    %at($C0B2F6, $C0B2F6)
WeaponEmptyGauge:
    rep #$20
    txa
    xba
    asl a
    asl a
    asl a
    tay
    lda.w #$2817
    sta.w recharge_tiles+6,y
    lda.w #$0000
    sta.w recharge_tiles,y
    sta.w recharge_tiles+2,y
    sta.w recharge_tiles+3,y
    sep #$20
    rts

; @routine C0:B313 WeaponEndHeroColours
; WHAT IT DOES: Ends the moving colours that mark a hero, if he has them.
; HOW: The far routine is called with the carry set and work RAM as the data bank.
; WAITS: no.
; Entry: x the record's offset, y and v only handed on. Exit: a, y and v as that routine leaves
; them.
    %at($C0B313, $C0B313)
WeaponEndHeroColours:
    phb
    lda.b #$7E
    pha
    plb
    sec
    jsl low(ObjectColoursMarkHero)
    plb
    rts

; @routine C0:B31F WeaponRestoreParty
; WHAT IT DOES: Gives the heroes their usual look back before the B button is obeyed.
; HOW: A far call with work RAM as the data bank; the routine there ends the state that bit 2 of $E191 of
; a hero's record stands for and loads his look anew.
; WAITS: no.
; Entry: nothing. Exit: a as that routine leaves it.
    %at($C0B31F, $C0B31F)
WeaponRestoreParty:
    phb
    lda.b #$7E
    pha
    plb
    jsl low(PartyChangeBackAll)
    plb
    rts

; @routine C0:B32A WeaponChargeUnled
; WHAT IT DOES: Charges the weapon of a hero whom no player leads.
; HOW: Calls the common routine and forgets its answer.
; WAITS: no.
; Entry: a the hero's bit, 1, 2 or 4. Exit: nothing.
    %at($C0B32A, $C0B32A)
WeaponChargeUnled:
    jsr.w WeaponCharge
    sep #$20
    rts

; @routine C0:B330 WeaponCharge
; WHAT IT DOES: Charges a hero's weapon while the button is held, and shows his gauge.
; HOW: A level takes $2C steps, one in two frames. A led hero may go as far as his skill with the
; weapon, the others to the level set for them at $CC7D; with 0, or while the hero is busy or his
; weapon recharges, nothing happens. The step is at $E01A, the level at $E01B and $E19B. The
; step divided by nine says which of the gauge's five tiles changes and how full it is; there
; are nine pictures for each level, and after number $40, the last one of level 0, a second step
; follows at once. A new level and every fourth step have a sound. The gauge's four colours are kept in
; two pairs, shown by turns from frame to frame, at $060C, or at $DE0C while bit 5 of $1D04 is set.
; WAITS: no.
; Entry: a the hero's bit, 1, 2 or 4. Exit: a the last byte worked on.
    %at($C0B330, $C0B330)
WeaponCharge:
    rep #$10
    ldx.w #$0000
    txy
    lsr a
    bcs .L1
    ldx.w #$0200
    ldy.w #$0010
    lsr a
    bcs .L1
    ldx.w #$0400
    ldy.w #$0020
.L1:
    lda.l object_player,x
    beq .L2
    lda.b #$00
    sta.l object_charges_alone,x
    lda.l actor_weapon_skill,x
    beq .L6
    bne .L7
.L2:
    cpx.w #$0000
    bne .L3
    lda.l hero_charge_wanted
    beq .L5
    bne .L7
.L3:
    cpx.w #$0200
    bne .L4
    lda.l hero_charge_wanted+1
    beq .L5
    bne .L7
.L4:
    lda.l hero_charge_wanted+2
    bne .L7
.L5:
    sta.l object_charges_alone,x
.L6:
    rts
.L7:
    sta.b scratch_b
    lda.l actor_condition_now+1,x
    and.b #$02
    ora.l object_deed,x
    ora.l object_missiles_fly,x
    ora.l object_recharge,x
    bne .L6
    lda.l hero_charge_wait,x
    dec a
    sta.l hero_charge_wait,x
    bmi .L9
.L8:
    brl .L19
.L9:
    stz.b scratch_a
    lda.b #$01
    sta.l hero_charge_wait,x
    lda.b scratch_b
    xba
    lda.b #$2C
    rep #$20
    cmp.l hero_charge_step,x
    beq .L8
.L10:
    lda.l hero_charge_step,x
    xba
    sta.b scratch_c
    sta.b scratch_d
    xba
    sep #$20
    inc a
    cmp.b #$2D
    bcc .L11
    lda.b #$A8
    jsr.w ObjectAskSoundIfPlayer
    lda.b #$00
    xba
    inc a
    sta.b scratch_c
    cmp.b scratch_b
    xba
    bcc .L11
    lda.b #$2C
    inc.b scratch_a
.L11:
    rep #$20
    sta.l hero_charge_step,x
    sep #$20
    and.b #$03
    cmp.b #$01
    bne .L12
    lda.b #$A7
    jsr.w ObjectAskSoundIfPlayer
.L12:
    lda.b scratch_e
    sta.w WRDIVL
    stz.w WRDIVH
    lda.b #$09
    sta.w WRDIVB
    lda.b #$00
    xba
    sta.l actor_charge,x
    lda.b scratch_c
    clc
    adc.b #$18
    sta.w recharge_tiles+6,y
    lda.l actor_weapon_skill,x
    clc
    adc.b #$28
    sta.w recharge_tiles+7,y
    tya
    clc
    adc.w RDDIVL
    phy
    tay
    lda.b scratch_d
    asl a
    asl a
    asl a
    clc
    adc.b scratch_d
    adc.b #$38
    adc.w RDMPYL
    sta.w recharge_tiles,y
    xba
    lda.b map_screen_mode
    bit.b #$04
    bne .L14
    bit.b #$02
    beq .L14
    cpx.w #$0000
    beq .L14
    lda.b #$48
    cpx.w #$0200
    beq .L13
    lda.b #$90
.L13:
    clc
    adc.w recharge_tiles,y
    sta.w recharge_tiles,y
.L14:
    ply
    xba
    cmp.b #$40
    bne .L15
    lda.b scratch_b
    xba
    lda.b #$2C
    rep #$20
    cmp.l hero_charge_step,x
    beq .L15
    brl .L10
.L15:
    sep #$20
    lda.b scratch_a
    beq .L16
    rep #$20
    lda.l recharge_colours+40
    sta.w recharge_tiles+8,y
    sta.w recharge_tiles+10,y
    lda.l recharge_colours+42
    sta.w recharge_tiles+12,y
    sta.w recharge_tiles+14,y
    bra .L19
.L16:
    lda.b scratch_c
    asl a
    asl a
    lsr.b scratch_c
    rep #$20
    and.w #$003F
    tax
    bcc .L17
    lda.l recharge_colours+4,x
    sta.w recharge_tiles+8,y
    lda.l recharge_colours+6,x
    sta.w recharge_tiles+12,y
    lda.l recharge_colours,x
    sta.w recharge_tiles+10,y
    sta.w recharge_tiles+14,y
    bra .L19
.L17:
    lda.l recharge_colours+4,x
    sta.w recharge_tiles+10,y
    lda.l recharge_colours+6,x
    sta.w recharge_tiles+14,y
    lda.w #$0000
    cpx.w #$0000
    beq .L18
    lda.l recharge_colours,x
.L18:
    sta.w recharge_tiles+8,y
    sta.w recharge_tiles+12,y
.L19:
    rep #$20
    tya
    lsr a
    tax
    lda.b frame_counter
    lsr a
    bcc .L20
    iny
    iny
    iny
    iny
.L20:
    lda.l bank0(text_status)
    and.w #$0020
    bne .L21
    lda.w recharge_tiles+8,y
    sta.w screen_palettes+12,x
    lda.w recharge_tiles+10,y
    sta.w screen_palettes+14,x
    rts
.L21:
    lda.w recharge_tiles+8,y
    sta.l map_colours+12,x
    lda.w recharge_tiles+10,y
    sta.l map_colours+14,x
    rts
