; track_switches.asm: the sequence commands that switch something on or off for
; a track's voice: echo, noise, pitch modulation.
;
; Music and effects each have a mask. What the DSP gets is the music's, less
; the voices effects have taken, and the effects'.

org !AT_EchoOn

; @routine SPC:07CE EchoOn
; WHAT IT DOES: Sequence command $E2: gives a track echo.
; HOW: Its voice goes into its mask; falls into UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOn:
    cmp x,#$10
    bcs .effect
    or !zMusicEcho,!zVoiceBit
    bra UpdateEcho
.effect:
    or !zEffectEcho,!zVoiceBit

; @routine SPC:07DA UpdateEcho
; WHAT IT DOES: Works out which voices have echo.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zEchoOn.
UpdateEcho:
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicEcho
    or.b a,!zEffectEcho
    mov.b !zEchoOn,a
    ret

; @routine SPC:07E5 EchoOff
; WHAT IT DOES: Sequence command $E3: takes a track's echo away.
; HOW: Its voice leaves its mask; then UpdateEcho.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
EchoOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicEcho,a
    bra UpdateEcho
.effect:
    tclr !zEffectEcho,a
    bra UpdateEcho

; @routine SPC:07F5 NoiseOn
; WHAT IT DOES: Sequence command $DE: makes a track play noise instead of its sample.
; HOW: Its voice goes into its mask. An effect also takes the DSP's one noise frequency
; for itself. Falls into UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOn:
    cmp x,#$10
    bcs .effect
    or !zMusicNoise,!zVoiceBit
    bra UpdateNoise
.effect:
    or !zEffectNoise,!zVoiceBit
    set1 !zFlags.4

; @routine SPC:0803 UpdateNoise
; WHAT IT DOES: Works out which voices play noise, and how high it is.
; HOW: The effects' frequency goes into zDspFlags while an effect plays noise, else the
; song's. The voices are the music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zDspFlags, zNoiseOn.
UpdateNoise:
    mov.b a,!zDspFlags
    and a,#$E0
    bbs !zFlags.4,.effect_frequency
    or.b a,!zMusicNoiseClock
    bra .store_flags
.effect_frequency:
    or.b a,!zEffectNoiseClock
.store_flags:
    mov.b !zDspFlags,a
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicNoise
    or.b a,!zEffectNoise
    mov.b !zNoiseOn,a
    ret

; @routine SPC:081D NoiseOff
; WHAT IT DOES: Sequence command $DF: gives a track its sample back.
; HOW: Its voice leaves its mask. When it was the only effect voice with noise the
; song's noise frequency comes back. Then UpdateNoise.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
NoiseOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicNoise,a
    bra UpdateNoise
.effect:
    tclr !zEffectNoise,a
    bne UpdateNoise
    clr1 !zFlags.4
    bra UpdateNoise

; @routine SPC:0831 SetNoiseFrequency
; WHAT IT DOES: Sequence command $DD: sets how high the noise is.
; HOW: Music and effects each keep their own; then UpdateNoise.
; WAITS: no.
; Entry: X the track, A the frequency, 0 to 31. Exit: X kept.
SetNoiseFrequency:
    and a,#$1F
    cmp x,#$10
    bcs .effect
    mov.b !zMusicNoiseClock,a
    bra UpdateNoise
.effect:
    mov.b !zEffectNoiseClock,a
    bra UpdateNoise

; @routine SPC:083F PitchModOn
; WHAT IT DOES: Sequence command $E0: bends a track's pitch with the output of the voice
; before it.
; HOW: Its voice goes into its mask; falls into UpdatePitchMod.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOn:
    cmp x,#$10
    bcs .effect
    or !zMusicPitchMod,!zVoiceBit
    bra UpdatePitchMod
.effect:
    or !zEffectPitchMod,!zVoiceBit

; @routine SPC:084B UpdatePitchMod
; WHAT IT DOES: Works out which voices have pitch modulation.
; HOW: The music's on its own voices, and the effects'.
; WAITS: no.
; Entry: nothing. Exit: X kept, zPitchModOn.
UpdatePitchMod:
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicPitchMod
    or.b a,!zEffectPitchMod
    mov.b !zPitchModOn,a
    ret

; @routine SPC:0856 PitchModOff
; WHAT IT DOES: Sequence command $E1: ends a track's pitch modulation.
; HOW: Its voice leaves its mask; then UpdatePitchMod.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
PitchModOff:
    mov.b a,!zVoiceBit
    cmp x,#$10
    bcs .effect
    tclr !zMusicPitchMod,a
    bra UpdatePitchMod
.effect:
    tclr !zEffectPitchMod,a
    bra UpdatePitchMod
