; track_notes.asm: the sequence commands that change how a track's notes are
; played: octave, tuning, slides, instrument and envelope.

org !AT_SetSlide

; @routine SPC:0720 SetSlide
; WHAT IT DOES: Sequence command $D6: makes the next note slide to another pitch.
; HOW: Keeps the time, plus one, and the way in semitones; StepTrack starts the slide
; with the next note or tie. $FF gives 256 ticks.
; WAITS: no.
; Entry: X the track, A the ticks. Exit: X kept.
SetSlide:
    inc a
    mov.w !vSlideTime+x,a
    call ReadTrackByte
    mov.w !vSlideInterval+x,a
    ret

; @routine SPC:072B AddTranspose
; WHAT IT DOES: Sequence command $E8: moves a track's notes up or down from where they
; are transposed to now.
; HOW: Adds to vTranspose; falls into SetTranspose.
; WAITS: no.
; Entry: X the track, A the semitones, signed. Exit: X kept.
AddTranspose:
    clrc
    adc.w a,!vTranspose+x

; @routine SPC:072F SetTranspose
; WHAT IT DOES: Sequence command $E7: transposes a track.
; HOW: Added to every note from the next on.
; WAITS: no.
; Entry: X the track, A the semitones, signed. Exit: X kept.
SetTranspose:
    mov.w !vTranspose+x,a
    ret

org !AT_RaiseOctave

; @routine SPC:07C0 RaiseOctave
; WHAT IT DOES: Sequence command $E5: one octave up.
; HOW: Adds one and goes to SetOctave.
; WAITS: no.
; Entry: X the track. Exit: X kept.
RaiseOctave:
    mov.w a,!zOctave+x
    inc a
    bra SetOctave

; @routine SPC:07C6 LowerOctave
; WHAT IT DOES: Sequence command $E6: one octave down.
; HOW: Takes one off and falls into SetOctave.
; WAITS: no.
; Entry: X the track. Exit: X kept.
LowerOctave:
    mov.w a,!zOctave+x
    dec a

; @routine SPC:07CA SetOctave
; WHAT IT DOES: Sequence command $E4: sets a track's octave.
; HOW: Used from the next note on.
; WAITS: no.
; Entry: X the track, A the octave. Exit: X kept.
SetOctave:
    mov.w !zOctave+x,a
    ret

org !AT_SetInstrument

; @routine SPC:0866 SetInstrument
; WHAT IT DOES: Sequence command $EA: gives a track an instrument.
; HOW: Copies the instrument's pitch factor and envelope to the track. The DSP hears of
; it with the next note.
; WAITS: no.
; Entry: X the track, A the instrument. Exit: X kept.
SetInstrument:
    mov.b !zInstrument+x,a
    asl a
    mov y,a
    mov.w a,!InstrumentTuning+y
    mov.w !vTuning+x,a
    mov.w a,!InstrumentTuning+1+y
    mov.w !vTuning+1+x,a
    mov.w a,!InstrumentAdsr+y
    mov.w !vAdsr+x,a
    mov.w a,!InstrumentAdsr+1+y
    mov.w !vAdsr+1+x,a
    ret

; @routine SPC:0883 WriteInstrument
; WHAT IT DOES: Writes a track's instrument to its voice: sample and envelope.
; HOW: The sample's number is the instrument's; then WriteEnvelope.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
WriteInstrument:
    mov.b y,!zInstrument+x
    mov a,x
    xcn a
    lsr a
    or a,#!DSP_SAMPLE
    mov.b !DSP_ADDRESS,a
    mov.b !DSP_DATA,y
    bra WriteEnvelope

; @routine SPC:0890 SetAttack
; WHAT IT DOES: Sequence command $EB: sets how fast a track's notes rise.
; HOW: Four bits of the first envelope byte; falls into WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 15. Exit: X kept.
SetAttack:
    and a,#$0F
    mov.b !zParam,a
    mov.w a,!vAdsr+x
    and a,#$70
    or.b a,!zParam
    or a,#$80
    mov.w !vAdsr+x,a

; @routine SPC:08A0 WriteEnvelope
; WHAT IT DOES: Writes a track's envelope to its voice.
; HOW: Two DSP registers from vAdsr, unless an effect has the voice.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
WriteEnvelope:
    cmp x,#$10
    bcs .write
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    beq .write
    ret
.write:
    mov a,x
    xcn a
    lsr a
    or a,#!DSP_ENVELOPE
    mov y,a
    mov.w a,!vAdsr+x
    call WriteDsp
    inc y
    mov.w a,!vAdsr+1+x
    jmp WriteDsp

; @routine SPC:08BE SetDecay
; WHAT IT DOES: Sequence command $EC: sets how fast a track's notes fall to their
; sustain level.
; HOW: Three bits of the first envelope byte; then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 7. Exit: X kept.
SetDecay:
    and a,#$07
    xcn a
    mov.b !zParam,a
    mov.w a,!vAdsr+x
    and a,#$0F
    or.b a,!zParam
    or a,#$80
    mov.w !vAdsr+x,a
    bra WriteEnvelope

; @routine SPC:08D1 SetSustainLevel
; WHAT IT DOES: Sequence command $ED: sets the level a track's notes are held at.
; HOW: The upper three bits of the second envelope byte; then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the level, 0 to 7. Exit: X kept.
SetSustainLevel:
    and a,#$07
    xcn a
    asl a
    mov.b !zParam,a
    mov.w a,!vAdsr+1+x
    and a,#$1F
    or.b a,!zParam
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

; @routine SPC:08E3 SetSustainRate
; WHAT IT DOES: Sequence command $EE: sets how fast a held note dies away.
; HOW: The lower five bits of the second envelope byte; then WriteEnvelope.
; WAITS: no.
; Entry: X the track, A the rate, 0 to 31. Exit: X kept.
SetSustainRate:
    and a,#$1F
    mov.b !zParam,a
    mov.w a,!vAdsr+1+x
    and a,#$E0
    or.b a,!zParam
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

; @routine SPC:08F3 ResetEnvelope
; WHAT IT DOES: Sequence command $EF: gives a track its instrument's own envelope back.
; HOW: Copies it from InstrumentAdsr again; then WriteEnvelope.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
ResetEnvelope:
    mov.b a,!zInstrument+x
    asl a
    mov y,a
    mov.w a,!InstrumentAdsr+y
    mov.w !vAdsr+x,a
    mov.w a,!InstrumentAdsr+1+y
    mov.w !vAdsr+1+x,a
    bra WriteEnvelope

org !AT_SetDetune

; @routine SPC:09B0 SetDetune
; WHAT IT DOES: Sequence command $E9: puts a track a little out of tune.
; HOW: Added to the first byte of the instrument's pitch factor from the next note on:
; 1/256 of the semitone's pitch each.
; WAITS: no.
; Entry: X the track, A the amount. Exit: X kept.
SetDetune:
    mov.w !vDetune+x,a
    ret
