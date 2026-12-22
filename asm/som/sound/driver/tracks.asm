; tracks.asm: reading a track: its notes, its commands, what lies ahead, and
; its end.
;
; A byte below $B4 is a note: over 15 the semitone, the rest its length in
; NoteLengths. Up to $C2 it is a tie and up to $D1 a rest, with their
; lengths. $D2 to $FF are commands.

org !AT_StepTrack

; @routine SPC:03B1 StepTrack
; WHAT IT DOES: Plays a track's next event: carries out the commands before it, then
; strikes a note, goes on with one, or rests.
; HOW: Commands run until a note, tie or rest comes, or the track ends. The event's
; length sets the wait, and FindNextNote tells whether the note will be tied. A rest
; needs nothing more: the note before it has been keyed off already. A note sets the
; pitch from octave, semitone and transposition, starts vibrato and tremolo afresh and
; marks the voice for the next tick; a song's note is dropped while an effect has its
; voice, and only its length counts. After a note or a tie a slide the track has asked
; for starts: the way to the new pitch over its ticks, at least 1 each.
; WAITS: no.
; Entry: X and zTrack the track, zVoiceBit its voice. Exit: X kept.
StepTrack:
    call ReadTrackByte
    cmp a,#$D2
    bcc .event
    call RunTrackCommand
    bra StepTrack
    ; a note or tie or rest: its length first
.event:
    mov y,#$00
    mov x,#$0F
    div ya,x
    mov.b x,!zTrack
    mov.w a,NoteLengths+y
    mov.b !zTrackWait+x,a
    call FindNextNote
    cmp !zParam,#$B4
    bcc .note
    cmp !zParam,#$C3
    bcs .done
    jmp .slide
.done:
    ret
    ; a music note is dropped while an effect has the voice
.note:
    cmp x,#$10
    bcs .play
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .done
.play:
    mov.b a,!zParam
    mov y,#$00
    mov x,#$0F
    div ya,x
    mov.b !zParam,a
    mov.b x,!zTrack
    mov.b a,!zOctave+x
    mov y,#$0C
    mul ya
    clrc
    adc.b a,!zParam
    clrc
    adc.w a,!vTranspose+x
    setc
    sbc a,#$0A
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.b a,!zPitch
    mov.w !vPitch+x,a
    mov.b a,!zPitch+1
    mov.w !vPitch+1+x,a
    mov y,#$07
    mov.w a,!vVibratoDepth+x
    beq .tremolo
    cmp a,#$C0
    bcs .vibrato_up
    mov a,#$00
    bra .vibrato_starts
.vibrato_up:
    mov a,#$80
.vibrato_starts:
    mov.w !vVibratoSwing+x,a
    mov a,#$01
    mov.w !vVibratoTimer+x,a
    mov.w a,!vVibratoDelay+x
    mov.w !vVibratoDelayLeft+x,a
    beq .no_growth
    mov a,y
    bra .store_growth
.no_growth:
    mov a,#$00
.store_growth:
    mov.w !vVibratoGrowth+x,a
.tremolo:
    mov.w a,!vTremoloDepth+x
    beq .clear_levels
    cmp a,#$C0
    bcs .tremolo_up
    mov a,#$00
    bra .tremolo_starts
.tremolo_up:
    mov a,#$80
.tremolo_starts:
    mov.w !vTremoloSwing+x,a
    mov a,#$01
    mov.w !vTremoloTimer+x,a
    mov.w a,!vTremoloDelay+x
    mov.w !vTremoloDelayLeft+x,a
    beq .no_tremolo_growth
    mov a,y
    bra .store_tremolo_growth
.no_tremolo_growth:
    mov a,#$00
.store_tremolo_growth:
    mov.w !vTremoloGrowth+x,a
    mov a,#$00
.clear_levels:
    mov.w !vVibratoPitch+x,a
    mov.w !vVibratoPitch+1+x,a
    mov.w !vTremoloLevel+x,a
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    cmp x,#$10
    bcs .key_on
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .slide
.key_on:
    or !zVolumeChanged,!zVoiceBit
    or !zPitchChanged,!zVoiceBit
    or !zKeyOn,!zVoiceBit
    call WriteInstrument
    ; a slide the track asked for: the way to its note
