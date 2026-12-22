; Actor scripts: weapons, strikes and the other orders an actor gets.

; @routine C1:1657 ActorScriptSetChargeFromCounter
; WHAT IT DOES: Script command $FB. Sets the charge of the actor's next strike to the first
; of the script's small counters.
; HOW: Copies the four bits to $019B, the level a strike is worked out with.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11657, $C11657)
ActorScriptSetChargeFromCounter:
    jsr.w ActorScriptCounter1
    sta.w actor_strike_charge,y
    jmp.w ActorScriptAdvance1

; @routine C1:1660 ActorScriptReloadWeapon
; WHAT IT DOES: Works out an actor's fighting numbers again after its weapon has changed.
; HOW: A door to the routine in bank C0, with the data bank set for it.
; WAITS: no.
; Entry: the actor's record. Exit: nothing.
    %at($C11660, $C11660)
ActorScriptReloadWeapon:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsl StatusDoorActorMarkUpdate
    plb
    plp
    pld
    rts

; @routine C1:1673 ActorScriptSwapWeapon
; WHAT IT DOES: Script command $FC. Has the actor change over to the other of its two
; weapons.
; HOW: Bit 7 of $01E4 says which of the two at $01E8 and $01E9 is in hand. It is turned
; over, the weapon's number goes to $01E3, and the first byte of its 12-byte record in the
; weapon table is put in with the bit. The number of the second weapon is stored first and
; then put right if the first one is meant. Nothing changes while one of the states in
; $0191 (all but bit 5) holds the actor.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C11673, $C11673)
ActorScriptSwapWeapon:
    lda.w actor_condition+1,y
    and.b #$DF
    bne .L2
    lda.w actor_weapon_second,y
    sta.w actor_weapon,y
    xba
    lda.w actor_weapon_look,y
    and.b #$80
    eor.b #$80
    sta.w actor_weapon_look,y
    bne .L1
    lda.w actor_weapon_first,y
    sta.w actor_weapon,y
    xba
.L1:
    lda.b #$0C
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    sep #$20
    tax
    lda.l kind_look_table,x
    ora.w actor_weapon_look,y
    sta.w actor_weapon_look,y
    tyx
    phy
    jsr.w ActorScriptReloadWeapon
    ply
.L2:
    jmp.w ActorScriptAdvance1

; @routine C1:19F1 ActorScriptSetCharge
; WHAT IT DOES: Script command $F9. Sets the charge of the actor's next strike to a number
; from the script.
; HOW: Copies the byte to $019B, the level a strike is worked out with.
; WAITS: no.
; Entry: the actor's record. Exit: $FFFF, the script goes on with its next command.
    %at($C119F1, $C119F1)
ActorScriptSetCharge:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_strike_charge,y
    jmp.w ActorScriptAdvance2

; @routine C1:1D52 ActorScriptStand
; WHAT IT DOES: Script command $E1. Has the actor stand still.
; HOW: Orders are told apart by a number at $0140 of the record. The code in bank C1 that
; carries them out stops the actor's movement for this one.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11D52, $C11D52)
ActorScriptStand:
    lda.b #$01
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop

; @routine C1:1D5C ActorScriptStrike
; WHAT IT DOES: Script command $E8. Has the actor strike with its weapon, charged as far as
; its skill at $01C0 goes.
; HOW: Only when the byte at $01ED is 0; until then the command is stepped over. The skill
; is copied to $019B, the charge.
; WAITS: no.
; Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
; it goes on.
    %at($C11D5C, $C11D5C)
ActorScriptStrike:
    lda.w actor_strike_recharge,y
    beq .L1
    jmp.w ActorScriptAdvance1
.L1:
    lda.w actor_strike_skill,y
    sta.w actor_strike_charge,y
    lda.b #$02
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop

