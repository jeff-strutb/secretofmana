; track_jumps.asm: loops and jumps in a track.
;
; A track has four loop slots and uses them in a ring; its depth is the
; number of the slot in use among those of all tracks. The addresses in the
; commands are those the song was written for; zSongOffset moves them to
; where it lies. Effects can loop, but the jumps are for the song alone: on
; an effect's track they are read over.

org !AT_JumpTrack

; @routine SPC:0905 JumpTrack
; WHAT IT DOES: Sequence command $FA: goes on somewhere else in the song.
; HOW: The address plus zSongOffset becomes the track's position.
; WAITS: no.
; Entry: X the track, A the address's low byte. Exit: X kept.
JumpTrack:
    mov y,a
    call ReadTrackByte
    cmp x,#$10
    bcs .done
    mov a,y
    mov.b y,!zParam
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
.done:
    ret

; @routine SPC:0917 JumpOnPass
; WHAT IT DOES: Sequence command $F9: jumps, but only the given time it is come by, so
; that a repeat can end differently.
; HOW: Counts the pass, one count for the whole track, and jumps when it is the one
; named. ClearPass sets the count back.
; WAITS: no.
; Entry: X the track, A the pass. Exit: X kept.
JumpOnPass:
    mov.b !zTemp+2,a
    call ReadTrackByte
    mov.b !zTemp,a
    call ReadTrackByte
    mov.b !zTemp+1,a
    cmp x,#$10
    bcs .done
    mov.w a,!vLoopPass+x
    inc a
    mov.w !vLoopPass+x,a
    cbne !zTemp+2,.done
    movw ya,!zTemp
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
.done:
    ret

; @routine SPC:093A ClearPass
; WHAT IT DOES: Sequence command $FC: starts counting passes for JumpOnPass afresh.
; HOW: Clears the track's count. Nothing else does, a new song neither, so a sequence
; has to give this command before the first jump that counts.
; WAITS: no.
; Entry: X the track. Exit: X kept.
ClearPass:
    cmp x,#$10
    bcs .done
    mov a,#$00
    mov.w !vLoopPass+x,a
.done:
    ret

; @routine SPC:0944 StartLoop
; WHAT IT DOES: Sequence command $F0: starts a part that is played once more than its
; parameter says, or for ever with 0.
; HOW: Takes the next of the track's four slots, going round, and keeps the passes and
; the place there.
; WAITS: no.
; Entry: X the track, zParam how often to go back. Exit: X kept.
StartLoop:
    inc.b !zLoopDepth+x
    mov a,x
    asl a
    clrc
    adc a,#$04
    cbne !zLoopDepth+x,.slot_known
    setc
    sbc a,#$04
    mov.b !zLoopDepth+x,a
.slot_known:
    mov.b y,!zLoopDepth+x
    mov.b a,!zParam
    beq .store_count
    inc a
.store_count:
    mov.w !vLoopsLeft+y,a
    mov a,y
    asl a
    mov y,a
    mov.b a,!zTrackPos+x
    mov.w !vLoopStart+y,a
    mov.b a,!zTrackPos+1+x
    mov.w !vLoopStart+1+y,a
    ret

; @routine SPC:096B EndLoop
; WHAT IT DOES: Sequence command $F1: goes back to the start of the loop, or on when it
; has been played often enough.
; HOW: Counts the slot's passes down unless they are 0, for ever. After the last the
; track goes back to the slot before, round the ring of four.
; WAITS: no.
; Entry: X the track. Exit: X kept.
EndLoop:
    mov.b y,!zLoopDepth+x
    mov.w a,!vLoopsLeft+y
    beq .go_back
    dec a
    bne .count
    mov a,x
    asl a
    dec a
    dec.b !zLoopDepth+x
    cbne !zLoopDepth+x,.done
    clrc
    adc a,#$04
    mov.b !zLoopDepth+x,a
    bra .done
.count:
    mov.w !vLoopsLeft+y,a
.go_back:
    mov a,y
    asl a
    mov y,a
    mov.w a,!vLoopStart+y
    mov.b !zTrackPos+x,a
    mov.w a,!vLoopStart+1+y
    mov.b !zTrackPos+1+x,a
.done:
    ret

; @routine SPC:0995 JumpIfArmed
; WHAT IT DOES: Sequence command $FB: jumps if the S-CPU has asked for it, so that the
; game can lead a song into another part.
; HOW: ArmSongJump sets a bit for every music voice; the track that comes by takes its
; own and jumps.
; WAITS: no.
; Entry: X the track, A the address's low byte. Exit: X kept.
JumpIfArmed:
    mov y,a
    call ReadTrackByte
    cmp x,#$10
    bcs .done
    mov.b a,!zVoiceBit
    and.b a,!zJumpArmed
    beq .done
    tclr !zJumpArmed,a
    mov a,y
    mov.b y,!zParam
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
.done:
    ret
