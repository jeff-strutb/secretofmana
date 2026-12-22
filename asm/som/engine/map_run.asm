; The main loop of the game on a map, and what may take the heroes out of it.

; @routine C0:B03F MapRun
; WHAT IT DOES: The main loop on a map: sets everything up, then one pass a frame.
; HOW: The stack starts afresh. After the first vertical blank the interrupts and the reading
; of the pads are switched on. $56 counts the passes from 0 to 4 and round again, for the
; work that is shared out over five frames.
; WAITS: for a vertical blank at the start and for the interrupt to empty bit 1 of $EC; then
; in each pass for it to empty bit 0.
; Entry: nothing. Exit: does not return.
    %at($C0B03F, $C0B03F)
MapRun:
    rep #$10
    ldx.w #$01FF
    txs
    sei
    jsr.w ScreenSwitchOff
    jsr.w MapClearVariables
    jsr.w MapSetUp
    jsr.w ObjectLoadPartyLooks
    jsr.w EventStartOnArrival
    sep #$30
.L1:
    bit.w RDNMI
    bpl .L1
    bit.w RDNMI
    lda.b #$B1
    sta.w NMITIMEN
    lda.b #$02
    sta.b blank_wanted
.L2:
    bit.b blank_wanted
    bne .L2
    stz.b frame_turn
    stz.b frame_turn+1
.L3:
    jsr.w MapRunFrame
    sep #$20
    lda.b #$01
    tsb.b blank_wanted
.L4:
    bit.b blank_wanted
    bne .L4
    lda.b frame_turn
    inc a
    sta.b frame_turn
    cmp.b #$05
    bcc .L5
    lda.b #$00
    sta.b frame_turn
.L5:
    bra .L3

; @routine C0:B08C MapRunFrame
; WHAT IT DOES: One pass of the main loop: events, fades, scrolling, the pads, everybody's moves,
; the way out of the map, the tiles that move and the drawing.
; HOW: A row of calls. A running event has its turn only in the pass where $56 is 3.
; WAITS: as the routines it calls do.
; Entry: y only handed on. Exit: y as the drawing leaves it.
    %at($C0B08C, $C0B08C)
MapRunFrame:
    jsl low(EventTextStep)
    sep #$20
    lda.b event_state
    beq .L1
    lda.b frame_turn
    cmp.b #$03
    bne .L1
    jsl low(EventRunFar)
.L1:
    jsr.w SpriteBeginFrame
    jsr.w ScreenLogoStep
    jsr.w ScreenEffectsStep
    jsr.w MapScrollByItself
    jsr.w ScreenReadPads
    jsr.w PlayerSteerHeroes
    jsr.w ObjectWalkParty
    jsr.w MapCheckLeaving
    jsr.w MapScrollFindEdges
    jsl low(MapPicturesTurn)
    jsl low(MapAnimateTiles)
    jsl low(MapColourMotionStep)
    jsr.w ObjectUpdateParty
    jsr.w MapRunShare
    jsr.w ObjectDrawAll
    brl SpriteHideLeftOver

; @routine C0:B0D3 MapRunShare
; WHAT IT DOES: Does the part of the work that falls to this frame.
; HOW: By $56. In 0 to 2 a third of the other objects are animated, and then the order of drawing
; is made, the hold of bit 6 of $F1 is looked after, or the players' buttons are obeyed. In 3 the
; heroes' bodies and what the first one holds are animated, in 4 what the other two hold;
; $2A asks for one more thing there.
; WAITS: as the buttons' routines do.
; Entry: a, of which only the high byte means anything, and y are only handed on. Exit: nothing.
    %at($C0B0D3, $C0B0D3)
MapRunShare:
    sep #$20
    lda.b frame_turn
    beq .L3
    dec a
    beq .L4
    dec a
    beq .L5
    dec a
    beq .L2
    lda.b colour_shift_mode
    beq .L1
    jsl low(ScreenColoursStep)
.L1:
    jmp.w ObjectMakeHeldSecondThird
.L2:
    jmp.w ObjectAnimateParty
.L3:
    jsr.w ObjectAnimateFirstThird
    jmp.w ObjectSortDrawOrder
.L4:
    jsr.w MapReleaseHold
    jmp.w ObjectAnimateSecondThird
.L5:
    jsr.w ObjectAnimateLastThird
    jmp.w PlayerObeyMenuButtons

; @routine C0:B102 MapReleaseHold
; WHAT IT DOES: Takes bit 6 of $F1, which holds everybody still, away once nobody in play has $C0 or
; more at $E060.
; HOW: Looks at the first six records, or at the heroes' three while bit 7 of $ED is clear, from the
; last down; the first one found busy leaves the bit set.
; WAITS: no.
; Entry: a is not used. Exit: nothing.
    %at($C0B102, $C0B102)
MapReleaseHold:
    sep #$20
    bit.b hold_marks
    bvs .L2
.L1:
    rts
.L2:
    rep #$10
    ldx.w #$0A00
    bit.b map_has_fights
    bmi .L3
    ldx.w #$0400
.L3:
    lda.l object_state,x
    beq .L4
    bmi .L4
    lda.l object_effect,x
    cmp.b #$C0
    bcs .L1
.L4:
    rep #$20
    txa
    sec
    sbc.w #$0200
    tax
    sep #$20
    bpl .L3
    lda.b #$40
    trb.b hold_marks
    rts

