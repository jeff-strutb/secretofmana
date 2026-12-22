/*
 * driver.h: the sound driver's memory, hardware and routines.
 *
 * The driver runs on the console's sound processor, the SPC700, from $0200
 * of its own 64 KB of RAM. Every access to that RAM and to the hardware
 * registers in it goes through rd8 and wr8, which whoever runs this code
 * provides.
 *
 * A track is known by its offset into the per-track words: 0, 2 ... 14 are
 * the song's eight tracks and 16 ... 30 the effects' eight. Tracks n and
 * n + 16 play on the same DSP voice, and the effect wins.
 */
#ifndef SOM_SOUND_DRIVER_H
#define SOM_SOUND_DRIVER_H

#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;

/* The sound processor's memory, one access a call. */
u8 rd8(u16 address);
void wr8(u16 address, u8 value);

/* The hardware registers. */
enum {
    CONTROL = 0xF1, DSP_ADDRESS = 0xF2, DSP_DATA = 0xF3, PORT0 = 0xF4, PORT1 = 0xF5, PORT2 = 0xF6,
    PORT3 = 0xF7, TIMER0 = 0xFA, TIMER1 = 0xFB, TIMER2 = 0xFC, COUNTER0 = 0xFD, COUNTER1 = 0xFE
};

/* The DSP's registers. The first seven are a voice's: add its number times 16. */
enum {
    DSP_VOLUME_LEFT = 0x00, DSP_VOLUME_RIGHT = 0x01, DSP_PITCH = 0x02, DSP_SAMPLE = 0x04,
    DSP_ENVELOPE = 0x05, DSP_GAIN = 0x07, DSP_OUTPUT = 0x09, DSP_MAIN_LEFT = 0x0C,
    DSP_MAIN_RIGHT = 0x1C, DSP_ECHO_LEFT = 0x2C, DSP_ECHO_RIGHT = 0x3C, DSP_KEY_ON = 0x4C,
    DSP_KEY_OFF = 0x5C, DSP_FLAGS = 0x6C, DSP_ECHO_FEEDBACK = 0x0D, DSP_PITCH_MOD = 0x2D,
    DSP_NOISE = 0x3D, DSP_ECHO_ON = 0x4D, DSP_DIRECTORY = 0x5D, DSP_ECHO_PAGE = 0x6D,
    DSP_ECHO_DELAY = 0x7D, DSP_ECHO_FILTER = 0x0F
};

