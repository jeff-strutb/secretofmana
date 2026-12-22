; voices.asm: what a voice sounds like between its notes: volume, pan and
; pitch as fades, slides, vibrato, tremolo and pan loops move them.

org !AT_StepTrackFades

; @routine SPC:09DF StepTrackFades
; WHAT IT DOES: One tick of everything that moves in a track by itself: volume and pan
; fades, the pitch slide, the pan loop.
; HOW: A fade adds its step while it has ticks left, and marks the voice only when the
; high byte changes. The slide adds its step to the pitch and clears it when its time is
; up. The pan loop's level stops at $7F and $80, and its step is negated every time its
; timer runs out.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
StepTrackFades:
    mov.w a,!vVolumeFadeTime+x
    beq .pan_fade
    dec a
    mov.w !vVolumeFadeTime+x,a
    mov.w a,!vVolume+x
    mov.b !zTemp,a
    mov.w a,!vVolume+1+x
    mov.b !zTemp+1,a
    mov.w a,!vVolumeStep+1+x
    mov y,a
    mov.w a,!vVolumeStep+x
    addw ya,!zTemp
    mov.w !vVolume+x,a
    mov a,y
    cmp.w a,!vVolume+1+x
    mov.w !vVolume+1+x,a
    beq .pan_fade
    or !zVolumeChanged,!zVoiceBit
.pan_fade:
    mov.w a,!vPanFadeTime+x
    beq .slide
    dec a
    mov.w !vPanFadeTime+x,a
    mov.w a,!vPan+x
    mov.b !zTemp,a
    mov.w a,!vPan+1+x
    mov.b !zTemp+1,a
    mov.w a,!vPanStep+1+x
    mov y,a
    mov.w a,!vPanStep+x
    addw ya,!zTemp
    mov.w !vPan+x,a
    mov a,y
    cmp.w a,!vPan+1+x
    mov.w !vPan+1+x,a
    beq .slide
    or !zVolumeChanged,!zVoiceBit
.slide:
    mov.w a,!vSlideStep+x
    mov.b !zTemp,a
    mov.w a,!vSlideStep+1+x
    mov.b !zTemp+1,a
    movw ya,!zTemp
    beq .pan_loop
    mov.w a,!vSlideTime+x
    dec a
    bne .sliding
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
.sliding:
    mov.w !vSlideTime+x,a
    mov.w a,!vPitch+1+x
    mov y,a
    mov.w a,!vPitch+x
    addw ya,!zTemp
    mov.w !vPitch+x,a
    mov a,y
    mov.w !vPitch+1+x,a
    or !zPitchChanged,!zVoiceBit
.pan_loop:
    mov.w a,!vPanLoopDepth+x
    beq .done
    mov.w a,!vPanLoopStep+x
    mov.b !zTemp,a
    mov.w a,!vPanLoopStep+1+x
    mov.b !zTemp+1,a
    mov.w a,!vPanLoopLevel+1+x
    mov y,a
    mov.b !zTemp+2,a
    mov.w a,!vPanLoopLevel+x
    addw ya,!zTemp
    mov.w !vPanLoopLevel+x,a
    mov a,y
    bbs !zTemp+1.7,.below
    bbs !zTemp+2.7,.limited
    bpl .limited
    mov a,#$7F
    bra .limited
.below:
    bbc !zTemp+2.7,.limited
    bmi .limited
    mov a,#$80
.limited:
    cmp.w a,!vPanLoopLevel+1+x
    mov.w !vPanLoopLevel+1+x,a
    beq .pan_loop_timer
    or !zVolumeChanged,!zVoiceBit
.pan_loop_timer:
    mov.w a,!vPanLoopTimer+x
    dec a
    bne .keep_timer
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
    mov.b a,!zTemp
    mov.w !vPanLoopStep+x,a
    mov.b a,!zTemp+1
    mov.w !vPanLoopStep+1+x,a
    mov.w a,!vPanLoopRate+x
.keep_timer:
    mov.w !vPanLoopTimer+x,a
.done:
    ret

