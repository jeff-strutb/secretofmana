; The commands of the animation scripts. Each is an odd byte in a script, with what it needs after it.

; @routine C2:1462 AnimationTurnAcross
; WHAT IT DOES: Command $01: turns the actor's picture over from left to right, or back.
; HOW: Turns bit 6 of its look over.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C21462, $C21437)
AnimationTurnAcross:
    ldx.b actor_now
    lda.w actor_look,x
    eor.w #$0040
    sta.w actor_look,x
    rts

; @routine C2:146E AnimationTurnDown
; WHAT IT DOES: Command $03: turns the actor's picture upside down, or back.
; HOW: Turns bit 7 of its look over.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C2146E, $C21443)
AnimationTurnDown:
    ldx.b actor_now
    lda.w actor_look,x
    eor.w #$0080
    sta.w actor_look,x
    rts

; @routine C2:147A AnimationPlainAcross
; WHAT IT DOES: Command $05: shows the actor's picture as it is drawn from left to right.
; HOW: Clears bit 6 of its look.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C2147A, $C2144F)
AnimationPlainAcross:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FFBF
    sta.w actor_look,x
    rts

; @routine C2:1486 AnimationPlainDown
; WHAT IT DOES: Command $09: shows the actor's picture the right way up.
; HOW: Clears bit 7 of its look.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C21486, $C2145B)
AnimationPlainDown:
    ldx.b actor_now
    lda.w actor_look,x
    and.w #$FF7F
    sta.w actor_look,x
    rts

; @routine C2:1492 AnimationMirrorAcross
; WHAT IT DOES: Command $07: shows the actor's picture turned over from left to right.
; HOW: Sets bit 6 of its look.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C21492, $C21467)
AnimationMirrorAcross:
    ldx.b actor_now
    lda.w actor_look,x
    ora.w #$0040
    sta.w actor_look,x
    rts

; @routine C2:149E AnimationMirrorDown
; WHAT IT DOES: Command $0B: shows the actor's picture upside down.
; HOW: Sets bit 7 of its look.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C2149E, $C21473)
AnimationMirrorDown:
    ldx.b actor_now
    lda.w actor_look,x
    ora.w #$0080
    sta.w actor_look,x
    rts

; @routine C2:14AA AnimationMove
; WHAT IT DOES: Command $0D: moves the actor by a number of dots across and down, unless something bars it.
; HOW: Two signed bytes, across and down, each turned over with the picture. Each way is tried by itself;
; where a wall or a character stands the step is taken back and the actor slips a little along it instead.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
    %at($C214AA, $C2147F)
AnimationMove:
    sep #$20
    stz.b picture_scratch_1+1
    stz.b picture_scratch_2+1
    ldx.b actor_now
    lda.b [actor_script],y
    sta.b picture_scratch_1
    lda.w actor_look,x
    bit.b #$40
    beq .L1
    lda.b picture_scratch_1
    eor.b #$FF
    inc a
    sta.b picture_scratch_1
.L1:
    iny
    lda.b [actor_script],y
    sta.b picture_scratch_2
    lda.w actor_look,x
    bit.b #$80
    beq .L2
    lda.b picture_scratch_2
    eor.b #$FF
    inc a
    sta.b picture_scratch_2
.L2:
    lda.b picture_scratch_1
    bpl .L3
    lda.b #$FF
    sta.b picture_scratch_1+1
.L3:
    lda.b picture_scratch_2
    bpl .L4
    lda.b #$FF
    sta.b picture_scratch_2+1
.L4:
    iny
    phy
    rep #$20
    lda.b picture_scratch_1
    clc
    adc.w actor_map_x,x
    sta.w actor_map_x,x
    jsr.w ActorTouchesWall
    bcs .L5
    jsr.w ActorTouchesHero
    bcc .L6
.L5:
    lda.w actor_map_x,x
    sec
    sbc.b picture_scratch_1
    sta.w actor_map_x,x
    jsr.w ActorSlideDown
.L6:
    lda.b picture_scratch_2
    clc
    adc.w actor_map_y,x
    sta.w actor_map_y,x
    jsr.w ActorTouchesWall
    bcs .L7
    jsr.w ActorTouchesHero
    bcc .L8
.L7:
    lda.w actor_map_y,x
    sec
    sbc.b picture_scratch_2
    sta.w actor_map_y,x
    jsr.w ActorSlideAcross
.L8:
    ply
    rts

; @routine C2:17E4 AnimationNothing
; WHAT IT DOES: Command $0F: does nothing.
; HOW: Only hands the actor's record back.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C217E4, $C217B9)
AnimationNothing:
    ldx.b actor_now
    rts

