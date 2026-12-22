/*
 * commands.c: what the S-CPU asks for through the ports, and the commands
 * that need no file of their own.
 *
 * A command is up to four bytes: the parameters in ports 1 to 3, then the
 * command in port 0.
 */
#include "driver.h"

enum {
    COMMAND_SONG = 0x01, COMMAND_EFFECT = 0x02, COMMAND_SYSTEM_SOUND = 0x10, COMMAND_UNUSED = 0x20,
    COMMAND_FADE_MUSIC = 0x83, COMMAND_TRANSFER = 0xFE,
    COMMAND_TWO = 0x02,                         /* zCommand's bit 1: $F2, only the effects */
    COMMAND_ODD = 0x01                          /* its bit 0: $F1, $F3 and $F7 */
};

/*
 * @routine SPC:0CAF PollCommand
 * WHAT IT DOES: Takes a command from the S-CPU, if there is one, and carries it out.
 * HOW: Port 0 at 0 means none. The four bytes are kept, the command is answered in port
 * 0, and the driver waits until the S-CPU has changed the port. For $83 port 1 answers
 * with its parameter too, so that the S-CPU does not read an old count of the fade. 1
 * plays a song and 2 an effect; $10 to $1F play system sounds; $80 up go to
 * RunControlCommand, but for $FE, which takes data. The rest do nothing. Port 0 is
 * cleared before a command runs, except for a song and data, which go on talking.
 * WAITS: for the S-CPU to take the answer.
 * Entry: nothing. Exit: nothing kept; a song goes to MainLoop instead of returning, for
 * which the C hands back true.
 */
bool PollCommand(void)
{
    u16 bytes;
    u8 command;

    if (rd8(PORT0) == 0)
        return false;
    bytes = rd16(PORT2);
    wr16(zParam2, bytes);
    bytes = rd16(PORT0);
    wr16(zCommand, bytes);
    command = low_byte(bytes);
    if (command == COMMAND_FADE_MUSIC)
        wr8(PORT1, high_byte(bytes));
    wr8(PORT0, command);
    while (rd8(PORT0) == command)
        ;

    if (command == COMMAND_TRANSFER) {
        ReceiveTransfer(command);
        return false;
    }
    if (command == COMMAND_SONG) {
        PlaySong();
        return true;
    }
    wr8(PORT0, 0);
    if (command >= 0x80)
        RunControlCommand(command);
    else if (command == COMMAND_EFFECT)
        PlayEffect();
    else if (command >= COMMAND_SYSTEM_SOUND && command < COMMAND_UNUSED)
        PlaySystemSound(command);
    return false;
}

/*
 * @routine SPC:0FF9 RunControlCommand
 * WHAT IT DOES: Carries out the commands $80 to $8F and $F0 to $FF.
 * HOW: The routine's address from ControlCommands is pushed and gone to with RET. $90
 * to $EF do nothing.
 * WAITS: no.
 * Entry: X the command, from $80; its bytes in zCommand to zParam3. Exit: nothing kept.
 */
void RunControlCommand(u8 command)
{
    if (command >= 0x90 && command < 0xF0)
        return;
    (void)rd16_high_first(ControlCommands + 2 * (command & 0x1F));
    switch (command) {
    case 0x80: SetMusicVolume(); break;
    case 0x83: FadeMusicAndReport(); break;
    case 0x86: SetTempoScale(); break;
    case 0x89: SetPitchScale(); break;
    case 0xF0: case 0xF1: case 0xF2: StopSounds(); break;
    case 0xF3: case 0xF4: SetMono(); break;
    case 0xF5: MuteVoices(); break;
    case 0xF6: case 0xF7: PauseSounds(); break;
    case 0xF8: case 0xF9: case 0xFA: SetFastForward(); break;
    case 0xFB: ArmSongJump(); break;
    case 0xFC: SwapEffectSides(); break;
    case 0xFF: SetLevelReport(); break;
    default: NoCommand(); break;
    }
}

/*
 * @routine SPC:111F SetMono
 * WHAT IT DOES: Commands $F3 and $F4: stereo, and mono.
 * HOW: The command's lowest bit chooses. Every volume is worked out again.
 * WAITS: no.
 * Entry: zCommand. Exit: nothing kept.
 */
void SetMono(void)
{
    if (rd8(zCommand) & COMMAND_ODD)
        clear_bits(zFlags, FLAG_MONO);
    else
        set_bits(zFlags, FLAG_MONO);
    wr8(zVolumeChanged, ALL);
}

/* Lets voices go and takes them out of what goes to the DSP. */
static void silence(u8 voices)
{
    set_bits(zKeyOff, voices);
    clear_bits(zKeyOn, voices);
    clear_bits(zEchoOn, voices);
    clear_bits(zPitchModOn, voices);
    clear_bits(zNoiseOn, voices);
}

/*
 * @routine SPC:112C StopSounds
 * WHAT IT DOES: Commands $F0, $F1 and $F2: stops everything, the music, or the effects.
 * HOW: Bits 0 and 1 of the command choose. The voices are keyed off and leave every
 * mask; a paused song is forgotten and its fade no longer followed. For effects every
 * voice is marked as playing none, and the noise frequency is the song's again.
 * WAITS: no.
 * Entry: zCommand. Exit: nothing kept.
 */