.slide:
    mov.w a,!vSlideInterval+x
    beq .no_slide
    clrc
    adc.w a,!vNote+x
    mov.w !vNote+x,a
    call WorkOutPitch
    mov.w a,!vPitch+x
    mov.b !zTemp,a
    mov.w a,!vPitch+1+x
    mov.b !zTemp+1,a
    movw ya,!zPitch
    setc
    subw ya,!zTemp
    movw !zTemp,ya
    push p
    bcs .way
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.way:
    mov.w a,!vSlideTime+x
    bne .divide
    mov !zTemp,!zTemp+1
    mov !zTemp+1,#$00
    bra .at_least_1
    ; over its ticks
.divide:
    mov x,a
    mov.b a,!zTemp+1
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov.b a,!zTemp
    div ya,x
    mov.b !zTemp,a
.at_least_1:
    movw ya,!zTemp
    bne .sign
    inc.b !zTemp
.sign:
    pop p
    bcs .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.store_step:
    mov.b x,!zTrack
    mov.b a,!zTemp
    mov.w !vSlideStep+x,a
    mov.b a,!zTemp+1
    mov.w !vSlideStep+1+x,a
    mov a,#$00
    mov.w !vSlideInterval+x,a
.no_slide:
    ret

org !AT_RunTrackCommand

; @routine SPC:054E RunTrackCommand
; WHAT IT DOES: Carries out one sequence command, $D2 to $FF.
; HOW: The routine's address from TrackCommands is pushed, and the RET of ReadTrackByte
; goes to it with the command's first parameter in A; a command without parameters gets
; 0 there, which the commands that switch something off use. EndTrack drops the return
; address and goes back to the caller of StepTrack.
; WAITS: no.
; Entry: X and zTrack the track, A the command, carry set, zVoiceBit the voice. Exit: X
; kept; true when the track ended.
RunTrackCommand:
    sbc a,#$D2
    asl a
    mov y,a
    mov.w a,TrackCommands+1+y
    push a
    mov.w a,TrackCommands+y
    push a
    mov a,y
    lsr a
    mov y,a
    mov.w a,TrackCommandLengths+y
    beq ReadTrackByte_done

; @routine SPC:0562 ReadTrackByte
; WHAT IT DOES: Reads a track's next byte.
; HOW: Moves the track's position on. Its RET is also the one RunTrackCommand jumps
; with.
; WAITS: no.
; Entry: X the track. Exit: A the byte, zParam too; X and Y kept.
ReadTrackByte:
    mov a,(!zTrackPos+x)
    mov.b !zParam,a
    inc.b !zTrackPos+x
    bne .done
    inc.b !zTrackPos+1+x
    ; to the command's routine when RunTrackCommand fell in here
.done:
    ret

; @routine SPC:056D FindNextNote
; WHAT IT DOES: Looks ahead for the track's next note, tie or rest, to know whether the
; note in hand must be let go before it.
; HOW: Follows the sequence with zPointer and zPeekDepth, which start as copies of the
; track's own: jumps and loops are taken as the track will take them, other commands
; stepped over. A tie puts the voice in the hold mask of music or effects; a note, a
; rest or the end of the track takes it out. A jump that depends on the pass is judged
; wrongly: both the count of passes and the pass to compare it with are looked up at
; the loop slot's number, not at the track and the next byte. That is right only for
; the first track outside its first loop, an original bug that can hold a note too long
; or cut it short.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
FindNextNote:
    mov.b a,!zTrackPos+x
    mov.b y,!zTrackPos+1+x
    movw !zPointer,ya
    mov.b a,!zLoopDepth+x
    mov.b !zPeekDepth,a
.next_event:
    mov y,#$00
.read_event:
    mov a,(!zPointer)+y
    cmp a,#$D2
    bcc .found
    incw !zPointer
    cmp a,#$F2
    beq .found
    cmp a,#$FA
    bne .not_jump
    ; the address at Y
