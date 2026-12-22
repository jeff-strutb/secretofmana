; Leaving a map: walking out at an edge, through a door, at a slant, or being taken back.

; @routine C0:B9B6 MapLeaveWalkEnds
; WHAT IT DOES: Ends the short walk of the party when it is over.
; HOW: The led hero's count at $E00A says how long it lasts; at 0 $FF and $E1
; are cleared.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B9B6, $C0B9B6)
MapLeaveWalkEnds:
    rep #$10
    ldx.b led_hero
    lda.l object_stun,x
    bne .L1
    stz.b leave_state
    stz.b map_walk_way
.L1:
    rts

; @routine C0:B9C5 MapLeaveStart
; WHAT IT DOES: Starts the party's way out of the map.
; HOW: The way is in the low five bits of $E0. With none the screen just fades out;
; $1E waits until the led hero's count has run out. 1 to 4 walk straight on, and
; fade once the hero is hidden or past the edge of the screen; 5 to 10 open a
; door above the hero; from 11 on the party walks up, down or at a slant.
; Speeds have the way down in the high byte, the way across in the low one, bit 7
; for up and left. $4E tells the others to follow closely.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B9C5, $C0B9C5)
MapLeaveStart:
    sep #$20
    rep #$10
    ldx.b led_hero
    lda.b leave_way_and_facing
    and.b #$1F
    bne .L2
.L1:
    sep #$20
    lda.b leave_way_and_facing
    ora.b #$1F
    sta.b leave_way_and_facing
    jmp.w ScreenFadeOut
.L2:
    pha
    lda.b #$80
    sta.b party_gathering
    pla
    cmp.b #$1E
    bne .L3
    lda.l object_stun,x
    beq .L1
    rts
.L3:
    cmp.b #$05
    bcs .L7
    sta.b map_walk_way
    dec a
    sta.b scratch_a
    lda.b #$20
    tsb.b leave_state
    lda.l object_look_flags,x
    bmi .L4
    rep #$20
    lda.l object_screen_x,x
    cmp.w #$0100
    bcs .L4
    lda.l object_screen_y,x
    cmp.w #$0100
    bcc .L5
.L4:
    sep #$20
    lda.b #$20
    sta.l object_stun,x
    bra .L1
.L5:
    sep #$20
    ldy.w #$8200
    lda.b scratch_a
    beq .L6
    ldy.w #$0200
    dec a
    beq .L6
    ldy.w #$0002
    dec a
    beq .L6
    ldy.w #$0082
.L6:
    lda.b #$20
    sta.l object_stun,x
    rep #$20
    tya
    sta.l object_speed_x
    sta.l girl_speed_x
    sta.l sprite_child_speed_x
    rts
.L7:
    lsr.b party_gathering
    cmp.b #$0B
    bcs .L8
    jsr.w MapLeaveDoorSound
    xba
    pha
    lda.b #$82
    sta.l object_speed_y
    sta.l girl_speed_y
    sta.l sprite_child_speed_y
    lda.b #$00
    sta.l object_speed_x
    sta.l girl_speed_x
    sta.l sprite_child_speed_x
    lda.b #$10
    sta.l object_stun,x
    lda.b leave_way_and_facing
    and.b #$E0
    ora.b #$1F
    sta.b leave_way_and_facing
    phx
    jsr.w ScreenFadeOut
    plx
    pla
    brl MapLeaveOpenDoor
    %at($C0BA8B, $C0BA8B)
.L8:
    sta.b map_walk_way
    pha
    lda.b #$18
    sta.l object_stun,x
    lda.b leave_way_and_facing
    and.b #$E0
    ora.b #$1F
    sta.b leave_way_and_facing
    pla
    ldy.w #$8200
    cmp.b #$0B
    beq .L9
    ldy.w #$0200
    cmp.b #$0C
    beq .L9
    ldy.w #$0282
    cmp.b #$0D
    beq .L9
    ldy.w #$8202
    cmp.b #$0E
    beq .L9
    ldy.w #$0202
    cmp.b #$0F
    beq .L9
    ldy.w #$8282
.L9:
    rep #$20
    tya
    sta.l object_speed_x
    sta.l girl_speed_x
    sta.l sprite_child_speed_x
    jmp.w ScreenFadeOutFast

; @routine C0:BAD5 MapLeaveDoorSound
; WHAT IT DOES: Plays the sound of a door and says which picture it has.
; HOW: The six ways 5 to 10 have five sounds, $E8 to $EC, and four pictures.
; WAITS: no.
; Entry: a the way, x the hero's record. Exit: a the picture, 0 to 3, in the high
; byte.
    %at($C0BAD5, $C0BAD5)
MapLeaveDoorSound:
    cmp.b #$05
    beq .L5
    cmp.b #$06
    beq .L4
    cmp.b #$07
    beq .L3
    cmp.b #$08
    beq .L2
    cmp.b #$09
    beq .L1
    lda.b #$01
    xba
    lda.b #$EC
    bra ObjectAskSoundAtPlace
.L1:
    lda.b #$00
    xba
    lda.b #$EB
    bra ObjectAskSoundAtPlace
.L2:
    lda.b #$03
    xba
    lda.b #$EB
    bra ObjectAskSoundAtPlace
.L3:
    lda.b #$02
    xba
    lda.b #$EA
    bra ObjectAskSoundAtPlace
.L4:
    lda.b #$01
    xba
    lda.b #$E9
    bra ObjectAskSoundAtPlace