void StopSounds(void)
{
    u8 k;

    if (!(rd8(zCommand) & COMMAND_TWO)) {
        silence((u8)~rd8(zEffectVoices));
        wr8(zMusicVoices, 0);
        wr8(zPausedMusic, 0);
        wr8(zMusicEcho, 0);
        wr8(zMusicPitchMod, 0);
        wr8(zMusicNoise, 0);
        clear_bits(zFlags, FLAG_FOLLOW_FADE);
        if (rd8(zCommand) & COMMAND_ODD)
            return;
    }
    silence(rd8(zEffectVoices));
    clear_bits(zFlags, FLAG_EFFECT_NOISE);
    wr8(zEffectVoices, 0);
    wr8(zEffectEcho, 0);
    wr8(zEffectPitchMod, 0);
    wr8(zEffectNoise, 0);
    for (k = 8; k != 0; k--)
        wr8(vVoiceEffect - 1 + k, NONE);
}

/*
 * @routine SPC:117A MuteVoices
 * WHAT IT DOES: Command $F5: silences some voices, whoever plays on them.
 * HOW: Keeps the mask; every volume is worked out again.
 * WAITS: no.
 * Entry: zParam1 the voices, a bit each. Exit: nothing kept.
 */
void MuteVoices(void)
{
    copy8(zMutedVoices, zParam1);
    wr8(zVolumeChanged, ALL);
}

/*
 * @routine SPC:1181 ArmSongJump
 * WHAT IT DOES: Command $FB: lets the song leave the part it is in: every track takes
 * its next conditional jump.
 * HOW: A bit for every voice the song plays; JumpIfArmed takes them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing kept.
 */
void ArmSongJump(void)
{
    copy8(zJumpArmed, zMusicVoices);
}

/*
 * @routine SPC:1185 SwapEffectSides
 * WHAT IT DOES: Command $FC: plays the effects with left and right exchanged, or as they
 * are.
 * HOW: Any parameter but 0 sets the flag UpdateVoice looks at. A voice changes sides
 * when its volume is next worked out.
 * WAITS: no.
 * Entry: zParam1. Exit: nothing kept.
 */
void SwapEffectSides(void)
{
    bool swapped = rd8(zParam1) != 0;

    put_bit(zFlags, FLAG_SWAPPED, swapped);
}

/* Turns every voice's ADSR on, or off, which leaves the envelope to the gain. */
static void switch_envelopes(bool on)
{
    u8 at, envelope;

    for (at = DSP_ENVELOPE; at < 0x80; at += 0x10) {
        wr8(DSP_ADDRESS, at);
        envelope = rd8(DSP_DATA);
        wr8(DSP_DATA, on ? envelope | 0x80 : envelope & 0x7F);
    }
}

/*
 * @routine SPC:118E PauseSounds
 * WHAT IT DOES: Commands $F6 and $F7: holds all sounds where they are, and goes on with
 * them.
 * HOW: To pause, every voice's ADSR is switched off, so that the gain set at the start
 * holds the envelope; volumes and levels go to 0, and the voices playing are put aside,
 * if there are any, so that nothing steps them. To go on, the ADSRs come back, the
 * voices put aside are the ones playing again and every volume is worked out. Effects
 * started during a pause are lost with that.
 * WAITS: no.
 * Entry: zCommand. Exit: nothing kept.
 */
void PauseSounds(void)
{
    u16 playing;
    u8 at;

    if (rd8(zCommand) & COMMAND_ODD) {
        switch_envelopes(true);
        playing = rd16(zPausedMusic);
        if (playing == 0)
            return;
        wr8(zVolumeChanged, ALL);
        wr16(zMusicVoices, playing);
        wr16(zPausedMusic, rd16(zZero));
        return;
    }
    switch_envelopes(false);
    for (at = DSP_VOLUME_LEFT; at < 0x80; at += 0x10) {
        wr8(DSP_ADDRESS, at);
        wr8(DSP_DATA, 0);
        wr8(DSP_ADDRESS, at + 1);
        wr8(DSP_DATA, 0);
    }
    playing = rd16(zMusicVoices);
    if (playing != 0) {
        wr16(zPausedMusic, playing);
        playing = rd16(zZero);
        wr16(zMusicVoices, playing);
    }
    wr8(zKeyOn, low_byte(playing));
    for (at = 16; at != 0; at--)
        wr8(zVoiceLevels - 1 + at, low_byte(playing));
}

/*
 * @routine SPC:12AC SetFastForward
 * WHAT IT DOES: Commands $F8, $F9 and $FA: the first two run music and effects as fast
 * as they go, $FA at their own speed again.
 * HOW: Bit 1 of the command, turned round, is the flag that makes TickTracks tick every
 * time; timer 0 is set to 125 us instead of 4.5 ms.
 * WAITS: no.
 * Entry: zCommand. Exit: nothing kept.
 */
void SetFastForward(void)
{
    bool fast;

    flip_bits(zCommand, COMMAND_TWO);
    fast = rd8(zCommand) & COMMAND_TWO;
    put_bit(zFlags, FLAG_FAST, fast);
    wr8(CONTROL, 0);
    wr8(TIMER0, fast ? 1 : TIMER0_PERIOD);
    wr8(CONTROL, TIMER0_ON);
}

/*
 * @routine SPC:12C6 SetLevelReport
 * WHAT IT DOES: Command $FF: with the parameters $FE, $FD and $FC, puts every voice's
 * level in the ports from now on; with any others, stops that.
 * HOW: Compares the command's four bytes, a word at a time, and sets or clears the flag
 * MainLoop looks at.
 * WAITS: no.
 * Entry: zCommand to zParam3. Exit: nothing kept.
 */
void SetLevelReport(void)
{
    if (rd16(zCommand) == 0xFEFF && rd16(zParam2) == 0xFCFD)
        set_bits(zFlags, FLAG_REPORT);
    else
        clear_bits(zFlags, FLAG_REPORT);
}

/*
 * @routine SPC:12DD NoCommand
 * WHAT IT DOES: The commands of $80 to $8F and $F0 to $FF that mean nothing.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing changed.
 */
void NoCommand(void)
{
}