/* The driver's memory (config/som/spc/ram.csv says what each is for). */
enum {
    zZero = 0x0000, zWork = 0x0002, zWork2 = 0x0003, zParam = 0x0004, zTrack = 0x0005,
    zSongOffset = 0x0006, zPitch = 0x0008, zSemitone = 0x000A, zTrackPos = 0x000C,
    zPointer = 0x002C, zPointer2 = 0x002E, zSoundStart = 0x0030, zTemp = 0x0034,
    zTrackWait = 0x003C, zOctave = 0x003D, zLoopDepth = 0x005C, zInstrument = 0x005D,
    zTempo = 0x007C, zMusicClock = 0x007E, zEffectClock = 0x007F, zTempoFadeTime = 0x0080,
    zTempoStep = 0x0081, zMusicVolume = 0x0083, zMusicVolumeStep = 0x0087,
    zMusicVolumeFadeTime = 0x008B, zTempoScale = 0x008F, zTempoScaleStep = 0x0093,
    zTempoScaleFadeTime = 0x0097, zPitchScale = 0x009B, zPitchScaleStep = 0x009F,
    zPitchScaleFadeTime = 0x00A3, zEchoVolume = 0x00A7, zSongVolume = 0x00AC,
    zMusicVoices = 0x00AD, zEffectVoices = 0x00AE, zKeyOn = 0x00AF, zKeyOff = 0x00B0,
    zFlags = 0x00B1, zVoiceBit = 0x00B2, zMutedVoices = 0x00B3, zCommand = 0x00B4,
    zParam1 = 0x00B5, zParam2 = 0x00B6, zParam3 = 0x00B7, zEchoOn = 0x00B8, zNoiseOn = 0x00B9,
    zPitchModOn = 0x00BA, zDspFlags = 0x00BB, zMusicEcho = 0x00BC, zEffectEcho = 0x00BD,
    zMusicNoise = 0x00BE, zEffectNoise = 0x00BF, zMusicPitchMod = 0x00C0,
    zEffectPitchMod = 0x00C1, zMusicHold = 0x00C2, zEffectHold = 0x00C3, zJumpArmed = 0x00C4,
    zMusicNoiseClock = 0x00C5, zEffectNoiseClock = 0x00C6, zEchoFilter = 0x00C7,
    zEchoFeedback = 0x00C8, zVolumeChanged = 0x00C9, zPitchChanged = 0x00CA,
    zPausedMusic = 0x00CB, zPausedEffects = 0x00CC, zVoiceLevels = 0x00CD, zFadeDivider = 0x00DD,
    zPeekDepth = 0x00DE, zEchoDelay = 0x00DF, zEchoDelayOld = 0x00E0, zEchoPointer = 0x00E1,
    vVibratoDelayLeft = 0x0100, vTremoloDelayLeft = 0x0101, vSlideInterval = 0x0120,
    vVibratoDepth = 0x0121, vTremoloDepth = 0x0140, vPanLoopDepth = 0x0141,
    vVibratoDelay = 0x0160, vTremoloDelay = 0x0161, InstrumentTuning = 0x1800,
    InstrumentAdsr = 0x1880, SampleDirectory = 0x1900, SongHeader = 0x1A00, SongTracks = 0x1A02,
    SongEnd = 0x1A12, SongData = 0x1A14, EffectTracks = 0x2C00, vVolume = 0xFC00,
    vVolumeStep = 0xFC20, vPan = 0xFC40, vPanStep = 0xFC60, vVolumeFadeTime = 0xFC80,
    vPanFadeTime = 0xFC81, vVibratoRate = 0xFCA0, vTremoloRate = 0xFCA1, vPanLoopRate = 0xFCC0,
    vSlideTime = 0xFCC1, vVibratoTimer = 0xFCE0, vTremoloTimer = 0xFCE1, vPanLoopTimer = 0xFD00,
    vTremoloLevel = 0xFD01, vTuning = 0xFD20, vDetune = 0xFD40, vNote = 0xFD41,
    vTranspose = 0xFD61, vSlideStep = 0xFD80, vPanLoopStep = 0xFDA0, vVibratoSwing = 0xFDC0,
    vTremoloSwing = 0xFDC1, vPanLoopLevel = 0xFDE0, vVibratoGrowth = 0xFE00,
    vTremoloGrowth = 0xFE01, vVibratoPitch = 0xFE40, vPitch = 0xFE60, vAdsr = 0xFE80,
    vLoopPass = 0xFEA0, vLoopsLeft = 0xFEC0, vLoopStart = 0xFF00, vVoiceEffect = 0xFF80,
    vFullVolumeInstrument = 0xFF88
};

/* The tables in the driver's own image. */
enum {
    TransferModes = 0x1418, TrackCommands = 0x1428, TrackCommandLengths = 0x1484,
    ControlCommands = 0x14B2, NoteFrequencies = 0x14F2, EchoFilters = 0x150C,
    NoteLengths = 0x152C, SystemSounds = 0x153B, SystemSound0 = 0x155B, SystemSound1 = 0x156A,
    SystemSound2 = 0x157A, DspShadowRegisters = 0x158C, DspShadowSources = 0x1592
};

enum {
    FIRST_EFFECT_TRACK = 0x10,          /* offset of the effects' first track */
    LAST_TRACK = 0x1E, LAST_TRACK_BIT = 0x80,
    ALL = 0xFF, NONE = 0xFF,
    MIDDLE = 0x80,                      /* of a pan, and of the tempo and pitch ratios */
    /* zFlags */
    FLAG_MONO = 0x01, FLAG_FAST = 0x02, FLAG_REPORT_HALF = 0x04, FLAG_SWAPPED = 0x08,
    FLAG_EFFECT_NOISE = 0x10, FLAG_FOLLOW_FADE = 0x20, FLAG_REPORT = 0x80,
    /* sequence bytes: notes below $B4 count length by 15s, then ties, then rests */
    NOTE_LENGTHS = 15, NOTE_TIE = 0xB4, NOTE_REST = 0xC3, TRACK_COMMAND = 0xD2,
    /* the shape in bits 6 and 7 of a vibrato's or tremolo's depth */
    LFO_UP = 0x40, LFO_BOTH = 0xC0, LFO_GROWTH = 0x07,
    /* timer 0's period in 125 us: 4.5 ms */
    TIMER0_PERIOD = 0x24, TIMER0_ON = 0x01, TIMER1_ON = 0x02,
    /* timer ticks to a step of the S-CPU's fades */
    FADE_TICKS = 7,
    /* the only instrument an effect starts with */
    EFFECT_INSTRUMENT = 4, EFFECT_VOLUME = 100, SYSTEM_SOUND = 0xFE
};