.go_to:
    mov a,(!zPointer)+y
    push a
    inc y
    mov a,(!zPointer)+y
    mov y,a
    pop a
    addw ya,!zSongOffset
    movw !zPointer,ya
    bra .next_event
.not_jump:
    cmp a,#$F1
    bne .not_loop_end
    mov.b y,!zPeekDepth
    mov.w a,!vLoopsLeft+y
    beq .loop_again
    dec a
    bne .loop_again
    dec.b !zPeekDepth
    mov a,x
    asl a
    dec a
    cbne !zPeekDepth,.next_event
    clrc
    adc !zPeekDepth,#$04
    bra .next_event
.loop_again:
    mov a,y
    asl a
    mov y,a
    mov.w a,!vLoopStart+y
    mov.b !zPointer,a
    mov.w a,!vLoopStart+1+y
    mov.b !zPointer+1,a
    bra .next_event
.not_loop_end:
    cmp a,#$F9
    bne .not_jump_on_pass
    mov.b y,!zPeekDepth
    mov.w a,!vLoopPass+y
    inc a
    cmp a,(!zPointer)+y
    bne .other_pass
    inc y
    bra .go_to
.other_pass:
    mov y,#$03
    bra .step_over
.not_jump_on_pass:
    cmp a,#$FB
    bne .not_jump_if_armed
    mov.b a,!zVoiceBit
    and.b a,!zJumpArmed
    bne .go_to
    mov y,#$02
    bra .step_over
.not_jump_if_armed:
    setc
    sbc a,#$D2
    mov y,a
    mov.w a,TrackCommandLengths+y
    beq .next_event
    mov y,a
.step_over:
    incw !zPointer
    dbnz y,.step_over
    bra .read_event
.found:
    mov y,a
    mov.b a,!zVoiceBit
    cmp y,#$C3
    bcs .not_held
    cmp y,#$B4
    bcc .not_held
    cmp x,#$10
    bcs .effect_held
    tset !zMusicHold,a
    bra .done
.effect_held:
    tset !zEffectHold,a
    bra .done
.not_held:
    cmp x,#$10
    bcs .effect_not_held
    tclr !zMusicHold,a
    bra .done
.effect_not_held:
    tclr !zEffectHold,a
.done:
    ret

org !AT_SkipCommandF6

; @routine SPC:06B0 SkipCommandF6
; WHAT IT DOES: Sequence command $F6: nothing; its two parameters are read over.
; HOW: Reads the second; the first has been read already.
; WAITS: no.
; Entry: X the track. Exit: X kept.
SkipCommandF6:
    call ReadTrackByte

; @routine SPC:06B3 SkipCommandF5
; WHAT IT DOES: Sequence command $F5: nothing; its parameter has been read already.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: X kept.
SkipCommandF5:
    ret

org !AT_SkipCommandF7

; @routine SPC:0733 SkipCommandF7
; WHAT IT DOES: Sequence command $F7: nothing; its two parameters are read over.
; HOW: Reads the second, as SkipCommandF6 does.
; WAITS: no.
; Entry: X the track. Exit: X kept.
SkipCommandF7:
    call ReadTrackByte
    ret

org !AT_EndTrack

; @routine SPC:09BC EndTrack
; WHAT IT DOES: Sequence commands $F2, $FE and $FF: ends the track.
; HOW: Its voice leaves the voices of music or effects, and for an effect the voice is
; marked as playing none, so that the song's track is heard there again from its next
; note on. Noise, pitch modulation and echo are taken from it. Two pops drop the way
; back into StepTrack, which would read on.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice; the return address into StepTrack on the
; stack. Exit: to the caller of StepTrack; X kept. The C hands back true.
EndTrack:
    pop a
    pop a
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicVoices,a
    bra .switches
.effect:
    tclr !zEffectVoices,a
    mov a,x
    lsr a
    and a,#$07
    mov y,a
    mov a,#$FF
    mov.w !vVoiceEffect+y,a
.switches:
    call NoiseOff
    call PitchModOff
    jmp EchoOff