; @routine C1:1D74 ActorScriptStrikePlain
; WHAT IT DOES: Script command $DF. Has the actor strike with its weapon and the charge it
; has.
; HOW: Only when the byte at $01ED is 0; until then the command is stepped over. Bit 0 of
; the script's flags, which order 6 sets, is cleared.
; WAITS: no.
; Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
; it goes on.
    %at($C11D74, $C11D74)
ActorScriptStrikePlain:
    lda.w actor_strike_recharge,y
    beq .L1
    jmp.w ActorScriptAdvance1
.L1:
    lda.w actor_script_flags,y
    and.b #$FE
    sta.w actor_script_flags,y
    lda.b #$02
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop

; @routine C1:1D8E ActorScriptStrikeWith
; WHAT IT DOES: Script command $FA. Has the actor strike with its weapon and a charge from
; the script.
; HOW: Only when the byte at $01ED is 0; until then the command is stepped over. The charge
; goes to $019B.
; WAITS: no.
; Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
; it goes on.
    %at($C11D8E, $C11D8E)
ActorScriptStrikeWith:
    lda.w actor_strike_recharge,y
    beq .L1
    jmp.w ActorScriptAdvance2
.L1:
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_strike_charge,y
    lda.b #$02
    sta.w actor_order,y
    lda.b #$02
    jmp.w ActorScriptAdvanceStop

; @routine C1:1DAA ActorScriptOrder3
; WHAT IT DOES: Script command $EC. Gives the actor order 3.
; HOW: Stores the order's number.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11DAA, $C11DAA)
ActorScriptOrder3:
    lda.b #$03
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop

; @routine C1:1DB4 ActorScriptOrder7
; WHAT IT DOES: Script command $F4. Gives the actor order 7, which ends what order 6 began.
; HOW: Only if order 6 was given before, by bit 0 of the script's flags, which is cleared;
; else the command is stepped over.
; WAITS: no.
; Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
; it goes on.
    %at($C11DB4, $C11DB4)
ActorScriptOrder7:
    lda.w actor_script_flags,y
    bit.b #$01
    beq .L1
    and.b #$FE
    sta.w actor_script_flags,y
    lda.b #$07
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1DCD ActorScriptOrder6
; WHAT IT DOES: Script command $F3. Gives the actor order 6.
; HOW: Only if the actor's byte in the list at $CC7D, the charge set for each hero, is not
; 0 and the order was not given already; else the command is stepped over. Bit 0 of the
; script's flags keeps that it was given.
; WAITS: no.
; Entry: the actor's record. Exit: 0 if the order was given and the script rests, $FFFF if
; it goes on.
    %at($C11DCD, $C11DCD)
ActorScriptOrder6:
    rep #$20
    tya
    sec
    sbc.w #$E000
    lsr a
    xba
    tax
    sep #$20
    lda.l hero_charge_wanted,x
    beq .L1
    lda.w actor_script_flags,y
    bit.b #$01
    bne .L1
    ora.b #$01
    sta.w actor_script_flags,y
    lda.b #$06
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop
.L1:
    jmp.w ActorScriptAdvance1

; @routine C1:1DF8 ActorScriptVanish
; WHAT IT DOES: Script command $EE. Takes the actor away.
; HOW: Stores the order's number; the code that carries it out marks the record as free.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11DF8, $C11DF8)
ActorScriptVanish:
    lda.b #$04
    sta.w actor_order,y
    lda.b #$01
    jmp.w ActorScriptAdvanceStop

; @routine C1:1E02 ActorScriptPose
; WHAT IT DOES: Script command $E2. Has the actor stand still in a pose from the script.
; HOW: The pose is a byte that goes to $11 of the record when the order is carried out.
; WAITS: no.
; Entry: the actor's record. Exit: 0, the actor has something to do and the script rests.
    %at($C11E02, $C11E02)
ActorScriptPose:
    lda.b #$40
    sta.w actor_order,y
    ldx.w actor_script_pos,y
    lda.l actor_script_byte_1,x
    sta.w actor_order_way,y
    lda.b #$02
    jmp.w ActorScriptAdvanceStop