/* The sequence commands the look-ahead knows. */
enum {
    COMMAND_END_LOOP = 0xF1, COMMAND_END = 0xF2, COMMAND_JUMP_ON_PASS = 0xF9, COMMAND_JUMP = 0xFA,
    COMMAND_JUMP_IF_ARMED = 0xFB
};

/* What a division leaves, as the processor's DIV does it: past a quotient
   of 511 both results are not a division's any more. */
typedef struct { u8 quotient, remainder; } Division;

static inline Division divide(u16 value, u8 by)
{
    u8 high = (u8)(value >> 8);
    Division d;

    if (high < by * 2) {
        d.quotient = (u8)(value / by);
        d.remainder = (u8)(value % by);
    } else {
        int over = value - by * 512;
        d.quotient = (u8)(255 - over / (256 - by));
        d.remainder = (u8)(by + over % (256 - by));
    }
    return d;
}

static inline u16 word(u8 low, u8 high) { return (u16)(low | high << 8); }
static inline u8 low_byte(u16 v) { return (u8)v; }
static inline u8 high_byte(u16 v) { return (u8)(v >> 8); }

/* The high byte of a product: a fraction of a value. */
static inline u8 scale(u8 value, u8 by) { return (u8)(value * by >> 8); }

/* Words: low byte first unless the name says otherwise. */
static inline u16 rd16(u16 address)
{
    u8 low = rd8(address);
    u8 high = rd8((u16)(address + 1));
    return word(low, high);
}

static inline u16 rd16_high_first(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low = rd8(address);
    return word(low, high);
}

static inline void wr16(u16 address, u16 value)
{
    wr8(address, low_byte(value));
    wr8((u16)(address + 1), high_byte(value));
}

/* A byte or a word of memory changed in place. */
static inline void set_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) | bits)); }
static inline void clear_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) & ~bits)); }
static inline void flip_bits(u16 address, u8 bits) { wr8(address, (u8)(rd8(address) ^ bits)); }

/* Keeps only these bits; what is left. */
static inline u8 keep_bits(u16 address, u8 bits)
{
    u8 v = (u8)(rd8(address) & bits);
    wr8(address, v);
    return v;
}

static inline void put_bit(u16 address, u8 bit, bool on)
{
    u8 rest = (u8)(rd8(address) & ~bit);
    wr8(address, on ? rest | bit : rest);
}

static inline void copy8(u16 to, u16 from) { wr8(to, rd8(from)); }
static inline void copy16(u16 to, u16 from) { copy8(to, from); copy8((u16)(to + 1), (u16)(from + 1)); }

static inline u8 increase(u16 address) { u8 v = (u8)(rd8(address) + 1); wr8(address, v); return v; }
static inline u8 decrease(u16 address) { u8 v = (u8)(rd8(address) - 1); wr8(address, v); return v; }