; @routine C0:B4FE MapCheckLeaving
; WHAT IT DOES: Shakes the screen, plays a waiting sound and looks whether the heroes leave the map
; or step on a tile with an event.
; HOW: When the hidden count at $2B is $27, bit 7 of $ED is set and R alone of its byte is held, C2:CFB8 is
; called, which shows two other tiles for a second. The shaking goes to $5E (across) or $5F
; (down). With bit 2 of $E8 the map scrolls by 8 lines a frame in the last 128 of 256 frames while
; the screen fades; then C6:4000 is called and the map started anew. $FF: bit 7 takes off, bit 6
; goes through a door and starts the map anew, bit 5 has the
; hero walk on; the first two wait for the end of the fade, bit 0 of $E2. A led hero on a door
; ($E04A) goes there. Last, unless an event runs, a tile number at $E04B of at least $4D stands for an
; event: the map's list is found through C8:4000, and its first entry belongs to the map
; itself when bit 2 of $B8 is set. The hero is stopped and leads from then on.
; WAITS: when the map is started anew or the flight begins, as those do; they do not return.
; Entry: nothing. Exit: nothing.
    %at($C0B4FE, $C0B4FE)
MapCheckLeaving:
    sep #$30
    lda.b secret_presses
    cmp.b #$27
    bne .L2
    bit.b map_has_fights
    bpl .L1
    lda.b pads_held
    eor.b #$10
    bne .L2
    jsl low(ScreenSwapLetters)
    sep #$20
.L1:
    stz.b secret_presses
.L2:
    stz.b flight_slowness_or_shake_x
    stz.b flight_facing_or_shake_y
    lda.b screen_shake
    beq .L7
    bpl .L4
    bit.b #$40
    beq .L3
    lda.b frame_counter
    and.b #$01
    asl a
    sta.b flight_facing_or_shake_y
.L3:
    lda.b #$20
    bit.b screen_shake
    beq .L6
    lda.b frame_counter
    and.b #$01
    asl a
    asl a
    tsb.b flight_facing_or_shake_y
    bra .L6
.L4:
    bit.b #$40
    beq .L5
    lda.b frame_counter
    and.b #$01
    asl a
    sta.b flight_slowness_or_shake_x
.L5:
    lda.b #$20
    bit.b screen_shake
    beq .L6
    lda.b frame_counter
    and.b #$01
    asl a
    asl a
    tsb.b flight_slowness_or_shake_x
.L6:
    lda.b screen_shake
    bit.b #$1F
    beq .L7
    dec a
    sta.b screen_shake
    and.b #$1F
    bne .L7
    stz.b screen_shake
.L7:
    lda.b object_sound
    bpl .L8
    lda.b frame_counter
    and.b #$03
    bne .L8
    lda.b object_sound
    and.b #$7F
    sta.b object_sound
    sta.w sound_order+1
    lda.b #$02
    sta.w sound_order
    stz.w sound_order+2
    lda.w object_sound_side
    sta.w sound_order+3
    jsl SoundOrderDoor
.L8:
    sep #$20
    lda.b #$04
    bit.b map_arrival_kind
    beq .L11
    lda.b frame_counter
    bpl .L10
    cmp.b #$80
    bne .L9
    jsr.w ScreenFadeOutFast
.L9:
    sep #$20
    lda.b #$88
    sta.b scroll_step_y
    stz.b scroll_step_x
    jsr.w MapScrollFirstLeadsDoor
    sep #$20
    lda.b screen_effects
    and.b #$01
    bne .L10
    jsr.w ScreenSwitchOff
    jsl FlightFlammieArrives
    sep #$20
    lda.b #$83
    sta.b map_arrival_kind
    brl MapRun
.L10:
    rts
.L11:
    bit.b leave_state
    bpl .L14
    lda.b screen_effects
    and.b #$01
    bne .L10
    sta.b screen_effects
    sta.w NMITIMEN
    lda.b leave_state
    lsr a
    bcc .L12
    lda.b #$80
    bra .L13
.L12:
    lda.b #$7F
.L13:
    sta.b flight_spin
    stz.b leave_state
    lda.b #$44
    sta.b flight_height
    jmp.w FlightStartFromMap
.L14:
    bit.b leave_state
    bvc .L16
    lda.b leave_way_and_facing
    and.b #$1F
    cmp.b #$1F
    beq .L15
    brl MapLeaveStart
.L15:
    lda.b screen_effects
    and.b #$01
    bne .L10
    sta.b screen_effects
    sta.w NMITIMEN
    stz.b leave_state
    brl MapRun
.L16:
    lda.b leave_state
    bit.b #$20
    beq .L17
    brl MapLeaveWalkEnds
.L17:
    rep #$10
    ldx.w #$0000
    lda.l object_tile_calls
    bne .L18
    ldx.w #$0200
    lda.l girl_tile_calls
    bne .L18
    ldx.w #$0400
    lda.l sprite_child_tile_calls
    bne .L18
    beq .L19
.L18:
    brl MapLeaveTakenBack
.L19:
    rep #$10
    lda.b event_state
    beq .L20
    rts
.L20:
    ldx.w #$0400
.L21:
    sep #$20
    lda.l object_lift,x
    bne .L22
    lda.l object_tile_new,x
    cmp.b event_field_first
    bcc .L22
    sbc.b event_field_first
    asl a
    sta.b scratch_a
    lda.b map_header_marks
    and.b #$04
    lsr a
    adc.b scratch_a
    sta.b scratch_a
    lda.b #$00
    sta.l object_tile_new,x
    sta.b scratch_b
    rep #$20
    lda.b map_number
    asl a
    phx
    tax
    lda.l map_event_lists,x
    clc
    adc.b scratch_a
    tax
    lda.l layer_movements,x
    sta.b scratch_a
    plx
    bra .L23
.L22:
    rep #$20
    txa
    sec
    sbc.w #$0200
    tax
    bpl .L21
    rts
.L23:
    rep #$20
    lda.w #$0000
    sta.l object_speed_x,x
    sta.l object_rise,x
    lda.b scratch_a
    and.w #$0FFF
    stx.b led_hero
    jsl low(EventStartFar)
    rts
