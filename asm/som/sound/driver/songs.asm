; songs.asm: starting a song.

org !AT_PlaySong

; @routine SPC:0CF1 PlaySong
; WHAT IT DOES: Command 1: stops everything, takes a new song from the S-CPU and starts
; it.
; HOW: Every voice is keyed off, and 8 ms are given to that. Then the S-CPU sends, a
; word at a time, the echo's delay and volume, and its feedback and filter; the new
; echo buffer is begun with them, and is finished once ReceiveTransfer has taken the
; song, its samples and its tables. All that the sounds before left is cleared: voices,
; masks, ratios, the song's own volume. Muted voices stay so only while levels are
; reported. If the last kind of the transfer has bit 3 set that is all: after a reset
; the S-CPU breaks a transfer off with such a kind. Else the header's eight track
; addresses are moved to where the song lies and the tracks set up; an address equal to
; the header's last word stands for no track. The command's third byte sets the music's
; volume, its upper half to start with and its lower half to fade to over the time in
; the upper half of the second, both as SetMusicVolume has them. The command's first
; byte, the song's number, is not used. The stack starts over, and the loop is entered
; from its top.
; WAITS: for timer 0, for the S-CPU at every step, and for the echo buffer.
; Entry: zCommand to zParam3 the command. Exit: to MainLoop.
PlaySong:
    mov a,#$FF
    mov y,#!DSP_KEY_OFF
    call WriteDsp
    mov !CONTROL,#$00
    mov !TIMER0,#$40
    mov !CONTROL,#$01
    mov.b a,!COUNTER0
    ; the key off has to reach the DSP
.wait_tick:
    mov.b a,!COUNTER0
    beq .wait_tick
    mov !CONTROL,#$00
    mov !TIMER0,#$24
    mov !CONTROL,#$01
    mov.b x,!PORT0
    mov.b a,!PORT2
    and a,#$0F
    mov.b !zEchoDelay,a
    mov.b a,!PORT3
    mov.b !zEchoVolume,a
    mov.b !PORT0,x
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    movw ya,!PORT2
    mov.b !zEchoFeedback,a
    mov.b !zEchoFilter,y
    mov.b !PORT0,x
.wait_filter:
    cmp.b x,!PORT0
    beq .wait_filter
    call BeginEchoDelay
    call ReceiveTransfer
    mov a,#$00
    mov y,a
    movw !zMusicVoices,ya
    movw !zMusicEcho,ya
    movw !zMusicNoise,ya
    movw !zMusicPitchMod,ya
    mov.b !zEchoOn,a
    mov.b !zNoiseOn,a
    mov.b !zPitchModOn,a
    clr1 !zFlags.1
    movw !zKeyOn,ya
    mov.b !zTempoScale+1,a
    set1 !zTempoScale+1.7
    mov.b !zTempoScaleFadeTime,a
    mov.b !zPitchScale+1,a
    set1 !zPitchScale+1.7
    mov.b !zPitchScaleFadeTime,a
    movw !zVolumeChanged,ya
    movw !zMusicHold,ya
    mov.b !zJumpArmed,a
    movw !zPausedMusic,ya
    mov !zTempo+1,#$01
    mov !zMusicClock,#$FF
    mov !zSongVolume,#$FF
    bbs !zFlags.7,.echo
    mov.b !zMutedVoices,a
.echo:
    call FinishEchoDelay
    bbc !zParam.3,.start
    jmp .done
.start:
    mov x,#$10
    ; the header's eight track addresses
.copy_track:
    mov.w a,!SongTracks-1+x
    mov.b !zTrackPos-1+x,a
    dec x
    bne .copy_track
    mov.w a,!SongHeader
    mov.b !zSongOffset,a
    mov.w a,!SongHeader+1
    mov.b !zSongOffset+1,a
    mov a,#!SongData&255
    mov y,#!SongData>>8
    subw ya,!zSongOffset
    movw !zSongOffset,ya
    mov x,#$0E
    mov !zVoiceBit,#$80
    mov.w a,!SongEnd
    mov.w y,!SongEnd+1
    movw !zTemp,ya
.next_track:
    mov.b a,!zTrackPos+x
    mov.b y,!zTrackPos+1+x
    cmpw ya,!zTemp
    beq .no_track
    or !zMusicVoices,!zVoiceBit
    addw ya,!zSongOffset
    mov.b !zTrackPos+x,a
    mov.b !zTrackPos+1+x,y
    mov a,#$FF
    mov.w !vFullVolumeInstrument,a
    call ResetTrack
.no_track:
    dec x
    dec x
    lsr.b !zVoiceBit
    bne .next_track
    mov.b a,!zParam3
    and a,#$F0
    xcn a
    mov y,#$11
    mul ya
    mov.b !zMusicVolume+1,a
    mov.b a,!zParam2
    and a,#$F0
    mov.b !zParam1,a
    mov.b a,!zParam3
    and a,#$0F
    or.b a,!zParam1
    mov.b !zParam1,a
    mov a,#$81
    mov.b !zCommand,a
    call SetMusicVolume
.done:
    mov x,#$FF
    mov sp,x
    mov.b a,!COUNTER0
    jmp MainLoop

; @routine SPC:0DE5 ResetTrack
; WHAT IT DOES: Makes a track ready to be played from its start.
; HOW: No loop open, no slide, vibrato, tremolo or pan loop, no detune, no
; transposition, no volume fade, and its first event on the next tick. A pan fade is
; not ended, so one the song before left running goes on into the new song unless its
; track sets a pan.
; WAITS: no.
; Entry: X the track. Exit: X and Y kept.
ResetTrack:
    mov a,x
    asl a
    mov.b !zLoopDepth+x,a
    mov a,#$00
    mov.w !vSlideInterval+x,a
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    mov.w !vVibratoDepth+x,a
    mov.w !vTremoloDepth+x,a
    mov.w !vPanLoopDepth+x,a
    mov.w !vPanLoopLevel+x,a
    mov.w !vPanLoopLevel+1+x,a
    mov.w !vDetune+x,a
    mov.w !vTranspose+x,a
    mov.w !vVolumeFadeTime+x,a
    inc a
    mov.b !zTrackWait+x,a
    ret
