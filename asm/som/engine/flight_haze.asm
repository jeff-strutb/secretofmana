; The flight: how strong the haze is, line by line.

; @routine C2:AFA9 FlightHazeStrength
; WHAT IT DOES: Works out how strong the haze over the ground is at a distance from the horizon.
; HOW: The square of the distance divided by 144, both done by the hardware: 64 gives 28, near the most a
; colour can have.
; WAITS: no.
; Entry: the distance. Exit: the strength.
    %at($C2AFA9, $C2AFA9)
FlightHazeStrength:
    sta.w WRMPYA
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    sta.w WRDIVL
    lda.w RDMPYH
    sta.w WRDIVH
    lda.b #$90
    sta.w WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.w RDDIVL
    rts