; @routine SPC:0AC0 UpdateVoice
; WHAT IT DOES: One timer tick of a sounding voice: moves its vibrato and tremolo, and
; writes its volume and pitch to the DSP if they changed.
; HOW: Both run once their delay is over, and jump when their timer runs out: TurnLfo
; gives the new swing. A vibrato's becomes a part of the note's pitch, 15/256 at most.
; The volume is the track's with the tremolo: louder up to $FF, or down to a part. Music
; is scaled by the S-CPU's music volume and, unless it plays the one instrument that is
; left out, by the song's own; effects by a fixed 9/16. The pan with its loop stops at
; either side, and mono stands in the middle; left and right get the pan's complement
; and the pan as fractions, a muted voice 0. zVoiceLevels keeps both and the DSP gets
; half of each. With SwapEffectSides an effect's two sides change places. The pitch is
; the note's with its vibrato, and for music the S-CPU's ratio: a half to nearly double.
; WAITS: no.
; Entry: X and zTrack the track, zVoiceBit its voice. Exit: X kept.
UpdateVoice:
    mov.w a,!vVibratoDepth+x
    beq .tremolo
    mov y,a
    mov.w a,!vVibratoDelayLeft+x
    bne .tremolo
    mov.w a,!vVibratoTimer+x
    dec a
    bne .keep_vibrato_timer
    mov.w a,!vVibratoGrowth+x
    movw !zTemp,ya
    mov.w a,!vVibratoSwing+x
    mov.b !zTemp+2,a
    call TurnLfo
    mov.w !vVibratoSwing+x,a
    asl a
    bne .swinging
    mov y,a
    bra .store_vibrato
    ; the swing's part of the pitch: 15/256 of it times the depth
.swinging:
    push p
    push a
    push a
    mov.b a,!zTemp
    mov.w !vVibratoGrowth+x,a
    mov y,#$0F
    mov.w a,!vPitch+1+x
    mul ya
    movw !zTemp+2,ya
    mov y,#$0F
    mov.w a,!vPitch+x
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+2
    mov.b !zTemp+2,a
    pop a
    mul ya
    movw !zTemp+4,ya
    pop a
    mov.b y,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+4
    pop p
    bcc .store_vibrato
    eor a,#$FF
    mov.b !zTemp+4,a
    mov a,y
    eor a,#$FF
    mov.b !zTemp+5,a
    incw !zTemp+4
    movw ya,!zTemp+4
.store_vibrato:
    mov.w !vVibratoPitch+x,a
    mov a,y
    mov.w !vVibratoPitch+1+x,a
    or !zPitchChanged,!zVoiceBit
    mov.w a,!vVibratoRate+x
.keep_vibrato_timer:
    mov.w !vVibratoTimer+x,a
.tremolo:
    mov.w a,!vTremoloDepth+x
    beq .write
    mov y,a
    mov.w a,!vTremoloDelayLeft+x
    bne .write
    mov.w a,!vTremoloTimer+x
    dec a
    bne .keep_tremolo_timer
    mov.w a,!vTremoloGrowth+x
    movw !zTemp,ya
    mov.w a,!vTremoloSwing+x
    mov.b !zTemp+2,a
    call TurnLfo
    mov.w !vTremoloSwing+x,a
    mov.w !vTremoloLevel+x,a
    mov.b a,!zTemp
    mov.w !vTremoloGrowth+x,a
    or !zVolumeChanged,!zVoiceBit
    mov.w a,!vTremoloRate+x
.keep_tremolo_timer:
    mov.w !vTremoloTimer+x,a
    ; the DSP hears of it only if something changed
.write:
    movw ya,!zVolumeChanged
    bne .changed
    ret
.changed:
    mov a,x
    and a,#$0F
    mov.b !zTemp,a
    xcn a
    lsr a
    mov.b !zTemp+1,a
    mov.b a,!zVoiceBit
    and.b a,!zVolumeChanged
    bne .volume
    jmp .pitch
.volume:
    mov !zTemp+2,#$80
    bbs !zFlags.0,.loudness
    mov.w a,!vPan+1+x
    clrc
    adc.w a,!vPanLoopLevel+1+x
    push a
    mov.w a,!vPanLoopLevel+1+x
    pop a
    bmi .pan_below
    bcc .store_pan
    mov a,#$FF
    bra .store_pan
.pan_below:
    bcs .store_pan
    mov a,#$00
.store_pan:
    eor a,#$FF
    mov.b !zTemp+2,a
.loudness:
    mov.w a,!vVolume+1+x
    mov y,a
    mov.b !zTemp+3,a
    mov.w a,!vTremoloLevel+x
    asl a
    beq .scaled
    bcc .louder_or_quieter
    eor a,#$FF
    inc a
.louder_or_quieter:
    mul ya
    bcs .scaled
    mov a,y
    adc.b a,!zTemp+3
    bcc .limited
    mov a,#$FF
.limited:
    mov y,a
    ; then the volumes it is scaled by
