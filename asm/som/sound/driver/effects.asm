; effects.asm: starting the game's effects and the driver's own system sounds.
;
; An effect takes one voice, or two side by side, from the top down where
; none is taken by another. vVoiceEffect says which effect a voice plays, so
; that one asked for again finds its own voices.

org !AT_PlayEffect

; @routine SPC:0E10 PlayEffect
; WHAT IT DOES: Command 2: plays one of the game's effects.
; HOW: EffectTracks gives the effect's two addresses. With one of them, its high byte
; not 0, the effect plays on one voice. With two it needs two voices side by side, the
; second sequence on the upper: the pair that ends at the voice it is found playing on,
; else the uppermost free pair; without one it is not played. The voices leave whatever
; they did, their volume and pan are set, and the first event comes after two ticks,
; when the key off has been heard. An effect of two voices found on voice 7 is looked
; for from voice 6 down, so the bit of the voice is shifted out on the way round: it
; starts again with no voice keyed off or marked as taken, an original bug by which a
; voice of the pair that had ended already stays silent.
; WAITS: no.
; Entry: zParam1 the effect; zParam2 its pan fade's time in the upper half and whether
; to start it again if it plays already in the lower; zParam3 the pan it starts at and
; the pan it goes to, a half each. Exit: nothing kept.
PlayEffect:
    mov !zPointer,!zParam1
    mov !zPointer+1,#$00
    asl.b !zPointer
    rol.b !zPointer+1
    asl.b !zPointer
    rol.b !zPointer+1
    mov a,#$00
    mov y,#!EffectTracks>>8
    addw ya,!zPointer
    movw !zPointer,ya
    mov x,#$00
    mov y,#$01
    mov a,(!zPointer)+y
    bne .has_first
    mov y,#$03
    mov a,(!zPointer)+y
    beq .done
    dec y
    bra .one_voice
.has_first:
    mov y,#$03
    mov a,(!zPointer)+y
    bne .two_voices
    mov y,#$00
.one_voice:
    mov a,(!zPointer)+y
    mov.b !zSoundStart,a
    inc y
    mov a,(!zPointer)+y
    mov.b !zSoundStart+1,a
    jmp PlayOnOneVoice
.done:
    ret
.two_voices:
    mov !zVoiceBit,#$40
    mov x,#$1C
    call FindPlayingEffect
    mov a,y
    beq .search
    cmp x,#$10
    beq .found
    lsr.b !zVoiceBit
    dec x
    dec x
    bra .found
    ; none plays it: the uppermost free pair
.search:
    cmp !zEffectVoices,#$FE
    bcc .search_from_top
    ret
.search_from_top:
    mov !zVoiceBit,#$40
    mov x,#$1C
.next_pair:
    mov.b a,!zVoiceBit
    and.b a,!zEffectVoices
    bne .taken
    mov.b a,!zVoiceBit
    asl a
    and.b a,!zEffectVoices
    beq .found
.taken:
    dec x
    dec x
    lsr.b !zVoiceBit
    bne .next_pair
    ret
.found:
    mov.b a,!zVoiceBit
    asl.b !zVoiceBit
    or.b a,!zVoiceBit
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    tclr !zEffectEcho,a
    tclr !zEffectPitchMod,a
    tclr !zEffectNoise,a
    tclr !zEffectHold,a
    tset !zEffectVoices,a
    inc x
    inc x
    mov a,x
    lsr a
    and a,#$07
    mov y,a
    mov.b a,!zParam1
    mov.w !vVoiceEffect+y,a
    mov.w !vVoiceEffect-1+y,a
    push x
    call PrepareEffectPan
    pop x
    mov y,#$03
    ; the pair's upper voice first
.next_track:
    mov a,(!zPointer)+y
    mov.b !zTrackPos+1+x,a
    dec y
    mov a,(!zPointer)+y
    mov.b !zTrackPos+x,a
    call ResetTrack
    inc.b !zTrackWait+x
    mov a,#$64
    mov.w !vVolume+1+x,a
    mov.b a,!zParam3
    mov.w !vPan+1+x,a
    mov.b a,!zParam2
    mov.w !vPanFadeTime+x,a
    mov.b a,!zCommand
    mov.w !vPanStep+x,a
    mov.b a,!zParam1
    mov.w !vPanStep+1+x,a
    push y
    mov a,#$04
    call SetInstrument
    pop y
    dec x
    dec x
    lsr.b !zVoiceBit
    dec y
    bpl .next_track
    ret

; @routine SPC:0EF6 PlaySystemSound
; WHAT IT DOES: Commands $10 to $1F: plays one of the sounds the driver brings with it.
; HOW: SystemSounds gives its sequence; only the first three are there. It is played as
; effect $FE, always started again and in the middle, so that one system sound takes the
; voice of the one before. Falls into PlayOnOneVoice.
; WAITS: no.
; Entry: X the command. Exit: nothing kept.
PlaySystemSound:
    mov a,x
    and a,#$0F
    asl a
    mov y,a
    mov.w a,SystemSounds+1+y
    bne .start
    ret
