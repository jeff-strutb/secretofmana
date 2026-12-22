; main.asm: the driver's start, its loop, and the clocks that step the tracks.

org !AT_DriverStart

; @routine SPC:0200 DriverStart
; WHAT IT DOES: Starts the driver after the S-CPU has loaded it: clears its memory, sets
; the DSP and the timer up, makes the echo buffer, and goes to the main loop.
; HOW: Zero page up to $EF is cleared; page one and the per-track words are not, since
; ResetTrack sets what a track needs. Every voice's gain is set to hold its envelope,
; for PauseSounds. Timer 0 runs at 36 times 125 us, 4.5 ms. The echo buffer starts at
; two steps of 16 ms. Both ratios start in the middle, no voice plays an effect, and
; every voice is keyed off.
; WAITS: for timer 1 while the echo buffer is set up.
; Entry: nothing; the boot program jumps here. Exit: never; into MainLoop.
DriverStart:
    clrp
    di
    mov x,#$FF
    mov sp,x
    mov a,#$00
    mov x,a
.clear_page:
    mov (x+),a
    cmp x,#$F0
    bne .clear_page
    mov a,#$00
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#!DSP_MAIN_RIGHT
    call WriteDsp
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    mov y,#!DSP_PITCH_MOD
    call WriteDsp
    mov y,#!DSP_NOISE
    call WriteDsp
    mov y,#!DSP_ECHO_ON
    call WriteDsp
    mov y,#!DSP_DIRECTORY
    mov a,#!SampleDirectory>>8
    call WriteDsp
    mov y,#!DSP_GAIN
    mov x,#$A0
    ; every voice's gain: hold the envelope where it is (heard only while a pause turns
    ; the ADSR off)
.next_gain:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_gain
    mov !CONTROL,#$F0
    mov !TIMER0,#$24
    mov !CONTROL,#$01
    mov !zEchoDelay,#$02
    call BeginEchoDelay
    call FinishEchoDelay
    mov a,#$7F
    mov y,#!DSP_MAIN_LEFT
    call WriteDsp
    mov y,#!DSP_MAIN_RIGHT
    call WriteDsp
    mov !zKeyOff,#$FF
    mov !zFadeDivider,#$07
    set1 !zTempoScale+1.7
    set1 !zPitchScale+1.7
    mov y,#$08
    mov a,#$FF
.free_voice:
    mov.w !vVoiceEffect-1+y,a
    dbnz y,.free_voice

; @routine SPC:0279 MainLoop
; WHAT IT DOES: The driver's loop: takes the S-CPU's commands and, on every timer tick,
; makes the DSP play.
; HOW: Between ticks it only looks for commands. A tick first writes the six DSP
; registers that belong to all voices, keys off and on last, so that all voices start
; together with what the tick before worked out. Then the ports: levels if asked for,
; else the voices of music and effects in ports 2 and 3 and, while a fade is followed,
; its steps left in port 1. Every seventh tick steps the S-CPU's fades, unless sounds
; are paused. TickTracks runs the clocks, and UpdateVoice each voice that sounds: a
; music track only where no effect has the voice. The timer's count is only tested, so
; ticks that pass during a long one are lost.
; WAITS: for timer 0 and for commands.
; Entry: nothing. Exit: never.
MainLoop:
    call PollCommand
    mov.b y,!COUNTER0
    beq MainLoop
    mov y,#$06
    ; the last pair of the two tables first
.next_register:
    mov.w a,DspShadowRegisters-1+y
    mov.b !DSP_ADDRESS,a
    mov.w a,DspShadowSources-1+y
    mov x,a
    mov a,(x)
    mov.b !DSP_DATA,a
    dbnz y,.next_register
    mov.b !zKeyOff,y
    mov.b !zKeyOn,y
    bbs !zFlags.7,.report
    movw ya,!zMusicVoices
    movw !PORT2,ya
    bbs !zFlags.5,.follow_fade
    mov a,#$00
    bra .answer
    ; the S-CPU follows the music fade: the steps left
.follow_fade:
    mov.b a,!zMusicVolumeFadeTime
    bne .answer
    clr1 !zFlags.5
.answer:
    mov.b !PORT1,a
    bra .answered
.report:
    call ReportLevels
    ; no fades while paused
.answered:
    movw ya,!zPausedMusic
    bne .fades_done
    dec.b !zFadeDivider
    bne .fades_done
    mov !zFadeDivider,#$07
    call StepSoundFades
.fades_done:
    call TickTracks
    mov x,#$00
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    eor a,#$FF
    and.b a,!zMusicVoices
    mov.b !zWork,a
    ; music voices that sound and that no effect has
