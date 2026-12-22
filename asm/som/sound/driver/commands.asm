; commands.asm: what the S-CPU asks for through the ports, and the commands
; that need no file of their own.
;
; A command is up to four bytes: the parameters in ports 1 to 3, then the
; command in port 0.

org !AT_PollCommand

; @routine SPC:0CAF PollCommand
; WHAT IT DOES: Takes a command from the S-CPU, if there is one, and carries it out.
; HOW: Port 0 at 0 means none. The four bytes are kept, the command is answered in port
; 0, and the driver waits until the S-CPU has changed the port. For $83 port 1 answers
; with its parameter too, so that the S-CPU does not read an old count of the fade. 1
; plays a song and 2 an effect; $10 to $1F play system sounds; $80 up go to
; RunControlCommand, but for $FE, which takes data. The rest do nothing. Port 0 is
; cleared before a command runs, except for a song and data, which go on talking.
; WAITS: for the S-CPU to take the answer.
; Entry: nothing. Exit: nothing kept; a song goes to MainLoop instead of returning, for
; which the C hands back true.
PollCommand:
    mov.b x,!PORT0
    beq .done
    movw ya,!PORT2
    movw !zParam2,ya
    movw ya,!PORT0
    movw !zCommand,ya
    cmp a,#$83
    bne .answer
    mov.b !PORT1,y
.answer:
    mov.b !PORT0,a
.wait_change:
    cmp.b a,!PORT0
    beq .wait_change
    mov x,a
    bpl .not_control
    cmp x,#$FE
    bne .control
    jmp ReceiveTransfer
.control:
    mov !PORT0,#$00
    jmp RunControlCommand
.not_control:
    cmp x,#$01
    beq PlaySong
    mov !PORT0,#$00
    cmp x,#$02
    bne .not_effect
    jmp PlayEffect
.not_effect:
    cmp x,#$10
    bcc .done
    cmp x,#$20
    bcs .done
    jmp PlaySystemSound
.done:
    ret

org !AT_RunControlCommand

; @routine SPC:0FF9 RunControlCommand
; WHAT IT DOES: Carries out the commands $80 to $8F and $F0 to $FF.
; HOW: The routine's address from ControlCommands is pushed and gone to with RET. $90
; to $EF do nothing.
; WAITS: no.
; Entry: X the command, from $80; its bytes in zCommand to zParam3. Exit: nothing kept.
RunControlCommand:
    cmp x,#$F0
    bcs .known
    cmp x,#$90
    bcs .done
.known:
    mov a,x
    and a,#$1F
    asl a
    mov y,a
    mov.w a,ControlCommands+1+y
    push a
    mov.w a,ControlCommands+y
    push a
    ; to the command's routine or back
.done:
    ret

org !AT_SetMono

; @routine SPC:111F SetMono
; WHAT IT DOES: Commands $F3 and $F4: stereo, and mono.
; HOW: The command's lowest bit chooses. Every volume is worked out again.
; WAITS: no.
; Entry: zCommand. Exit: nothing kept.
SetMono:
    bbc !zCommand.0,.mono
    clr1 !zFlags.0
    bra .changed
.mono:
    set1 !zFlags.0
.changed:
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:112C StopSounds
; WHAT IT DOES: Commands $F0, $F1 and $F2: stops everything, the music, or the effects.
; HOW: Bits 0 and 1 of the command choose. The voices are keyed off and leave every
; mask; a paused song is forgotten and its fade no longer followed. For effects every
; voice is marked as playing none, and the noise frequency is the song's again.
; WAITS: no.
; Entry: zCommand. Exit: nothing kept.
StopSounds:
    bbs !zCommand.1,.effects
    mov.b a,!zEffectVoices
    eor a,#$FF
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    mov a,#$00
    mov.b !zMusicVoices,a
    mov.b !zPausedMusic,a
    mov.b !zMusicEcho,a
    mov.b !zMusicPitchMod,a
    mov.b !zMusicNoise,a
    clr1 !zFlags.5
    bbs !zCommand.0,.done
.effects:
    mov.b a,!zEffectVoices
    tset !zKeyOff,a
    tclr !zKeyOn,a
    tclr !zEchoOn,a
    tclr !zPitchModOn,a
    tclr !zNoiseOn,a
    clr1 !zFlags.4
    mov a,#$00
    mov.b !zEffectVoices,a
    mov.b !zEffectEcho,a
    mov.b !zEffectPitchMod,a
    mov.b !zEffectNoise,a
    mov y,#$08
    mov a,#$FF
.free_voice:
    mov.w !vVoiceEffect-1+y,a
    dbnz y,.free_voice
.done:
    ret

