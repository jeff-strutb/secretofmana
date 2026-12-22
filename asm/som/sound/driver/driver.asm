; driver.asm: the sound driver, as the S-CPU loads it to $0200 of the sound processor's
; memory (C3:0748 holds its length and then its bytes, in both versions of the game).
; python3 tools/som/spcbuild.py assembles it and compares.

arch spc700
norom

incsrc "names.inc"

incsrc "main.asm"
incsrc "tracks.asm"
incsrc "pitch.asm"
incsrc "dsp.asm"
incsrc "song_levels.asm"
incsrc "track_levels.asm"
incsrc "track_notes.asm"
incsrc "track_lfo.asm"
incsrc "track_switches.asm"
incsrc "track_jumps.asm"
incsrc "voices.asm"
incsrc "commands.asm"
incsrc "songs.asm"
incsrc "effects.asm"
incsrc "sound_fades.asm"
incsrc "transfer.asm"
incsrc "echo_delay.asm"
incsrc "level_report.asm"
incsrc "tables.asm"