.next_music_voice:
    lsr.b !zWork
    bcc .skip_music_voice
    mov.b !zTrack,x
    call UpdateVoice
.skip_music_voice:
    inc x
    inc x
    asl.b !zVoiceBit
    bne .next_music_voice
    mov x,#$10
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    mov.b !zWork,a
    ; then every effect voice
.next_effect_voice:
    lsr.b !zWork
    bcc .skip_effect_voice
    mov.b !zTrack,x
    call UpdateVoice
.skip_effect_voice:
    inc x
    inc x
    asl.b !zVoiceBit
    bne .next_effect_voice
    jmp MainLoop

; @routine SPC:02F7 TickTracks
; WHAT IT DOES: Runs the two clocks for one timer tick and, when one of them is full,
; steps the song's tracks or the effects' by one tick of their own.
; HOW: The song's clock gains the tempo as the S-CPU's ratio scales it: from $80 up the
; tempo grows to its double, below it falls to its half. The effects' clock always
; gains $78. In fast forward both tick every time. A track counts down to its next
; event; at 0 StepTrack plays it, and two ticks before that the note is keyed off
; unless the look-ahead found it tied. Between events the delays of vibrato and tremolo
; count down, but for a music track whose voice an effect has taken neither these nor
; the fades move. The tempo's own fade steps after the song's tracks.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
TickTracks:
    mov.b a,!zTempoScale+1
    eor a,#$80
    mov.b y,!zTempo+1
    mul ya
    mov a,y
    bbc !zTempoScale+1.7,.slower
    asl a
    clrc
    adc.b a,!zTempo+1
    bcc .add_tempo
    mov a,#$FF
    bra .add_tempo
    ; below the middle: at least 1
.slower:
    bne .add_tempo
    inc a
.add_tempo:
    clrc
    adc.b a,!zMusicClock
    mov.b !zMusicClock,a
    bbs !zFlags.1,.music_tick
    bcc .effect_clock
.music_tick:
    mov x,#$00
    mov !zVoiceBit,#$01
    mov !zWork,!zMusicVoices
.next_track:
    lsr.b !zWork
    bcc .skip_track
    mov.b !zTrack,x
    dec.b !zTrackWait+x
    bne .still_waiting
    call StepTrack
    bra .fades
.still_waiting:
    mov.b a,!zEffectVoices
    and.b a,!zVoiceBit
    bne .skip_track
    mov a,#$02
    cbne !zTrackWait+x,.delays
    mov.b a,!zMusicHold
    and.b a,!zVoiceBit
    bne .delays
    or !zKeyOff,!zVoiceBit
    ; the direct page moved to page one
.delays:
    setp
    mov.b a,!vVibratoDelayLeft-256+x
    beq .tremolo_delay
    dec.b !vVibratoDelayLeft-256+x
.tremolo_delay:
    mov.b a,!vTremoloDelayLeft-256+x
    beq .fades
    dec.b !vTremoloDelayLeft-256+x
.fades:
    clrp
    call StepTrackFades
.skip_track:
    inc x
    inc x
    asl.b !zVoiceBit
    bne .next_track
    mov.b a,!zTempoFadeTime
    beq .effect_clock
    dec.b !zTempoFadeTime
    movw ya,!zTempoStep
    addw ya,!zTempo
    movw !zTempo,ya
    ; effect ticks at a tempo of their own
.effect_clock:
    mov a,#$78
    clrc
    adc.b a,!zEffectClock
    mov.b !zEffectClock,a
    bbs !zFlags.1,.effect_tick
    bcc .done
.effect_tick:
    mov x,#$10
    mov !zVoiceBit,#$01
    mov.b a,!zEffectVoices
    mov.b !zWork,a
.next_effect_track:
    lsr.b !zWork
    bcc .skip_effect_track
    mov.b !zTrack,x
    dec.b !zTrackWait+x
    bne .effect_waiting
    call StepTrack
    bra .effect_fades
.effect_waiting:
    mov a,#$02
    cbne !zTrackWait+x,.effect_delays
    mov.b a,!zEffectHold
    and.b a,!zVoiceBit
    bne .effect_delays
    or !zKeyOff,!zVoiceBit
.effect_delays:
    setp
    mov.b a,!vVibratoDelayLeft-256+x
    beq .effect_tremolo_delay
    dec.b !vVibratoDelayLeft-256+x
.effect_tremolo_delay:
    mov.b a,!vTremoloDelayLeft-256+x
    beq .effect_fades
    dec.b !vTremoloDelayLeft-256+x
.effect_fades:
    clrp
    call StepTrackFades
.skip_effect_track:
    inc x
    inc x
    asl.b !zVoiceBit
    bne .next_effect_track
.done:
    ret