.start:
    mov.b !zSoundStart+1,a
    mov.w a,SystemSounds+y
    mov.b !zSoundStart,a
    mov !zParam1,#$FE
    mov !zParam2,#$0F
    mov !zParam3,#$80

; @routine SPC:0F11 PlayOnOneVoice
; WHAT IT DOES: Plays an effect that needs one voice.
; HOW: Takes the voice it is playing on already, else the uppermost that no effect has;
; if all are taken it is not played. The rest is as for two voices.
; WAITS: no.
; Entry: zSoundStart the sequence, zParam1 to zParam3 as for PlayEffect. Exit: nothing
; kept.
PlayOnOneVoice:
    mov !zVoiceBit,#$80
    mov x,#$1E
    call FindPlayingEffect
    mov a,y
    bne .found
    cmp !zEffectVoices,#$FF
    beq .done
    mov !zVoiceBit,#$80
    mov x,#$1E
.next_voice:
    mov.b a,!zVoiceBit
    and.b a,!zEffectVoices
    beq .found
    dec x
    dec x
    lsr.b !zVoiceBit
    bra .next_voice
.found:
    mov.b a,!zVoiceBit
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zVolumeChanged,a
    tclr !zPitchChanged,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    tclr !zEffectEcho,a
    tclr !zEffectPitchMod,a
    tclr !zEffectNoise,a
    tclr !zEffectHold,a
    tset !zEffectVoices,a
    mov a,x
    lsr a
    and a,#$07
    mov y,a
    mov.b a,!zParam1
    mov.w !vVoiceEffect+y,a
    push x
    call PrepareEffectPan
    pop x
    movw ya,!zSoundStart
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
    call ResetTrack
    inc.b !zTrackWait+x
    mov a,#$04
    call SetInstrument
    mov a,#$64
    mov.w !vVolume+1+x,a
    mov.b a,!zParam3
    mov.w !vPan+1+x,a
    mov.b a,!zParam2
    mov.w !vPanFadeTime+x,a
    mov.b a,!zCommand
    mov.w !vPanStep+x,a
    mov.b a,!zParam1
    mov.w !vPanStep+1+x,a
.done:
    ret

; @routine SPC:0F91 PrepareEffectPan
; WHAT IT DOES: Makes an effect's pan and its fade out of the command's bytes.
; HOW: The third byte's upper half is the pan it starts at and its lower half the one it
; goes to, in sixteenths; 0 stands for the middle. The second byte's upper half is the
; time, in sixteens of ticks. The way over the time is the step, in 1/256.
; WAITS: no.
; Entry: zParam2, zParam3. Exit: zParam3 the pan to start at, zParam2 the ticks, and,
; if there are any, zCommand and zParam1 the step.
PrepareEffectPan:
    mov.b a,!zParam3
    xcn a
    and a,#$F0
    bne .target
    mov a,#$80
.target:
    mov.b !zParam1,a
    and !zParam3,#$F0
    bne .time
    set1 !zParam3.7
.time:
    and !zParam2,#$F0
    mov.b a,!zParam3
    setc
    sbc.b a,!zParam1
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zParam2
    bne .divide
    pop a
    bra .done
.divide:
    mov y,#$00
    div ya,x
    mov.b !zParam1,a
    mov a,#$00
    div ya,x
    mov.b !zCommand,a
    pop p
    bcc .done
    eor !zCommand,#$FF
    eor !zParam1,#$FF
    incw !zCommand
.done:
    ret

; @routine SPC:0FCE FindPlayingEffect
; WHAT IT DOES: Looks whether an effect that is asked for is playing already.
; HOW: Looks through vVoiceEffect from the top. If it plays and the command does not ask
; for a new start, two pops drop the return address and the command is over. Else X and
; zVoiceBit are counted down together from where the caller starts to the voice found.
; WAITS: no.
; Entry: X the last track the caller may use, zVoiceBit its voice, zParam1 the effect,
; zParam2. Exit: Y 0 if it does not play, else its voice's number plus one, X its track
; and zVoiceBit its voice. The C hands back Y, or EFFECT_LEFT_ALONE when the original
; returns to its caller's caller.
FindPlayingEffect:
    mov y,#$08
    mov.b a,!zParam1
.next_voice:
    cmp.w a,!vVoiceEffect-1+y
    beq .plays
    dbnz y,.next_voice
    bra .done
.plays:
    mov.b a,!zParam2
    and a,#$0F
    beq .leave_it
    mov.b !zTemp,y
    dec.b !zTemp
    asl.b !zTemp
    set1 !zTemp.4
    mov a,x
    bra .compare
.next_track:
    lsr.b !zVoiceBit
    dec a
    dec a
.compare:
    cbne !zTemp,.next_track
    mov x,a
    bra .done
.leave_it:
    pop a
    pop a
.done:
    ret
