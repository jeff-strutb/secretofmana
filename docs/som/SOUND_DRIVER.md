# The sound driver

The sound processor (SPC700) runs a program of its own beside the game. The
S-CPU uploads it at reset, and from then on the two talk only through four
one-byte ports. The program is 5016 ($1398) bytes at C3:074A, after a length
word at C3:0748, the same in both versions of the game. It is loaded to $0200
of the sound processor's 64 KB and entered there.

| What | Where |
|---|---|
| Assembly, one file per responsibility | `asm/som/sound/driver/*.asm` |
| The same routines in C, same file names | `src/som/sound/driver/*.c`, `driver.h` |
| Names: memory, registers, tables, routines, labels | `config/som/spc/*.csv` |
| Code map, and proof that it is complete | `tools/som/spcmap.py` |
| Writes the assembly from bytes, names and headers | `tools/som/spcemit.py` |
| Assembles and compares with the ROM | `tools/som/spcbuild.py` |
| Runs the C against the original bytes | `tools/som/spcequiv.py` |

The driver has 93 routines in 4632 bytes and 13 tables in 384. A flow reaches
every byte of the code. Each routine has a header above its C and its assembly
that says what it does, how, and what it takes and leaves.

## Loading

After a reset the S-CPU (C3:007E) sends six blocks by the console's boot
protocol and starts the driver at $0200. The offsets of the blocks stand at
C3:0008 and their targets at C3:0014, six words each; a block begins with its
length.

| Block | Bytes | To | What |
|---|---|---|---|
| C3:0748 | $1398 | $0200 | the driver |
| C3:2137 | $1C00 | $2C00 | the effects |
| C3:1AE2 | $05F1 | $4800 | the samples that are always there |
| C3:20D5 | $002C | $1900 | their directory: entries 0 to 10 |
| C3:2103 | $0018 | $1880 | the envelopes of instruments 0 to 11 |
| C3:211D | $0018 | $1800 | their tunings |

If the boot program does not answer, and the S-CPU's own notes at $1E00 say that the
driver has been loaded and stopped with $F0, the driver is taken to be running still
(C3:005D). The S-CPU then breaks off a transfer it may be waiting in with kind 8, which
keeps the song from starting, and sends $F0. Else it goes on trying the boot program.

## Memory

| Address | What |
|---|---|
| $0000 to $00E2 | the driver's state: track positions, tempo, S-CPU fades, voice masks, the command in hand, work bytes |
| $00F0 to $00FF | hardware: DSP, ports, timers |
| $0100 to $017F | what is left of the delays of vibrato and tremolo, their depths and delays, slides and pan loops; the stack comes down from the top of the page |
| $0200 to $1417 | code |
| $1418 to $1597 | tables and the three system sounds |
| $1800 | InstrumentTuning, two bytes an instrument |
| $1880 | InstrumentAdsr, two bytes an instrument |
| $1900 | SampleDirectory, four bytes a sample |
| $1A00 | the song: header, then sequences |
| $2C00 | EffectTracks, two addresses per game effect, then the effects' sequences |
| $4800 up | samples: those always there, then the song's |
| up to $F9FF | the echo buffer, 2 KB for each 16 ms, ending at $FA00 |
| $FC00 to $FF88 | per-track words, loop slots, what each voice plays |

A track is known by its offset, 0 to 30 in steps of 2, which is also the index of
its words: 0 to 14 are the song's eight tracks, 16 to 30 the effects'. Tracks t
and t + 16 share a voice. Two byte arrays are often laced into one array
of words, the second in the odd bytes.

A song brings its own instruments as numbers 32 up and its samples after the
fixed ones; the S-CPU keeps samples two songs share and has the driver move
them together. A song of $1200 bytes or more runs into the effects at $2C00, which
the S-CPU sends again with the next song.

## Ports

A command is up to four bytes: the parameters in ports 1 to 3, then the command
in port 0. The driver takes all four, answers with the command in port 0, waits
until the S-CPU changes the port, and sets it to 0. It looks for commands between
timer ticks. A command number not listed does nothing.

| Command | Port 1 | Port 2 | Port 3 | What |
|---|---|---|---|---|
| $01 | song | time | start, volume | play a song; the S-CPU then sends its data |
| $02 | effect | time, again | pan, pan | play a game effect |
| $10 to $1F | | | | play a system sound; there are three: 0 to 2 |
| $80 | time, volume | | | set or fade the music's volume |
| $83 | time, volume | | | the same, with the steps left in port 1 |
| $86 | time, ratio | | | tempo ratio of the music |
| $89 | time, ratio | | | pitch ratio of the music |
| $F0, $F1, $F2 | | | | stop everything; the music; the effects |
| $F3, $F4 | | | | stereo; mono |
| $F5 | voices | | | silence these voices |
| $F6, $F7 | | | | hold all sounds; go on |
| $F8 or $F9, $FA | | | | run as fast as it goes; at its own speed |
| $FB | | | | every music voice takes its next conditional jump |
| $FC | swap | | | not 0 plays effects with left and right exchanged |
| $FE | | | | receive data |
| $FF | $FE | $FD | $FC | report levels; with any other bytes, stop that |

