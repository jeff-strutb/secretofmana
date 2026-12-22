; track_levels.asm: the sequence commands that set or fade a track's volume
; and pan.

org !AT_SetTrackVolume

; @routine SPC:0668 SetTrackVolume
; WHAT IT DOES: Sequence command $D2: sets a track's volume at once.
; HOW: Ends a volume fade. The voice is not marked, so it is heard with the next note
; or whatever else changes the volume.
; WAITS: no.
; Entry: X the track, A the volume. Exit: X kept.
SetTrackVolume:
    mov.w !vVolume+1+x,a
    mov a,#$00
    mov.w !vVolume+x,a
.store_time:
    mov.w !vVolumeFadeTime+x,a
    ret

; @routine SPC:0674 FadeTrackVolume
; WHAT IT DOES: Sequence command $D3: moves a track's volume to a new one over some
; ticks.
; HOW: The way there over the ticks, in 1/256, is added every tick by StepTrackFades.
; No ticks set it at once.
; WAITS: no.
; Entry: X and zTrack the track, A the ticks. Exit: X kept.
FadeTrackVolume:
    mov.b !zTemp,a
    mov.w !vVolumeFadeTime+x,a
    call ReadTrackByte
    mov.b y,!zTemp
    beq SetTrackVolume
    setc
    sbc.w a,!vVolume+1+x
    beq SetTrackVolume_store_time
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zTemp
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
    mov.b x,!zTrack
    pop p
    bcs .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.store_step:
    mov.b a,!zTemp
    mov.w !vVolumeStep+x,a
    mov.b a,!zTemp+1
    mov.w !vVolumeStep+1+x,a
    ret

org !AT_SetTrackPan

; @routine SPC:06B4 SetTrackPan
; WHAT IT DOES: Sequence command $D4: sets a track's pan at once; an effect's is moved
; from where the S-CPU put it.
; HOW: 0 is left, $80 the middle, $FF right. For an effect the value's distance from
; the middle is added to the pan, up to $FF. To the left the distance is turned round
; once too often before it is added: only a sum past $FF is kept, and anything else
; becomes 0, so that most values to the left put the effect hard left, an original bug.
; WAITS: no.
; Entry: X the track, A the pan. Exit: X kept.
SetTrackPan:
    cmp x,#$10
    bcs .effect
.at_once:
    mov.w !vPan+1+x,a
    mov a,#$00
    mov.w !vPan+x,a
.store_time:
    mov.w !vPanFadeTime+x,a
    ret
    ; an effect's pan is moved
.effect:
    mov y,a
    push p
    eor a,#$80
    pop p
    bpl .to_the_left
    clrc
    adc.w a,!vPan+1+x
    bcc .store
    mov a,#$FF
    bra .store
.to_the_left:
    eor a,#$FF
    inc a
    clrc
    adc.w a,!vPan+1+x
    bcs .store
    mov a,#$00
.store:
    mov.w !vPan+1+x,a
    ret

; @routine SPC:06E4 FadeTrackPan
; WHAT IT DOES: Sequence command $D5: moves a track's pan to a new place over some
; ticks.
; HOW: As FadeTrackVolume does. No ticks set it at once, for an effect as well as for
; the song.
; WAITS: no.
; Entry: X and zTrack the track, A the ticks. Exit: X kept.
FadeTrackPan:
    mov.b !zTemp,a
    mov.w !vPanFadeTime+x,a
    call ReadTrackByte
    mov.b y,!zTemp
    beq SetTrackPan_at_once
    setc
    sbc.w a,!vPan+1+x
    beq SetTrackPan_store_time
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zTemp
    mov y,#$00
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
    mov.b x,!zTrack
    pop p
    bcs .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.store_step:
    mov.b a,!zTemp
    mov.w !vPanStep+x,a
    mov.b a,!zTemp+1
    mov.w !vPanStep+1+x,a
    ret
