; tables.asm: the driver's tables. The numbers and sequences are cut from the user's own
; copy of the game; the lists of routines and registers are written out.

org !AT_TransferModes

; TransferModes: the routine that takes each kind of transfer block.
TransferModes:
    dw SkipTransfer
    dw ReceiveBytes
    dw ReceiveWords
    dw ReceiveTriples
    dw SkipTransfer
    dw SkipTransfer
    dw SkipTransfer
    dw MoveBlocks

; TrackCommands: the routine of each sequence command $D2 to $FF.
TrackCommands:
    dw SetTrackVolume
    dw FadeTrackVolume
    dw SetTrackPan
    dw FadeTrackPan
    dw SetSlide
    dw SetVibrato
    dw StopVibrato
    dw SetTremolo
    dw StopTremolo
    dw SetPanLoop
    dw StopPanLoop
    dw SetNoiseFrequency
    dw NoiseOn
    dw NoiseOff
    dw PitchModOn
    dw PitchModOff
    dw EchoOn
    dw EchoOff
    dw SetOctave
    dw RaiseOctave
    dw LowerOctave
    dw SetTranspose
    dw AddTranspose
    dw SetDetune
    dw SetInstrument
    dw SetAttack
    dw SetDecay
    dw SetSustainLevel
    dw SetSustainRate
    dw ResetEnvelope
    dw StartLoop
    dw EndLoop
    dw EndTrack
    dw SetTempo
    dw FadeTempo
    dw SkipCommandF5
    dw SkipCommandF6
    dw SkipCommandF7
    dw SetSongVolume
    dw JumpOnPass
    dw JumpTrack
    dw JumpIfArmed
    dw ClearPass
    dw SetFullVolumeInstrument
    dw EndTrack
    dw EndTrack

; TrackCommandLengths: how many bytes follow each sequence command.
TrackCommandLengths:
    incbin "TrackCommandLengths.bin"

; ControlCommands: the routine of each command $80 to $8F and $F0 to $FF.
ControlCommands:
    dw SetMusicVolume
    dw NoCommand
    dw NoCommand
    dw FadeMusicAndReport
    dw NoCommand
    dw NoCommand
    dw SetTempoScale
    dw NoCommand
    dw NoCommand
    dw SetPitchScale
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw NoCommand
    dw StopSounds
    dw StopSounds
    dw StopSounds
    dw SetMono
    dw SetMono
    dw MuteVoices
    dw PauseSounds
    dw PauseSounds
    dw SetFastForward
    dw SetFastForward
    dw SetFastForward
    dw ArmSongJump
    dw SwapEffectSides
    dw NoCommand
    dw NoCommand
    dw SetLevelReport

; NoteFrequencies: DSP pitch of the twelve semitones and of the next octave's first.
NoteFrequencies:
    incbin "NoteFrequencies.bin"

; EchoFilters: four echo filters of eight taps.
EchoFilters:
    incbin "EchoFilters.bin"

; NoteLengths: the fifteen note lengths in ticks.
NoteLengths:
    incbin "NoteLengths.bin"

; SystemSounds: sequence of each system sound; 0 none.
SystemSounds:
    dw SystemSound0
    dw SystemSound1
    dw SystemSound2
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING
    dw !NOTHING

; SystemSound0: sequence of system sound 0.
SystemSound0:
    incbin "SystemSound0.bin"

; SystemSound1: sequence of system sound 1.
SystemSound1:
    incbin "SystemSound1.bin"

; SystemSound2: sequence of system sound 2.
SystemSound2:
    incbin "SystemSound2.bin"

; DspShadowRegisters: the DSP registers written every timer tick; the last first.
DspShadowRegisters:
    db !DSP_KEY_ON
    db !DSP_KEY_OFF
    db !DSP_PITCH_MOD
    db !DSP_NOISE
    db !DSP_ECHO_ON
    db !DSP_FLAGS

; DspShadowSources: the direct page byte each is written from.
DspShadowSources:
    db !zKeyOn
    db !zKeyOff
    db !zPitchModOn
    db !zNoiseOn
    db !zEchoOn
    db !zDspFlags
