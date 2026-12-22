; sound_fades.asm: what the S-CPU sets for all music from outside: its volume,
; tempo ratio and pitch ratio, each at once or as a fade.
;
; A command's first parameter holds the target in its lower half and the
; time in its upper: 16 to 240 steps of seven timer ticks, 0 for at once.

org !AT_FadeMusicAndReport

; @routine SPC:100F FadeMusicAndReport
; WHAT IT DOES: Command $83: sets or fades the music's volume, and lets the S-CPU follow
; the fade in port 1.
; HOW: Sets the flag MainLoop looks at; falls into SetMusicVolume.
; WAITS: no.
; Entry: zParam1. Exit: nothing kept.
FadeMusicAndReport:
    set1 !zFlags.5

; @routine SPC:1011 SetMusicVolume
; WHAT IT DOES: Command $80: sets the music's volume, or starts a fade to it.
; HOW: The target is 0 to 15 times 17. The time is answered in port 1 as well. A fade
; that is there already is set at once. StepSoundFades does the rest.
; WAITS: no.
; Entry: zParam1 the target and the time. Exit: nothing kept.
SetMusicVolume:
    mov.b a,!zParam1
    and !zParam1,#$F0
    and a,#$0F
    mov y,#$11
    mul ya
    mov.b !zParam2,a
    mov !PORT1,!zParam1
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zMusicVolumeFadeTime,a
    bne .fade
    mov.b !zMusicVolume+1,y
    mov.b !zMusicVolume,a
    mov.b !zMusicVolumeStep+1,a
    mov.b !zMusicVolumeStep,a
    or !zVolumeChanged,!zMusicVoices
    bra .done
.fade:
    mov a,y
    setc
    sbc.b a,!zMusicVolume+1
    beq .set
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zParam1
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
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
    movw ya,!zTemp
    movw !zMusicVolumeStep,ya
    mov !zMusicVolume,#$00
.done:
    ret

; @routine SPC:1066 SetTempoScale
; WHAT IT DOES: Command $86: plays the music faster or slower than it was written, at
; once or over some time.
; HOW: 1 to 7 are faster, the last nearly twice as fast; 9 to 15 slower, from half the
; tempo up; 0 and 8 the tempo as written. The effects' clock is not touched.
; WAITS: no.
; Entry: zParam1 the ratio and the time. Exit: nothing kept.
SetTempoScale:
    mov.b a,!zParam1
    and a,#$07
    beq .middle
    bbc !zParam1.3,.times
    dec a
.times:
    mov y,#$12
    mul ya
    bbs !zParam1.3,.store_target
.middle:
    eor a,#$80
.store_target:
    mov.b !zParam2,a
    and !zParam1,#$F0
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zTempoScaleFadeTime,a
    bne .fade
    mov.b !zTempoScale+1,y
    mov.b !zTempoScale,a
    mov.b !zTempoScaleStep+1,a
    mov.b !zTempoScaleStep,a
    bra .done
.fade:
    mov a,y
    setc
    sbc.b a,!zTempoScale+1
    beq .set
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zParam1
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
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
    movw ya,!zTemp
    movw !zTempoScaleStep,ya
    mov !zTempoScale,#$00
.done:
    ret

; @routine SPC:10C0 SetPitchScale
; WHAT IT DOES: Command $89: plays the music higher or lower than it was written, at
; once or over some time.
; HOW: The ratio is SetTempoScale's: up to nearly an octave higher, or down to an octave
; lower. The command's own byte is raised by one first, which nothing reads.
; WAITS: no.
; Entry: zParam1 the ratio and the time. Exit: nothing kept.
SetPitchScale:
    inc.b !zCommand
    mov.b a,!zParam1
    and a,#$07
    beq .middle
    bbc !zParam1.3,.times
    dec a
.times:
    mov y,#$12
    mul ya
    bbs !zParam1.3,.store_target
.middle:
    eor a,#$80
.store_target:
    mov.b !zParam2,a
    and !zParam1,#$F0
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zPitchScaleFadeTime,a
    bne .fade
    mov.b !zPitchScale+1,y
    mov.b !zPitchScale,a
    mov.b !zPitchScaleStep+1,a
    mov.b !zPitchScaleStep,a
    or !zPitchChanged,!zMusicVoices
    bra .done
.fade:
    mov a,y
    setc
    sbc.b a,!zPitchScale+1
    beq .set
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zParam1
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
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
    movw ya,!zTemp
    movw !zPitchScaleStep,ya
    mov !zPitchScale,#$00
.done:
    ret

org !AT_StepSoundFades

; @routine SPC:13E5 StepSoundFades
; WHAT IT DOES: One step of the fades the S-CPU has started: music volume, tempo ratio,
; pitch ratio.
; HOW: A fade adds its step while it has steps left. A new volume or pitch marks all of
; the music's voices.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StepSoundFades:
    mov.b a,!zMusicVolumeFadeTime
    beq .tempo_scale
    dec.b !zMusicVolumeFadeTime
    movw ya,!zMusicVolumeStep
    addw ya,!zMusicVolume
    cmp.b y,!zMusicVolume+1
    movw !zMusicVolume,ya
    beq .tempo_scale
    or !zVolumeChanged,!zMusicVoices
.tempo_scale:
    mov.b a,!zTempoScaleFadeTime
    beq .pitch_scale
    dec.b !zTempoScaleFadeTime
    movw ya,!zTempoScaleStep
    addw ya,!zTempoScale
    movw !zTempoScale,ya
.pitch_scale:
    mov.b a,!zPitchScaleFadeTime
    beq .done
    dec.b !zPitchScaleFadeTime
    movw ya,!zPitchScaleStep
    addw ya,!zPitchScale
    cmp.b y,!zPitchScale+1
    movw !zPitchScale,ya
    beq .done
    or !zPitchChanged,!zMusicVoices
.done:
    ret