Where two things share a port the first is the upper half of the byte.

- **Times** of $80 to $89 are 16 to 240 steps of seven timer ticks, 31.5 ms, by the
  upper half; 0 is at once. Command 1's is the same.
- **Volumes** are 0 to 15, times 17.
- **Ratios**: 0 and 8 are the music as written; 1 to 7 raise it by 18/128 each; 9 to
  15 start at a half and go up by 9/128 each.
- **An effect** goes from the first pan to the second, both in sixteenths with 0 for the
  middle, over 16 to 240 of its ticks. With the time 0 it stays at the first. When "again" is 0 an effect that is playing
  already is left alone.

On every tick the driver puts out:

| Port | Normally | In report mode |
|---|---|---|
| 0 | not written | a voice's level |
| 1 | 0, or the steps left of a fade begun with $83 | a voice's level |
| 2 | voices the song plays | a voice's level |
| 3 | voices effects play | a voice's level |

A level has the left side in bits 4 to 6 and the right in bits 0 to 2. Voices 0
to 3 and 4 to 7 take turns, bit 7 set for the second four.

Before a new song the S-CPU can fade the old one out with $83. It waits for 0 in
port 1 before it sends command 1.

### Starting a song

After command 1 two words come, each with a new count in port 0, which the driver
answers: the echo's delay (0 to 15 times 16 ms) in port 2 and its volume in port 3,
then its feedback in port 2 and its filter (0 to 3) in port 3. The transfer follows.

### Sending data

After $01 or $FE the driver takes blocks until it is told to stop.

1. The S-CPU opens a block with an address in ports 2 and 3, a kind in port 1 and a
   count in port 0. The driver answers with the kind in port 1 and the count in port 0.
2. For each step the S-CPU puts data in the ports and a new count, not 0, in port 0,
   and waits until the driver answers with that count.
3. 0 in port 0 ends the block and opens the next one in the same step, with its kind
   and address in the other ports. Kind 0 ends the transfer.

| Kind | A step carries |
|---|---|
| 0 | nothing: the end. With bit 3 set too, the song is loaded but not started |
| 1 | one byte in port 3 |
| 2 | two bytes in ports 2 and 3 |
| 3 | three bytes in ports 1 to 3 |
| 7 | moves within memory: the block's address is the source, then come a target, a length, and the source of the next move |
| 4 to 6 | nothing: the block is skipped |

Only the low three bits of a kind choose. No address is refused.

## Clocks

Timer 0 ticks every 4.5 ms. On each tick `MainLoop` writes the DSP, puts out the
ports, and then:

- every seventh tick steps the S-CPU's fades (`StepSoundFades`), unless sounds are held;
- adds the song's tempo, scaled by the S-CPU's ratio, to a byte; each carry is
  one music tick: every music track, then the song's tempo fade;
- adds $78 to a second byte; each carry is one effect tick, for tracks 16 to 30;
- works out volume and pitch of the voices that sound (`UpdateVoice`).

The loop only tests whether the timer has ticked. Ticks that pass while one is worked
out are lost.

Timer 1, at 16 ms, only measures the echo delay.

## Songs and tracks

A song starts with the address it was written for, eight track addresses, and the
address that stands for no track. Where a song lies less where it was written for is
added to every address in it.

### Notes

| Byte | What |
|---|---|
| $00 to $B3 | a note: the byte over 15 is the semitone (0 to 11), the rest its length |
| $B4 to $C2 | a tie: the note goes on, the byte less $B4 its length |
| $C3 to $D1 | a rest, the byte less $C3 its length |
| $D2 to $FF | a command |

The 15 lengths are in `NoteLengths`, 192 ticks to 3. A note is keyed off when two
ticks are left, unless `FindNextNote`, which reads ahead through loops and jumps, has
found a tie. A slide starts with the next note or tie.

### Commands

