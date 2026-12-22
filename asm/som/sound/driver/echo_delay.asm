; echo_delay.asm: changing the echo buffer's size without old sound coming
; back out of it.
;
; The buffer ends at $FA00 and takes 2 KB for each 16 ms of delay.

org !AT_BeginEchoDelay

; @routine SPC:12DE BeginEchoDelay
; WHAT IT DOES: Turns the echo off and gives the DSP a buffer of a new size.
; HOW: Echo writes are switched off first; then the echo switches, feedback and volume
; go to 0. The delay before is read back from the DSP, for FinishEchoDelay to wait it
; out. A delay of 0 gets the room of 1. Timer 1 starts at 16 ms a tick.
; WAITS: no.
; Entry: zEchoDelay. Exit: X kept; zEchoDelayOld, zEchoPointer the buffer's start.
BeginEchoDelay:
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    or a,#$20
    mov.b !DSP_DATA,a
    mov a,#$00
    mov y,#!DSP_ECHO_ON
    call WriteDsp
    mov y,#!DSP_ECHO_FEEDBACK
    call WriteDsp
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    mov y,#!DSP_ECHO_DELAY
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$0F
    mov.b !zEchoDelayOld,a
    mov.b a,!zEchoDelay
    call WriteDsp
    mov y,a
    bne .at_least_1
    inc a
.at_least_1:
    asl a
    asl a
    asl a
    eor a,#$FF
    inc a
    clrc
    adc a,#$FA
    mov y,#!DSP_ECHO_PAGE
    call WriteDsp
    mov.b !zEchoPointer+1,a
    mov !zEchoPointer,#$00
    mov !CONTROL,#$01
    mov !TIMER1,#$80
    mov !CONTROL,#$03
    mov.b a,!COUNTER1
    ret

; @routine SPC:132F FinishEchoDelay
; WHAT IT DOES: Clears the new echo buffer and turns the echo on, with the song's
; volume, filter and feedback.
; HOW: The DSP goes on in the old buffer's length until it has come round, so the old
; delay has to pass before echo writes are switched on; then the new one, until the
; buffer holds nothing but what was written since. Volume, filter and feedback follow.
; WAITS: for timer 1: the old delay, less what the clearing took, and the new one.
; Entry: as BeginEchoDelay leaves it; zEchoVolume, zEchoFilter, zEchoFeedback. Exit:
; nothing kept.
FinishEchoDelay:
    mov a,#$00
    mov y,a
.clear_byte:
    mov (!zEchoPointer)+y,a
    inc y
    bne .clear_byte
    inc.b !zEchoPointer+1
    cmp !zEchoPointer+1,#$FA
    bne .clear_byte
    mov.b a,!COUNTER1
    bra .old_time
    ; until all that was in the old buffer is out
.wait_old:
    mov.b y,!COUNTER1
    beq .wait_old
    inc a
.old_time:
    cmp.b a,!zEchoDelayOld
    bcc .wait_old
    mov !DSP_ADDRESS,#!DSP_FLAGS
    mov.b a,!DSP_DATA
    and a,#$DF
    mov.b !DSP_DATA,a
    mov.b a,!COUNTER1
    bra .new_time
    ; until the new one has gone round
.wait_new:
    mov.b y,!COUNTER1
    beq .wait_new
    inc a
.new_time:
    cmp.b a,!zEchoDelay
    bcc .wait_new
    mov.b a,!zEchoVolume
    mov y,#!DSP_ECHO_LEFT
    call WriteDsp
    mov y,#!DSP_ECHO_RIGHT
    call WriteDsp
    and !zEchoFilter,#$03
    mov.b a,!zEchoFilter
    asl a
    asl a
    asl a
    mov y,a
    mov x,#!DSP_ECHO_FILTER
.next_tap:
    mov.w a,EchoFilters+y
    mov.b !DSP_ADDRESS,x
    mov.b !DSP_DATA,a
    inc y
    mov a,x
    clrc
    adc a,#$10
    mov x,a
    bpl .next_tap
    mov y,#!DSP_ECHO_FEEDBACK
    mov.b a,!zEchoFeedback
    jmp WriteDsp