; @routine SPC:117A MuteVoices
; WHAT IT DOES: Command $F5: silences some voices, whoever plays on them.
; HOW: Keeps the mask; every volume is worked out again.
; WAITS: no.
; Entry: zParam1 the voices, a bit each. Exit: nothing kept.
MuteVoices:
    mov !zMutedVoices,!zParam1
    mov !zVolumeChanged,#$FF
    ret

; @routine SPC:1181 ArmSongJump
; WHAT IT DOES: Command $FB: lets the song leave the part it is in: every track takes
; its next conditional jump.
; HOW: A bit for every voice the song plays; JumpIfArmed takes them.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
ArmSongJump:
    mov !zJumpArmed,!zMusicVoices
    ret

; @routine SPC:1185 SwapEffectSides
; WHAT IT DOES: Command $FC: plays the effects with left and right exchanged, or as they
; are.
; HOW: Any parameter but 0 sets the flag UpdateVoice looks at. A voice changes sides
; when its volume is next worked out.
; WAITS: no.
; Entry: zParam1. Exit: nothing kept.
SwapEffectSides:
    clrc
    mov a,#$FF
    adc.b a,!zParam1
    mov1 !zFlags.3,c
    ret

; @routine SPC:118E PauseSounds
; WHAT IT DOES: Commands $F6 and $F7: holds all sounds where they are, and goes on with
; them.
; HOW: To pause, every voice's ADSR is switched off, so that the gain set at the start
; holds the envelope; volumes and levels go to 0, and the voices playing are put aside,
; if there are any, so that nothing steps them. To go on, the ADSRs come back, the
; voices put aside are the ones playing again and every volume is worked out. Effects
; started during a pause are lost with that.
; WAITS: no.
; Entry: zCommand. Exit: nothing kept.
PauseSounds:
    bbs !zCommand.0,.go_on
    mov y,#!DSP_ENVELOPE
.next_envelope:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    and a,#$7F
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope
    mov x,#$00
    mov y,#!DSP_VOLUME_LEFT
.next_volume:
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    inc y
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,x
    mov a,y
    clrc
    adc a,#$0F
    mov y,a
    bpl .next_volume
    movw ya,!zMusicVoices
    beq .nothing_plays
    movw !zPausedMusic,ya
    movw ya,!zZero
    movw !zMusicVoices,ya
.nothing_plays:
    mov.b !zKeyOn,a
    mov y,#$10
.clear_level:
    mov.w !zVoiceLevels-1+y,a
    dbnz y,.clear_level
    bra .done
.go_on:
    mov y,#!DSP_ENVELOPE
.next_envelope_on:
    mov.b !DSP_ADDRESS,y
    mov.b a,!DSP_DATA
    or a,#$80
    mov.b !DSP_DATA,a
    mov a,y
    clrc
    adc a,#$10
    mov y,a
    bpl .next_envelope_on
    movw ya,!zPausedMusic
    beq .done
    mov !zVolumeChanged,#$FF
    movw !zMusicVoices,ya
    movw ya,!zZero
    movw !zPausedMusic,ya
.done:
    ret

org !AT_SetFastForward

; @routine SPC:12AC SetFastForward
; WHAT IT DOES: Commands $F8, $F9 and $FA: the first two run music and effects as fast
; as they go, $FA at their own speed again.
; HOW: Bit 1 of the command, turned round, is the flag that makes TickTracks tick every
; time; timer 0 is set to 125 us instead of 4.5 ms.
; WAITS: no.
; Entry: zCommand. Exit: nothing kept.
SetFastForward:
    not1 !zCommand.1
    mov1 c,!zCommand.1
    mov1 !zFlags.1,c
    bcs .fast
    mov a,#$24
    bra .set_timer
.fast:
    mov a,#$01
.set_timer:
    mov !CONTROL,#$00
    mov.b !TIMER0,a
    mov !CONTROL,#$01
    ret

; @routine SPC:12C6 SetLevelReport
; WHAT IT DOES: Command $FF: with the parameters $FE, $FD and $FC, puts every voice's
; level in the ports from now on; with any others, stops that.
; HOW: Compares the command's four bytes, a word at a time, and sets or clears the flag
; MainLoop looks at.
; WAITS: no.
; Entry: zCommand to zParam3. Exit: nothing kept.
SetLevelReport:
    mov a,#$FF
    mov y,#$FE
    cmpw ya,!zCommand
    bne .off
    mov a,#$FD
    mov y,#$FC
    cmpw ya,!zParam2
    bne .off
    set1 !zFlags.7
    bra .done
.off:
    clr1 !zFlags.7
.done:
    ret

; @routine SPC:12DD NoCommand
; WHAT IT DOES: The commands of $80 to $8F and $F0 to $FF that mean nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing changed.
NoCommand:
    ret