| Byte | Parameters | What |
|---|---|---|
| $D2 | volume | track volume |
| $D3 | ticks, volume | fade it |
| $D4 | pan | track pan, 0 left, $80 middle, $FF right |
| $D5 | ticks, pan | fade it |
| $D6 | ticks, semitones | the next note slides by so much |
| $D7 | delay, rate, depth | vibrato; the top two bits of the depth are the shape |
| $D8 | | vibrato off |
| $D9 | delay, rate, depth | tremolo, the same way |
| $DA | | tremolo off |
| $DB | ticks, depth | wander from side to side |
| $DC | | stop that |
| $DD | frequency | noise frequency, 0 to 31 |
| $DE, $DF | | noise on, off |
| $E0, $E1 | | pitch modulation on, off |
| $E2, $E3 | | echo on, off |
| $E4 | octave | set the octave |
| $E5, $E6 | | octave up, down |
| $E7 | semitones | transpose |
| $E8 | semitones | transpose from where it is |
| $E9 | amount | detune |
| $EA | instrument | instrument: sample, tuning, envelope |
| $EB, $EC | rate | attack (0 to 15), decay (0 to 7) |
| $ED, $EE | value | sustain level (0 to 7), sustain rate (0 to 31) |
| $EF | | the instrument's own envelope again |
| $F0 | count | start of a loop, played once more than the count; 0 loops for ever |
| $F1 | | end of a loop |
| $F3 | tempo | tempo |
| $F4 | ticks, tempo | fade it |
| $F5 | one byte | nothing |
| $F6, $F7 | two bytes | nothing |
| $F8 | volume | volume of the whole song |
| $F9 | pass, address | jump on the given pass |
| $FA | address | jump |
| $FB | address | jump if command $FB has asked for it |
| $FC | | count passes from 0 again |
| $FD | instrument | this instrument is not scaled by the song's volume |
| $F2, $FE, $FF | | end the track |

A track has four loop slots, used in a ring, so loops go four deep. The jumps, $F3, $FC and
$FD do nothing on an effect's track; $F8 changes the song's volume from there too.

## Voices

Eight voices are shared by the song and the effects. The song has all eight. An
effect takes one voice, the uppermost no effect has, or two side by side. It takes
the voice from the song, whose track goes on unheard and gets the voice back with
its next note. `zEffectVoices` says which are taken, `vVoiceEffect` by which effect. A
system sound is an effect with the number $FE, so a new one takes the voice of the one
before.

Echo, noise and pitch modulation have a mask for music and one for effects; the DSP gets
the song's, less the voices taken, and the effects'. The one noise frequency is the
effects' while an effect uses it.

What a voice plays is worked out from the track's words only when something marks it in
`zVolumeChanged` or `zPitchChanged`:

- Volume: the track's volume with its tremolo; for music times the S-CPU's volume and the
  song's own; for effects times 9/16. It is split left and right by the pan with its pan
  loop. Mono plays both sides alike. A silenced voice gets 0.
- Pitch: note and instrument tuning give the DSP pitch for octave 4, doubled or halved to
  the octave. A slide moves it, vibrato is added, and the music is scaled by the pitch
  ratio.

Vibrato and tremolo are square waves. They jump from the note to a level beside it and
back, or, with shape $C0, to one side and the other. After a delay the first three swings
have a quarter, a half and three quarters of the depth. The pan loop is a slope that turns
round.

The registers the driver shadows go to the DSP together at the start of a tick, from
`DspShadowRegisters` and `DspShadowSources`: flags, echo switches, noise, pitch
modulation, key off, key on.

To hold all sounds the driver switches every voice's ADSR off. The gain, set once at the
start to a fall at rate 0, then keeps the envelope where it is.

A new echo delay comes with a song. The buffer is cleared, and the old and then the new
delay are waited out, so that no old echo is heard at the wrong place.

## Oddities kept as they are

- `FindNextNote` judges a jump on a pass by the loop slot's number instead of the track
  and the next byte. That is right only for the first track outside a loop.
- `FindNextNote` follows jumps on an effect's track, which the track itself reads over.
- `SetTrackPan` turns the distance round once too often when an effect is moved to the
  left. Unless the sum passes $FF the pan becomes 0.
- `FadeTempo` on an effect's track stores its ticks before it gives up, so the song's last
  tempo fade adds its step again for that long.
- An effect of two voices that is asked for again while it plays on voice 7 starts again,
  but its voices are not keyed off or marked as taken: the bit is shifted out on the way
  round to voice 7.
- `ResetTrack` ends a volume fade but not a pan fade, and nothing but $FC sets the count
  of passes back, not even a new song.
- `SetPitchScale` raises the command's own byte by one, which nothing reads.
- `SetMusicVolume`, `SetTempoScale` and `SetPitchScale` test for a step of 0, which their
  times cannot give. The six bytes behind these tests never run in the game; the check
  runs them by setting the step to 0 just before the test, on both sides.
- `WorkOutPitch` tests for a negative octave that cannot come out of its division, and
  `StepTrack` tests twice whether an effect has the voice.

## Checks

    python3 tools/som/spcmap.py            the map: every byte is code or a table, once
    python3 tools/som/spcemit.py --check   the assembly is what map, names and headers give
    python3 tools/som/spcbuild.py          assembles, compares all 5016 bytes
    python3 tools/som/spcequiv.py          the C against the bytes; writes equiv.json
    python3 tools/som/spcequiv.py --plant  shows that planted bugs are caught

`spcequiv.py` compares every access to memory and to the hardware, in order, with the
values read and written, the memory and DSP registers at the end, the way the routine ends,
and its results. `spcmap.py` works out which registers any caller reads after a routine and
fails if `routines.csv` does not declare one of them.