; @routine C2:17E7 AnimationGoTo
; WHAT IT DOES: Command $11: goes on at another place of the script.
; HOW: The word after it is the offset; it is noted in the record too.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the new offset.
    %at($C217E7, $C217BC)
AnimationGoTo:
    ldx.b actor_now
    lda.b [actor_script],y
    tay
    sta.w actor_animation_at,x
    rts

; @routine C2:17F0 AnimationSetNumber
; WHAT IT DOES: Command $13: puts a word into one of the numbers the actor keeps for itself.
; HOW: The first word is an offset from $B0 of the record, the second the value.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the two words.
    %at($C217F0, $C217C5)
AnimationSetNumber:
    lda.b [actor_script],y
    clc
    adc.b actor_now
    tax
    iny
    iny
    lda.b [actor_script],y
    sta.w actor_owner,x
    iny
    iny
    ldx.b actor_now
    rts

; @routine C2:1802 AnimationChange
; WHAT IT DOES: Command $15: goes over to another animation, from its start.
; HOW: Notes the number in the record and takes that script's address from the table.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and offset 0.
    %at($C21802, $C217D7)
AnimationChange:
    ldx.b actor_now
    lda.b [actor_script],y
    sta.w actor_animation,x
    stz.w actor_animation_at,x
    asl a
    tax
    lda.l animation_scripts,x
    sta.b actor_script
    ldy.w #$0000
    ldx.b actor_now
    rts

; @routine C2:181A AnimationSound
; WHAT IT DOES: Command $17: plays a sound.
; HOW: Of the word after it the low byte is the sound's number.
; WAITS: as the sound program's routine does.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
    %at($C2181A, $C217EF)
AnimationSound:
    lda.b [actor_script],y
    iny
    iny
    ldx.w #$000F
    jsr.w SoundActorEffect
    ldx.b actor_now
    rts

; @routine C2:1827 AnimationSetBank
; WHAT IT DOES: Command $19: sets the bank the actor's pictures are read from.
; HOW: One byte, into the third byte of the picture's address in the record.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the byte.
    %at($C21827, $C217FC)
AnimationSetBank:
    ldx.b actor_now
    lda.b [actor_script],y
    iny
    sep #$20
    sta.w actor_picture+2,x
    rep #$20
    rts

; @routine C2:1834 AnimationRepeat
; WHAT IT DOES: Command $1B: begins the animation again.
; HOW: Hands back offset 0.
; WAITS: no.
; Entry: nothing. Exit: the actor's record and offset 0.
    %at($C21834, $C21809)
AnimationRepeat:
    ldx.b actor_now
    ldy.w #$0000
    rts

; @routine C2:183A AnimationHeroPose
; WHAT IT DOES: Command $1D: gives the character the actor is after a number for the byte at $E5 of the
; second half of his record.
; HOW: Left out if one of the bits $C568 of his condition is set or the byte at $60 of his record is not 0.
; The number is one byte.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the byte.
    %at($C2183A, $C2180F)
AnimationHeroPose:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.w actor_conditions,x
    and.w #$C568
    bne .L1
    lda.w actor_effect,x
    and.w #$00FF
    bne .L1
    lda.b [actor_script],y
    iny
    phy
    sep #$20
    sta.w actor_act_wanted,x
    rep #$20
    ply
    ldx.b actor_now
    rts
.L1:
    iny
    ldx.b actor_now
    rts

; @routine C2:186C AnimationPlaceHero
; WHAT IT DOES: Command $1F: puts the character the actor is after at a place seen from the actor, as when
; it holds him.
; HOW: Two signed bytes, across and down from the actor's place, turned over with the picture.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
    %at($C2186C, $C21841)
AnimationPlaceHero:
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    sep #$20
    stz.b actor_scratch_3+1
    stz.b actor_scratch_4+1
    lda.b [actor_script],y
    sta.b actor_scratch_3
    bpl .L1
    lda.b #$FF
    sta.b actor_scratch_3+1
.L1:
    iny
    lda.b [actor_script],y
    sta.b actor_scratch_4
    bpl .L2
    lda.b #$FF
    sta.b actor_scratch_4+1
.L2:
    iny
    rep #$20
    lda.w actor_look,x
    bit.w #$0040
    beq .L3
    lda.b actor_scratch_3
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_3
.L3:
    lda.w actor_look,x
    bit.w #$0080
    beq .L4
    lda.b actor_scratch_4
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_4
.L4:
    lda.w actor_nearest_hero,x
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    lda.b actor_scratch_1
    clc
    adc.b actor_scratch_3
    sta.w hero_x,x
    lda.b actor_scratch_2
    clc
    adc.b actor_scratch_4
    sta.w hero_y,x
    ldx.b actor_now
    rts