.L5:
    lda.b #$00
    xba
    lda.b #$E8

; @routine C0:BB11 ObjectAskSoundAtPlace
; WHAT IT DOES: Asks for a sound that comes from where an object is on the screen.
; HOW: The sound's number goes to $95. The upper four bits of the object's place
; across go to $0118, and twice into $0119, which the sound gets as its place.
; WAITS: no.
; Entry: a the sound, x the object's record. Exit: nothing.
    %at($C0BB11, $C0BB11)
ObjectAskSoundAtPlace:
    sta.b object_sound
    lda.l object_screen_x,x
    and.b #$F0
    sta.w object_sound_digit
    lsr a
    lsr a
    lsr a
    lsr a
    ora.w object_sound_digit
    sta.w object_sound_side
    rts

; @routine C0:BB27 ObjectAskSoundIfPlayer
; WHAT IT DOES: Asks for a sound at a hero's place if a player leads him.
; HOW: Looks at $E02C, which is 0 for a hero who goes by himself.
; WAITS: no.
; Entry: a the sound, x the hero's record. Exit: nothing.
    %at($C0BB27, $C0BB27)
ObjectAskSoundIfPlayer:
    pha
    lda.l object_player,x
    cmp.b #$01
    pla
    bcs ObjectAskSoundAtPlace
    rts

; @routine C0:BB32 MapLeaveOpenDoor
; WHAT IT DOES: Puts the open door into the map, in the field above the hero.
; HOW: A layer has a byte a field, 128 to a row; the second layer begins $4000
; bytes behind the first in $7F. The left half of a door is tiles $B2 and $B3, the
; right half $B6 and $B7; picture 0 is a left half, 1 a right half, 2 both with the
; hero at the left one and 3 both with him at the right one. $82 names the layer
; whose rows are to be sent to the screen anew, and $83 the line they start from:
; the hero's in the picture, less 2.
; WAITS: no.
; Entry: a the picture, x the hero's record. Exit: nothing.
    %at($C0BB32, $C0BB32)
MapLeaveOpenDoor:
    phb
    pha
    lda.b #$7E
    pha
    plb
    lda.b #$7F
    sta.b scratch_c
    lda.b #$41
    sta.b changed_field_layer
    lda.w object_plane,x
    ldy.w #$0000
    asl a
    bcc .L1
    lda.b #$C0
    sta.b changed_field_layer
    ldy.w #$4000
.L1:
    sty.b scratch_a
    rep #$20
    lda.w object_x,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_e
    lda.w object_y,x
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_e
    clc
    adc.b scratch_a
    sec
    sbc.w #$0080
    sta.b scratch_a
    sep #$20
    pla
    beq .L4
    dec a
    beq .L3
    dec a
    beq .L2
    ldy.b scratch_a
    dey
    sty.b scratch_a
.L2:
    ldy.w #$0001
    lda.b #$B2
    sta.b [scratch_a]
    lda.b #$B6
    sta.b [scratch_a],y
    ldy.w #$0080
    lda.b #$B3
    sta.b [scratch_a],y
    iny
    lda.b #$B7
    bra .L5
.L3:
    lda.b #$B6
    sta.b [scratch_a]
    ldy.w #$0080
    lda.b #$B7
    bra .L5
.L4:
    lda.b #$B2
    sta.b [scratch_a]
    ldy.w #$0080
    lda.b #$B3
.L5:
    sta.b [scratch_a],y
    lda.b changed_field_layer
    asl a
    rep #$20
    lda.w object_y,x
    bcc .L6
    sec
    sbc.b map_second_scroll_y
    bcs .L7
    adc.b second_wrap_or_hover_drift
    bra .L7
.L6:
    sec
    sbc.b map_scroll_y
    bcs .L7
    adc.b map_wrap_height
.L7:
    sep #$20
    sec
    sbc.b #$02
    sta.b changed_field_line
    plb
    rts

; @routine C0:BBD1 MapLeaveTakenBack
; WHAT IT DOES: Takes the party off the map and back to the place that was kept.
; HOW: The party stops, the hero concerned becomes the led one unless an event
; runs, the kept way back is fetched, and the marks for leaving and for arriving
; that way are set.
; WAITS: no.
; Entry: x the record of the hero whose $E04A is set. Exit: nothing.
    %at($C0BBD1, $C0BBD1)
MapLeaveTakenBack:
    rep #$20
    lda.w #$0000
    sta.l object_speed_x
    sta.l girl_speed_x
    sta.l sprite_child_speed_x
    sta.l object_rise,x
    sep #$20
    lda.b event_state
    bne .L1
    stx.b led_hero
.L1:
    jsl low(MapRecallReturn)
    sep #$20
    lda.b #$A0
    sta.b leave_way_and_facing
    lda.b #$40
    sta.b leave_state
    lda.b #$80
    sta.b map_arrival_kind
    rts

; @routine C0:BC01 MapLeaveForFlight
; WHAT IT DOES: Fades the map out; the flight over the world follows.
; HOW: $FF gets bit 7, for the flight, and bit 0, which tells the flight how it
; starts.
; WAITS: no.
; Entry: nothing. Exit: a $81, y the pace of the fade.
    %at($C0BC01, $C0BC01)
MapLeaveForFlight:
    jsr.w ScreenFadeOutFast
    sep #$20
    lda.b #$81
    sta.b leave_state
    rtl