.scaled:
    cmp x,#$10
    bcs .effect_volume
    mov.b a,!zMusicVolume+1
    mul ya
    mov.w a,!vFullVolumeInstrument
    cmp.b a,!zInstrument+x
    beq .sides
    mov.b a,!zSongVolume
    bra .scale
.effect_volume:
    mov a,#$90
.scale:
    mul ya
    ; left and then right with the complement of the pan
.sides:
    mov.b !zTemp+3,y
    cmp x,#$10
    bcc .first_side
    mov1 c,!zFlags.3
    mov1 !zTemp.0,c
.first_side:
    mov.b a,!zTemp+2
.next_side:
    mov y,a
    mov.b a,!zTemp+3
    mul ya
    mov.b a,!zVoiceBit
    and.b a,!zMutedVoices
    beq .audible
    mov y,#$00
.audible:
    mov a,y
    mov.b y,!zTemp
    mov.w !zVoiceLevels+y,a
    lsr a
    mov y,a
    mov.b a,!zTemp+1
    cmp x,#$10
    bcc .write_side
    bbc !zFlags.3,.write_side
    eor a,#$01
.write_side:
    mov.b !DSP_ADDRESS,a
    mov.b !DSP_DATA,y
    mov.b a,!zTemp+2
    eor a,#$FF
    not1 !zTemp.0
    inc.b !zTemp+1
    bbc !zTemp+1.1,.next_side
.pitch:
    set1 !zTemp+1.1
    mov.b a,!zVoiceBit
    and.b a,!zPitchChanged
    beq .done
    mov.w a,!vPitch+x
    mov.b !zTemp+2,a
    mov.w a,!vPitch+1+x
    mov.b !zTemp+3,a
    mov.w a,!vVibratoPitch+1+x
    mov y,a
    mov.w a,!vVibratoPitch+x
    addw ya,!zTemp+2
    movw !zTemp+2,ya
    cmp x,#$10
    bcs .write_pitch
    mov.b a,!zPitchScale+1
    eor a,#$80
    push p
    push a
    mul ya
    movw !zTemp+4,ya
    pop a
    mov.b y,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+4
    pop p
    bmi .write_pitch
    asl a
    push a
    mov a,y
    rol a
    mov y,a
    pop a
    addw ya,!zTemp+2
.write_pitch:
    mov.b x,!zTemp+1
    mov.b !DSP_ADDRESS,x
    mov.b !DSP_DATA,a
    inc x
    mov.b !DSP_ADDRESS,x
    mov.b !DSP_DATA,y
    mov.b x,!zTrack
.done:
    mov.b a,!zVoiceBit
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    ret

; @routine SPC:0C5E TurnLfo
; WHAT IT DOES: Turns a vibrato or tremolo over: gives the level it jumps to.
; HOW: Away from the note it goes back to it, and from the note it goes out by twice the
; depth plus one, to the side the shape names. The shape for both sides first turns the
; level it is at over to the other side, and only then goes on to the next. A delayed
; one grows: its first three ways out are a quarter, a half and three quarters of the
; depth, a bit of the growth for each.
; WAITS: no.
; Entry: Y the depth and shape, zTemp the growth left, zTemp + 1 the depth again, zTemp
; + 2 the level now. Exit: A the new level: bit 7 below or quieter, the rest how far;
; zTemp the growth left; X kept.
TurnLfo:
    mov a,y
    and a,#$3F
    asl a
    inc a
    bbc !zTemp+1.7,.turn
    bbc !zTemp+1.6,.turn
    bbc !zTemp+2.7,.other_side
    mov !zTemp+2,#$00
.turn:
    asl.b !zTemp+2
    bne .back_to_note
    mov.b y,!zTemp
    beq .sign
    bbc !zTemp.0,.second_quarter
    clr1 !zTemp.0
    lsr a
    lsr a
    bne .sign
    inc a
    bra .sign
.second_quarter:
    bbc !zTemp.1,.third_quarter
    clr1 !zTemp.1
    lsr a
    bne .sign
    inc a
    bra .sign
.third_quarter:
    clr1 !zTemp.2
    lsr a
    mov.b !zTemp+4,a
    lsr a
    clrc
    adc.b a,!zTemp+4
    bne .sign
    inc a
    bra .sign
.back_to_note:
    mov a,#$00
.sign:
    and !zTemp+1,#$40
    asl.b !zTemp+1
    eor !zTemp+1,#$80
    or.b a,!zTemp+1
    bra .done
.other_side:
    mov.b a,!zTemp+2
    or a,#$80
.done:
    ret