; @routine C2:18D6 AnimationHeroPush
; WHAT IT DOES: Command $21: writes two bytes at $40 and $41 of the record of the character the actor is
; after, five times the second at $0A, and stops his two speeds.
; HOW: Two bytes follow; the second is used twice.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
    %at($C218D6, $C218AB)
AnimationHeroPush:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.b [actor_script],y
    iny
    sta.w actor_speed_y,x
    lda.b [actor_script],y
    sta.w actor_speed_y+1,x
    asl a
    asl a
    clc
    adc.b [actor_script],y
    iny
    sta.w hero_stun,x
    stz.w hero_speed_x,x
    stz.w hero_speed_y,x
    rep #$20
    ldx.b actor_now
    rts

; @routine C2:1906 AnimationHeroSpeed
; WHAT IT DOES: Command $23: gives the character the actor is after two speeds, across and down, and writes
; five times a third number at $0A of his record.
; HOW: Three bytes follow. The speeds are not turned over with the picture.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the three bytes.
    %at($C21906, $C218DB)
AnimationHeroSpeed:
    ldx.b actor_now
    lda.w actor_nearest_hero,x
    and.w #$00FF
    xba
    asl a
    clc
    adc.w #$E000
    tax
    sep #$20
    lda.b [actor_script],y
    iny
    sta.w hero_speed_x,x
    lda.b [actor_script],y
    iny
    sta.w hero_speed_y,x
    lda.b [actor_script],y
    asl a
    asl a
    clc
    adc.b [actor_script],y
    iny
    sta.w hero_stun,x
    rep #$20
    ldx.b actor_now
    rts

; @routine C2:1933 AnimationAddActor
; WHAT IT DOES: Command $25: puts another actor beside this one that only plays an animation.
; HOW: A word, its animation, and two signed bytes, where it stands seen from the actor. Its look is taken
; from the actor's with some bits changed. It gets the height of the actor, the actor's record and the two
; offsets. Whether there was room for one is not looked at: with all records in use the numbers are written
; to places between $34 and $BE of the first page of memory.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the four bytes.
    %at($C21933, $C21908)
AnimationAddActor:
    stz.b actor_scratch_3+1
    stz.b actor_scratch_4+1
    lda.b [actor_script],y
    iny
    iny
    sta.b actor_scratch_2
    jsr.w AnimationReadPlace
    phy
    lda.w actor_look,x
    and.w #$88E7
    ora.w #$0220
    tay
    ldx.w #lo16(ActorCarriedUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_2
    sta.w actor_animation,x
    lda.b actor_scratch_6
    sta.w actor_map_x,x
    lda.b actor_scratch_7
    sta.w actor_map_y,x
    lda.b actor_scratch_5
    sta.w actor_altitude,x
    lda.b actor_scratch_8
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_script_place,x
    lda.b actor_scratch_4
    sta.w actor_start_routine,x
    ldx.b actor_now
    ply
    rts

; @routine C2:1978 AnimationReadPlace
; WHAT IT DOES: Reads a place seen from the actor out of the script and works out where on the map it is.
; HOW: Two signed bytes, across and down, turned over with the picture and added to the actor's place. The
; actor's height and its record are put down beside them.
; WAITS: no.
; Entry: at, the offset in the script; the words at (actor_scratch_3 + 1) and (actor_scratch_4 + 1) cleared. Exit: the actor's
; record and the offset after the two bytes.
    %at($C21978, $C2194D)
AnimationReadPlace:
    sep #$20
    lda.b [actor_script],y
    sta.b actor_scratch_3
    bpl .L1
    lda.b #$FF
    sta.b actor_scratch_3+1
.L1:
    iny
    lda.b [actor_script],y
    sta.b actor_scratch_4
    bpl .L2
    lda.b #$FF
    sta.b actor_scratch_4+1
.L2:
    iny
    phy
    rep #$20
    ldx.b actor_now
    lda.w actor_look,x
    bit.w #$0040
    beq .L3
    lda.b actor_scratch_3
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_3
.L3:
    lda.w actor_look,x
    bit.w #$0080
    beq .L4
    lda.b actor_scratch_4
    eor.w #$FFFF
    inc a
    sta.b actor_scratch_4