static inline u16 increase16(u16 address)
{
    u8 low = increase(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high + (low == 0));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline u16 decrease16(u16 address)
{
    u8 low = decrease(address);
    u8 high = rd8((u16)(address + 1));
    high = (u8)(high - (low == 0xFF));
    wr8((u16)(address + 1), high);
    return word(low, high);
}

static inline void negate16(u16 address)
{
    flip_bits(address, 0xFF);
    flip_bits((u16)(address + 1), 0xFF);
    (void)increase16(address);
}

static inline void halve16(u16 address)
{
    u8 high = rd8((u16)(address + 1));
    u8 low;
    wr8((u16)(address + 1), high >> 1);
    low = rd8(address);
    wr8(address, (u8)(high << 7 | low >> 1));
}

static inline void double16(u16 address)
{
    u8 low = rd8(address);
    u8 high;
    wr8(address, (u8)(low << 1));
    high = rd8((u16)(address + 1));
    wr8((u16)(address + 1), (u8)(high << 1 | low >> 7));
}

/* A byte shifted by one place in memory. Down: what it held before. Up: what it
   holds now. */
static inline u8 shift_down(u16 address) { u8 v = rd8(address); wr8(address, v >> 1); return v; }
static inline u8 shift_up(u16 address) { u8 v = (u8)(rd8(address) << 1); wr8(address, v); return v; }

/* The size of a fade's step, always up: the way from one level to another
   over so many ticks, in 1/256. It is left in zTemp. */
static inline void divide_way(u8 from, u8 to, u8 ticks)
{
    Division whole = divide(to >= from ? to - from : from - to, ticks);
    Division part;

    wr8(zTemp + 1, whole.quotient);
    part = divide(word(0, whole.remainder), ticks);
    wr8(zTemp, part.quotient);
}

/* The number of a track's voice, and its place in a DSP register: bits 4 to 6. */
static inline u8 voice_of(u8 track) { return track >> 1 & 7; }
static inline u8 voice_register(u8 track) { return (u8)(track << 4 | track >> 4) >> 1; }

/* The routines, by file. */
/* main.c */
_Noreturn void DriverStart(void);
_Noreturn void MainLoop(void);
void TickTracks(void);

/* tracks.c */
void StepTrack(u8 track);
bool RunTrackCommand(u8 track, u8 command);
u8 ReadTrackByte(u8 track);
void FindNextNote(u8 track);
void SkipCommandF6(u8 track);
void SkipCommandF5(void);
void SkipCommandF7(u8 track);
bool EndTrack(u8 track);

/* pitch.c */
void WorkOutPitch(u8 track, u8 note);

/* dsp.c */
void WriteDsp(u8 dsp_register, u8 value);

/* song_levels.c */
void SetTempo(u8 track, u8 param);
void FadeTempo(u8 track, u8 param);
void SetSongVolume(u8 param);
void SetFullVolumeInstrument(u8 track, u8 param);

/* track_levels.c */
void SetTrackVolume(u8 track, u8 param);
void FadeTrackVolume(u8 track, u8 param);
void SetTrackPan(u8 track, u8 param);
void FadeTrackPan(u8 track, u8 param);

/* track_notes.c */
void SetSlide(u8 track, u8 param);
void AddTranspose(u8 track, u8 param);
void SetTranspose(u8 track, u8 param);
void RaiseOctave(u8 track);
void LowerOctave(u8 track);
void SetOctave(u8 track, u8 param);
void SetInstrument(u8 track, u8 instrument);
void WriteInstrument(u8 track);
void SetAttack(u8 track, u8 param);
void WriteEnvelope(u8 track);
void SetDecay(u8 track, u8 param);
void SetSustainLevel(u8 track, u8 param);
void SetSustainRate(u8 track, u8 param);
void ResetEnvelope(u8 track);
void SetDetune(u8 track, u8 param);

/* track_lfo.c */
void SetVibrato(u8 track, u8 param);
void StopVibrato(u8 track, u8 param);
void SetTremolo(u8 track, u8 param);
void StopTremolo(u8 track, u8 param);
void SetPanLoop(u8 track, u8 param);
void StopPanLoop(u8 track, u8 param);

/* track_switches.c */
void EchoOn(u8 track);
void UpdateEcho(void);
void EchoOff(u8 track);
void NoiseOn(u8 track);
void UpdateNoise(void);
void NoiseOff(u8 track);
void SetNoiseFrequency(u8 track, u8 param);
void PitchModOn(u8 track);
void UpdatePitchMod(void);
void PitchModOff(u8 track);

/* track_jumps.c */
void JumpTrack(u8 track, u8 param);
void JumpOnPass(u8 track, u8 pass);
void ClearPass(u8 track);
void StartLoop(u8 track);
void EndLoop(u8 track);
void JumpIfArmed(u8 track, u8 param);

/* voices.c */
void StepTrackFades(u8 track);
void UpdateVoice(u8 track);
u8 TurnLfo(u8 depth);

/* commands.c */
bool PollCommand(void);
void RunControlCommand(u8 command);
void SetMono(void);
void StopSounds(void);
void MuteVoices(void);
void ArmSongJump(void);
void SwapEffectSides(void);
void PauseSounds(void);
void SetFastForward(void);
void SetLevelReport(void);
void NoCommand(void);

/* songs.c */
void PlaySong(void);
void ResetTrack(u8 track);

/* effects.c */
enum { EFFECT_LEFT_ALONE = 0xFF };      /* FindPlayingEffect: the effect goes on as it is */
void PlayEffect(void);
void PlaySystemSound(u8 command);
void PlayOnOneVoice(void);
void PrepareEffectPan(void);
u8 FindPlayingEffect(u8 *track);

/* sound_fades.c */
void FadeMusicAndReport(void);
void SetMusicVolume(void);
void SetTempoScale(void);
void SetPitchScale(void);
void StepSoundFades(void);

/* transfer.c */
void ReceiveTransfer(u8 count);
void ReceiveTriples(u8 *count);
void ReceiveWords(u8 *count);
void ReceiveBytes(u8 *count);
void SkipTransfer(u8 *count);
void MoveBlocks(u8 *count);

/* echo_delay.c */
void BeginEchoDelay(void);
void FinishEchoDelay(void);

/* level_report.c */
void ReportLevels(void);

#endif
