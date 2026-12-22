; pitch.asm: from a note to a DSP pitch.

org !AT_WorkOutPitch

; @routine SPC:04ED WorkOutPitch
; WHAT IT DOES: Works out the DSP pitch of a note as the track's instrument is tuned.
; HOW: The note divided by twelve gives octave and semitone. The semitone's pitch in
; NoteFrequencies is multiplied by the instrument's 16-bit fraction, whose first byte
; the track's detune is added to; below one half the semitone's pitch itself is added,
; so that the factor runs from a half to one and a half. The table stands for octave 4:
; the result is doubled or halved once for each octave from there. The test for a
; negative octave never holds, since a byte over twelve is 21 at most.
; WAITS: no.
; Entry: X and zTrack the track, A the note in semitones. Exit: zPitch the pitch; X
; kept.
WorkOutPitch:
    mov x,#$0C
    mov y,#$00
    div ya,x
    mov.b x,!zTrack
    mov.b !zWork2,a
    mov a,y
    asl a
    mov y,a
    mov.w a,NoteFrequencies+y
    mov.b !zSemitone,a
    mov.w a,NoteFrequencies+1+y
    mov.b !zSemitone+1,a
    mov y,a
    mov.w a,!vTuning+x
    clrc
    adc.w a,!vDetune+x
    push p
    push a
    mul ya
    movw !zPitch,ya
    mov.b y,!zSemitone
    pop a
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zPitch
    movw !zPitch,ya
    mov.w a,!vTuning+1+x
    beq .no_fine
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zPitch
    bra .whole
.no_fine:
    mov.b a,!zPitch
.whole:
    pop p
    bmi .to_octave
    addw ya,!zSemitone
    ; the table is octave 4
.to_octave:
    movw !zPitch,ya
    mov a,#$04
    mov.b y,!zWork2
    bmi .halve
    cmp.b a,!zWork2
    bcs .at_most_4
.double:
    asl.b !zPitch
    rol.b !zPitch+1
    inc a
    cbne !zWork2,.double
    bra .done
.halve:
    lsr.b !zPitch+1
    ror.b !zPitch
    dec a
.at_most_4:
    cbne !zWork2,.halve
.done:
    ret