.L4:
    lda.w actor_map_x,x
    clc
    adc.b actor_scratch_3
    sta.b actor_scratch_6
    lda.w actor_map_y,x
    clc
    adc.b actor_scratch_4
    sta.b actor_scratch_7
    lda.w actor_altitude,x
    sta.b actor_scratch_5
    stx.b actor_scratch_8
    ply
    rts

; @routine C2:19CE AnimationClearLayer
; WHAT IT DOES: Command $27: fills the map layer an actor is drawn on, $400 bytes from 7F:BC00, with one
; value.
; HOW: Channel 7 copies a fixed byte of the program, the one before the routine at C2:0D53, into work RAM.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C219CE, $C219A3)
AnimationClearLayer:
    lda.w #$BC00
    sta.l WMADDL
    lda.w #ver($0D52,$0D27)
    sta.l A1T7L
    lda.w #$0400
    sta.l DAS7L
    sep #$20
    lda.b #$01
    sta.l WMADDH
    lda.b #$08
    sta.l DMAP7
    lda.b #$80
    sta.l BBAD7
    lda.b #$C2
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    rts

; @routine C2:1A06 AnimationFlickerOn
; WHAT IT DOES: Command $29: lets the actor flicker.
; HOW: Sets bit 2 of its flags, with which it is drawn only every second frame.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C21A06, $C219DB)
AnimationFlickerOn:
    ldx.b actor_now
    lda.w actor_flags,x
    ora.w #$0004
    sta.w actor_flags,x
    rts

; @routine C2:1A12 AnimationFlickerOff
; WHAT IT DOES: Command $2B: ends the actor's flickering.
; HOW: Clears bits 1 and 2 of its flags.
; WAITS: no.
; Entry: nothing. Exit: the actor's record.
    %at($C21A12, $C219E7)
AnimationFlickerOff:
    ldx.b actor_now
    lda.w actor_flags,x
    and.w #$FFF9
    sta.w actor_flags,x
    rts

; @routine C2:1A1E AnimationEvent
; WHAT IT DOES: Command $2D: starts an event.
; HOW: The word after it is the event's number.
; WAITS: as the event's start does.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
    %at($C21A1E, $C219F3)
AnimationEvent:
    lda.b [actor_script],y
    iny
    iny
    phy
    jsr.w ActorAskForMessage
    ply
    ldx.b actor_now
    rts

; @routine C2:1A2A AnimationSetLine
; WHAT IT DOES: Command $2F: sets the line by which it is decided who is drawn in front of the actor.
; HOW: One word, into the record's place from the top on the screen. It stays only for an actor with bit 5 of
; its look, whose line is not worked out anew when it is drawn.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
    %at($C21A2A, $C219FF)
AnimationSetLine:
    lda.b [actor_script],y
    iny
    iny
    ldx.b actor_now
    sta.w actor_screen_y,x
    rts

; @routine C2:1A34 AnimationShiftPicture
; WHAT IT DOES: Command $31: moves the actor's picture against its place.
; HOW: Two bytes, across and down, kept in the record and added to each sprite.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
    %at($C21A34, $C21A09)
AnimationShiftPicture:
    lda.b [actor_script],y
    ldx.b actor_now
    sta.w actor_picture_shift,x
    iny
    iny
    rts

; @routine C2:1A3E AnimationAddActorAs
; WHAT IT DOES: Command $33: puts another actor beside this one that only plays an animation, with a look of
; its own.
; HOW: As command $25, but a word with the look follows the animation's number.
; WAITS: no.
; Entry: at, the offset in the script. Exit: the actor's record and the offset after the six bytes.
    %at($C21A3E, $C21A13)
AnimationAddActorAs:
    stz.b actor_scratch_3+1
    stz.b actor_scratch_4+1
    lda.b [actor_script],y
    iny
    iny
    sta.b actor_scratch_2
    lda.b [actor_script],y
    iny
    iny
    sta.b aim_step_x_part
    jsr.w AnimationReadPlace
    phy
    ldy.b aim_step_x_part
    ldx.w #lo16(ActorCarriedUpdate)
    jsr.w ActorMake
    lda.b actor_scratch_2
    sta.w actor_animation,x
    lda.b actor_scratch_6
    sta.w actor_map_x,x
    lda.b actor_scratch_7
    sta.w actor_map_y,x
    lda.b actor_scratch_5
    sta.w actor_altitude,x
    lda.b actor_scratch_8
    sta.w actor_owner,x
    lda.b actor_scratch_3
    sta.w actor_script_place,x
    lda.b actor_scratch_4
    sta.w actor_start_routine,x
    ldx.b actor_now
    ply
    rts
