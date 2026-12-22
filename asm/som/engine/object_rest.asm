; Bringing an object to rest: its colours, its attack and its speed.

; @routine C1:CA4F ObjectColoursRestOfY
; WHAT IT DOES: Puts back the plain colours of the object whose record is in Y.
; HOW: Changes the registers about and calls ObjectColoursRest.
; WAITS: no.
; Entry: A, only handed through; the record's offset. Exit: overflow, bit 6 of $5C.
    %at($C1CA4F, $C1CA4F)
ObjectColoursRestOfY:
    phy
    phx
    tyx
    jsr.w ObjectColoursRest
    plx
    ply
    rts

; @routine C1:CA58 ObjectDropAttack
; WHAT IT DOES: Ends an object's attack if one is under way.
; HOW: Bit 7 of the action says so. While bit 7 of $5C is set, only heroes are
; looked at.
; WAITS: no.
; Entry: A, not looked at; the record's offset. Exit: overflow, bit 6 of $5C or
; that of the sum in ObjectStartRecharge.
    %at($C1CA58, $C1CA58)
ObjectDropAttack:
    sep #$20
    bit.b boss_flags
    bpl .L1
    cpx.w #$0600
    bcs .L2
.L1:
    lda.w object_deed,x
    bpl .L2
    jsr.w ObjectStartRecharge
.L2:
    rts

; @routine C1:CA6C ObjectBringToRest
; WHAT IT DOES: Stops all an object is doing: attack, moving colours, speed, forced frame.
; HOW: While bit 7 of $5C is set, a record past the heroes only has its moving
; colours turned off. Otherwise an attack under way or a charged weapon starts
; the recharging again, the plain colours are put back and the fields are
; cleared. Setting the running facing to $FF makes the animation start anew.
; WAITS: no.
; Entry: A and Y, handed through; the record's offset. Exit: A, Y and overflow
; as ObjectColoursRest leaves them, the low byte of A $FF.
    %at($C1CA6C, $C1CA6C)
ObjectBringToRest:
    sep #$20
    bit.b boss_flags
    bpl .L1
    cpx.w #$0600
    bcc .L1
    stz.w part_cycle_flags,x
    stz.w palette_cycle_flags,x
    rts
.L1:
    lda.w object_deed,x
    bpl .L2
    jsr.w ObjectStartRecharge
.L2:
    lda.w hero_charge_step,x
    ora.w hero_charge_level,x
    beq .L3
    jsr.w ObjectStartRecharge
.L3:
    jsr.w ObjectColoursRest
    stz.w object_rise,x
    stz.w object_forced_time,x
    stz.w object_speed_x,x
    stz.w object_speed_y,x
    stz.w object_slant,x
    stz.w object_walking,x
    lda.b #$FF
    sta.w object_animated,x
    rts

; @routine C1:CAAC ObjectColoursRest
; WHAT IT DOES: Puts back an object's plain colours if some of them are moving.
; HOW: Two movements are told apart, that of the whole palette and that of a
; few colours, which come back from the object's own colour number. While bit 7
; of $5C is set, the first is only looked at for heroes.
; WAITS: no.
; Entry: A and Y, handed through; the record's offset. Exit: A and Y as the
; copying leaves them, overflow bit 6 of $5C.
    %at($C1CAAC, $C1CAAC)
ObjectColoursRest:
    bit.b boss_flags
    bpl .L1
    cpx.w #$0600
    bcs .L2
.L1:
    lda.w palette_cycle_flags,x
    bpl .L2
    jsr.w ObjectRestoreColours
    sep #$20
.L2:
    lda.w part_cycle_flags,x
    bpl .L3
    lda.w object_colours,x
    jsr.w EffectColoursLoad
    sep #$20
.L3:
    rts

; @routine C1:CACD ObjectStartRecharge
; WHAT IT DOES: Takes back an object's charged attack and starts its recharging.
; HOW: The time is 50 and half of what the number at $E189 of the record lacks of 100.
; WAITS: no.
; Entry: the record's offset. Exit: the time, and the overflow of its last sum.
    %at($C1CACD, $C1CACD)
ObjectStartRecharge:
    stz.w hero_charge_step,x
    stz.w hero_charge_level,x
    stz.w actor_charge,x
    lda.b #$64
    sec
    sbc.w actor_agility,x
    lsr a
    clc
    adc.b #$32
    sta.w object_recharge,x
    stz.w hero_run_and_figure,x
    rts
