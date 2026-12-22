; song_levels.asm: the sequence commands that work on the whole song: its
; tempo and its volume.

org !AT_SetTempo

; @routine SPC:0620 SetTempo
; WHAT IT DOES: Sequence command $F3: sets the song's tempo at once.
; HOW: What the clock gains every timer tick; ends a tempo fade. An effect's track
; cannot set it.
; WAITS: no.
; Entry: X the track, A the tempo. Exit: X kept.
SetTempo:
    cmp x,#$10
    bcs .done
    mov.b !zTempo+1,a
    mov a,#$00
    mov.b !zTempo,a
.store_time:
    mov.b !zTempoFadeTime,a
.done:
    ret

; @routine SPC:062D FadeTempo
; WHAT IT DOES: Sequence command $F4: moves the song's tempo to a new one over some
; ticks.
; HOW: The way there over the ticks, in 1/256, is added every music tick by TickTracks.
; No ticks set it at once. An effect's track cannot fade the tempo, but the ticks are
; stored before that is looked at, so the command there sets the song's last tempo fade
; going again, an original bug.
; WAITS: no.
; Entry: X and zTrack the track, A the ticks. Exit: X kept.
FadeTempo:
    mov.b !zTempoFadeTime,a
    call ReadTrackByte
    cmp x,#$10
    bcs .done
    mov.b y,!zTempoFadeTime
    beq SetTempo
    setc
    sbc.b a,!zTempo+1
    beq SetTempo_store_time
    push p
    bcs .distance
    eor a,#$FF
    inc a
.distance:
    mov.b x,!zTempoFadeTime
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
    movw ya,!zTemp
    mov.b !zTempoStep,a
    mov.b !zTempoStep+1,y
.done:
    ret

; @routine SPC:0665 SetSongVolume
; WHAT IT DOES: Sequence command $F8: sets the volume of the whole song.
; HOW: Every music voice is scaled by it when its volume is next worked out, but for
; those that play the instrument SetFullVolumeInstrument names.
; WAITS: no.
; Entry: A the volume. Exit: X kept.
SetSongVolume:
    mov.b !zSongVolume,a
    ret

org !AT_SetFullVolumeInstrument

; @routine SPC:09B4 SetFullVolumeInstrument
; WHAT IT DOES: Sequence command $FD: names one instrument that keeps its full volume
; when the song turns itself down.
; HOW: UpdateVoice leaves zSongVolume out for it. An effect's track cannot set it.
; WAITS: no.
; Entry: X the track, A the instrument. Exit: X kept.
SetFullVolumeInstrument:
    cmp x,#$10
    bcs .done
    mov.w !vFullVolumeInstrument,a
.done:
    ret
