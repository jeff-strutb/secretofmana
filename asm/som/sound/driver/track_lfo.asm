; track_lfo.asm: the sequence commands for vibrato, tremolo and the pan loop.
;
; Vibrato and tremolo jump between the note and one or two levels beside
; it. Their depth byte holds the depth in bits 0 to 5 and the shape in bits
; 6 and 7: $00 and $80 to below the note (or quieter) and back, $40 to above
; (or louder) and back, $C0 to above and below in turn. The pan loop is
; a slope that turns round.

org !AT_SetVibrato

; @routine SPC:0737 SetVibrato
; WHAT IT DOES: Sequence command $D7: gives a track a vibrato.
; HOW: Delay, rate plus one and depth are kept; the first turn comes with the next tick
; once the delay is over, and the note after starts it afresh. Falls into StopVibrato
; to store the depth.
; WAITS: no.
; Entry: X the track, A the delay. Exit: X kept.
SetVibrato:
    mov.w !vVibratoDelay+x,a
    call ReadTrackByte
    inc a
    mov.w !vVibratoRate+x,a
    mov a,#$01
    mov.w !vVibratoTimer+x,a
    call ReadTrackByte

; @routine SPC:0749 StopVibrato
; WHAT IT DOES: Sequence command $D8: ends a track's vibrato.
; HOW: The depth becomes A, which is 0 for a command without parameters. What the
; vibrato adds to the pitch at that moment stays until the next note.
; WAITS: no.
; Entry: X the track, A the depth. Exit: X kept.
StopVibrato:
    mov.w !vVibratoDepth+x,a
    ret

; @routine SPC:074D SetTremolo
; WHAT IT DOES: Sequence command $D9: gives a track a tremolo.
; HOW: As SetVibrato does; falls into StopTremolo to store the depth.
; WAITS: no.
; Entry: X the track, A the delay. Exit: X kept.
SetTremolo:
    mov.w !vTremoloDelay+x,a
    call ReadTrackByte
    inc a
    mov.w !vTremoloRate+x,a
    mov a,#$01
    mov.w !vTremoloTimer+x,a
    call ReadTrackByte

; @routine SPC:075F StopTremolo
; WHAT IT DOES: Sequence command $DA: ends a track's tremolo.
; HOW: The depth becomes A, which is 0 for a command without parameters. What the
; tremolo does to the volume at that moment stays until the next note.
; WAITS: no.
; Entry: X the track, A the depth. Exit: X kept.
StopTremolo:
    mov.w !vTremoloDepth+x,a
    ret

; @routine SPC:0763 SetPanLoop
; WHAT IT DOES: Sequence command $DB: makes a track wander from side to side.
; HOW: Ticks for one way, plus one, and a depth whose bit 7 makes it start to the left.
; The step is the depth over the ticks in 1/256, and the depth itself in 1/256 from 128
; ticks up; at least 1. The first way is half as long, so that the loop swings evenly
; about the track's pan. The level starts at 0.
; WAITS: no.
; Entry: X and zTrack the track, A the ticks. Exit: X kept.
SetPanLoop:
    clrc
    inc a
    mov.w !vPanLoopRate+x,a
    bne .halve_time
    setc
.halve_time:
    ror a
    bne .store_timer
    inc a
.store_timer:
    mov.w !vPanLoopTimer+x,a
    mov y,a
    call ReadTrackByte
    asl a
    mov.b a,!zParam
    and a,#$7F
    bcc .store_depth
    eor a,#$7F
.store_depth:
    mov.b !zTemp,a
    mov a,y
    bpl .divide
    mov !zTemp+1,#$00
    bra .direction
.divide:
    mov x,a
    mov y,#$00
    mov.b a,!zTemp
    div ya,x
    mov.b !zTemp+1,a
    mov a,#$00
    div ya,x
    mov.b !zTemp,a
    movw ya,!zTemp
    bne .direction
    inc.b !zTemp
.direction:
    bcc .store_step
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
.store_step:
    mov.b x,!zTrack
    mov.b a,!zTemp
    mov.w !vPanLoopStep+x,a
    mov.b a,!zTemp+1
    mov.w !vPanLoopStep+1+x,a
    mov.b a,!zParam

; @routine SPC:07B4 StopPanLoop
; WHAT IT DOES: Sequence command $DC: ends a track's pan loop.
; HOW: The depth becomes A, which is 0 for a command without parameters, and the level
; goes back to the middle. SetPanLoop falls in here to store its depth.
; WAITS: no.
; Entry: X the track, A the depth. Exit: X kept.
StopPanLoop:
    mov.w !vPanLoopDepth+x,a
    mov a,#$00
    mov.w !vPanLoopLevel+x,a
    mov.w !vPanLoopLevel+1+x,a
    ret
