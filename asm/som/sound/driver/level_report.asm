; level_report.asm: the voices' levels for the S-CPU to show.

org !AT_ReportLevels

; @routine SPC:138E ReportLevels
; WHAT IT DOES: Puts the levels of four voices in the ports, voices 0 to 3 and 4 to 7 in
; turn.
; HOW: A voice's volumes from zVoiceLevels times its output from the DSP. The left goes
; to bits 4 to 6 and the right to bits 0 to 2; bit 7 marks the second four. All four are
; worked out in zTemp first and then written together.
; WAITS: no.
; Entry: nothing. Exit: nothing kept; the ports.
ReportLevels:
    mov a,#!zTemp
    mov.b !zTemp+5,a
    mov a,#!zVoiceLevels
    mov !zWork2,#$00
    bbs !zFlags.2,.upper_half
    mov !zVoiceBit,#!DSP_OUTPUT
    bra .set_ends
.upper_half:
    mov !zVoiceBit,#!DSP_OUTPUT+64
    clrc
    adc a,#$08
    set1 !zWork2.7
.set_ends:
    mov.b !zTemp+6,a
    clrc
    adc a,#$08
    mov.b !zWork,a
.next_voice:
    mov.b x,!zTemp+6
    mov.b y,!zVoiceBit
    mov.b !DSP_ADDRESS,y
    mov.b y,!DSP_DATA
    push y
    mov a,(x+)
    mul ya
    mov a,y
    and a,#$70
    mov.b !zTemp+4,a
    pop y
    mov a,(x+)
    mul ya
    mov a,y
    mov.b !zTemp+6,x
    mov.b x,!zTemp+5
    xcn a
    and a,#$07
    or.b a,!zTemp+4
    or.b a,!zWork2
    mov (x+),a
    mov.b !zTemp+5,x
    clrc
    adc !zVoiceBit,#$10
    cmp !zTemp+6,!zWork
    bne .next_voice
    movw ya,!zTemp
    movw !PORT0,ya
    movw ya,!zTemp+2
    movw !PORT2,ya
    eor !zFlags,#$04
    ret
