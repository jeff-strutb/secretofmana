; dsp.asm: writing the DSP's registers.

org !AT_WriteDsp

; @routine SPC:061B WriteDsp
; WHAT IT DOES: Writes one register of the DSP.
; HOW: Its number to DSP_ADDRESS, then the value to DSP_DATA.
; WAITS: no.
; Entry: Y the register, A the value. Exit: A, X and Y kept.
WriteDsp:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,a
    ret
