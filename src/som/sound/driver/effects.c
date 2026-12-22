/*
 * effects.c: starting the game's effects and the driver's own system sounds.
 *
 * An effect takes one voice, or two side by side, from the top down where
 * none is taken by another. vVoiceEffect says which effect a voice plays, so
 * that one asked for again finds its own voices.
 */
#include "driver.h"

enum {
    RESTART_BITS = 0x0F,        /* of the second parameter: 0 leaves an effect that plays alone */
    ALL_BUT_ONE = 0xFE,
    SYSTEM_SOUND_PAN = 0x80
};

/* Takes voices for an effect: whatever they did before ends. */
static void take_voices(u8 voices)
{
    set_bits(zKeyOff, voices);
    clear_bits(zKeyOn, voices);
    clear_bits(zVolumeChanged, voices);
    clear_bits(zPitchChanged, voices);
    clear_bits(zEchoOn, voices);
    clear_bits(zPitchModOn, voices);
    clear_bits(zNoiseOn, voices);
    clear_bits(zEffectEcho, voices);
    clear_bits(zEffectPitchMod, voices);
    clear_bits(zEffectNoise, voices);
    clear_bits(zEffectHold, voices);
    set_bits(zEffectVoices, voices);
}

/* An effect's track starts with its volume and with the pan and pan fade the
   command asked for. */
static void set_levels(u8 track)
{
    wr8(vVolume + 1 + track, EFFECT_VOLUME);
    copy8(vPan + 1 + track, zParam3);
    copy8(vPanFadeTime + track, zParam2);
    copy8(vPanStep + track, zCommand);
    copy8(vPanStep + 1 + track, zParam1);
}

/* Plays the two sequences at zPointer on a pair of voices. */
static void play_on_two_voices(void)
{
    u8 track = LAST_TRACK - 2;
    u8 slot, voices, voice;
    int part;

    wr8(zVoiceBit, LAST_TRACK_BIT >> 1);
    slot = FindPlayingEffect(&track);
    if (slot == EFFECT_LEFT_ALONE)
        return;
    if (slot == 0) {
        if (rd8(zEffectVoices) >= ALL_BUT_ONE)
            return;
        wr8(zVoiceBit, LAST_TRACK_BIT >> 1);
        track = LAST_TRACK - 2;
        for (;;) {
            voice = rd8(zVoiceBit);
            if (!(voice & rd8(zEffectVoices))) {
                voice = (u8)(rd8(zVoiceBit) << 1);
                if (!(voice & rd8(zEffectVoices)))
                    break;
            }
            track -= 2;
            if (shift_down(zVoiceBit) == 1)
                return;
        }
    } else if (track != FIRST_EFFECT_TRACK) {
        (void)shift_down(zVoiceBit);
        track -= 2;
    }

    voices = rd8(zVoiceBit);
    (void)shift_up(zVoiceBit);
    voices |= rd8(zVoiceBit);
    take_voices(voices);
    track += 2;
    voice = rd8(zParam1);
    wr8(vVoiceEffect + voice_of(track), voice);
    wr8(vVoiceEffect - 1 + voice_of(track), voice);
    PrepareEffectPan();
    for (part = 1; part >= 0; part--) {
        wr8(zTrackPos + 1 + track, rd8((u16)(rd16(zPointer) + 2 * part + 1)));
        wr8(zTrackPos + track, rd8((u16)(rd16(zPointer) + 2 * part)));
        ResetTrack(track);
        (void)increase(zTrackWait + track);
        set_levels(track);
        SetInstrument(track, EFFECT_INSTRUMENT);
        track -= 2;
        (void)shift_down(zVoiceBit);
    }
}

/*
 * @routine SPC:0E10 PlayEffect
 * WHAT IT DOES: Command 2: plays one of the game's effects.
 * HOW: EffectTracks gives the effect's two addresses. With one of them, its high byte
 * not 0, the effect plays on one voice. With two it needs two voices side by side, the
 * second sequence on the upper: the pair that ends at the voice it is found playing on,
 * else the uppermost free pair; without one it is not played. The voices leave whatever
 * they did, their volume and pan are set, and the first event comes after two ticks,
 * when the key off has been heard. An effect of two voices found on voice 7 is looked
 * for from voice 6 down, so the bit of the voice is shifted out on the way round: it
 * starts again with no voice keyed off or marked as taken, an original bug by which a
 * voice of the pair that had ended already stays silent.
 * WAITS: no.
 * Entry: zParam1 the effect; zParam2 its pan fade's time in the upper half and whether
 * to start it again if it plays already in the lower; zParam3 the pan it starts at and
 * the pan it goes to, a half each. Exit: nothing kept.
 */
void PlayEffect(void)
{
    u16 address;
    u8 which;

    copy8(zPointer, zParam1);
    wr8(zPointer + 1, 0);
    double16(zPointer);
    double16(zPointer);
    address = (u16)(EffectTracks + rd16(zPointer));
    wr16(zPointer, address);
    if (rd8((u16)(rd16(zPointer) + 1)) == 0) {
        if (rd8((u16)(rd16(zPointer) + 3)) == 0)
            return;
        which = 2;
    } else {
        if (rd8((u16)(rd16(zPointer) + 3)) != 0) {
            play_on_two_voices();
            return;
        }
        which = 0;
    }
    wr8(zSoundStart, rd8((u16)(rd16(zPointer) + which)));
    wr8(zSoundStart + 1, rd8((u16)(rd16(zPointer) + which + 1)));
    PlayOnOneVoice();
}

/*
 * @routine SPC:0EF6 PlaySystemSound
 * WHAT IT DOES: Commands $10 to $1F: plays one of the sounds the driver brings with it.
 * HOW: SystemSounds gives its sequence; only the first three are there. It is played as
 * effect $FE, always started again and in the middle, so that one system sound takes the
 * voice of the one before. Falls into PlayOnOneVoice.
 * WAITS: no.
 * Entry: X the command. Exit: nothing kept.
 */
void PlaySystemSound(u8 command)
{
    u8 entry = (u8)((command & 0x0F) << 1);
    u8 high = rd8(SystemSounds + 1 + entry);

    if (high == 0)
        return;
    wr8(zSoundStart + 1, high);
    copy8(zSoundStart, SystemSounds + entry);
    wr8(zParam1, SYSTEM_SOUND);
    wr8(zParam2, RESTART_BITS);
    wr8(zParam3, SYSTEM_SOUND_PAN);
    PlayOnOneVoice();
}

/*
 * @routine SPC:0F11 PlayOnOneVoice
 * WHAT IT DOES: Plays an effect that needs one voice.
 * HOW: Takes the voice it is playing on already, else the uppermost that no effect has;
 * if all are taken it is not played. The rest is as for two voices.
 * WAITS: no.
 * Entry: zSoundStart the sequence, zParam1 to zParam3 as for PlayEffect. Exit: nothing
 * kept.
 */
void PlayOnOneVoice(void)
{
    u8 track = LAST_TRACK;
    u8 slot, voice;

    wr8(zVoiceBit, LAST_TRACK_BIT);
    slot = FindPlayingEffect(&track);
    if (slot == EFFECT_LEFT_ALONE)
        return;
    if (slot == 0) {
        if (rd8(zEffectVoices) == ALL)
            return;
        wr8(zVoiceBit, LAST_TRACK_BIT);
        track = LAST_TRACK;
        for (;;) {
            voice = rd8(zVoiceBit);
            if (!(voice & rd8(zEffectVoices)))
                break;
            track -= 2;
            (void)shift_down(zVoiceBit);
        }
    }

    take_voices(rd8(zVoiceBit));
    copy8(vVoiceEffect + voice_of(track), zParam1);
    PrepareEffectPan();
    wr16(zTrackPos + track, rd16(zSoundStart));
    ResetTrack(track);
    (void)increase(zTrackWait + track);
    SetInstrument(track, EFFECT_INSTRUMENT);
    set_levels(track);
}

/*
 * @routine SPC:0F91 PrepareEffectPan
 * WHAT IT DOES: Makes an effect's pan and its fade out of the command's bytes.
 * HOW: The third byte's upper half is the pan it starts at and its lower half the one it
 * goes to, in sixteenths; 0 stands for the middle. The second byte's upper half is the
 * time, in sixteens of ticks. The way over the time is the step, in 1/256.
 * WAITS: no.
 * Entry: zParam2, zParam3. Exit: zParam3 the pan to start at, zParam2 the ticks, and,
 * if there are any, zCommand and zParam1 the step.
 */
void PrepareEffectPan(void)
{
    u8 pan, target, ticks;
    Division whole, part;

    pan = (u8)(rd8(zParam3) << 4);
    wr8(zParam1, pan != 0 ? pan : MIDDLE);
    if (keep_bits(zParam3, 0xF0) == 0)
        set_bits(zParam3, MIDDLE);
    (void)keep_bits(zParam2, 0xF0);

    pan = rd8(zParam3);
    target = rd8(zParam1);
    ticks = rd8(zParam2);
    if (ticks == 0)
        return;
    whole = divide(pan >= target ? pan - target : target - pan, ticks);
    wr8(zParam1, whole.quotient);
    part = divide(word(0, whole.remainder), ticks);
    wr8(zCommand, part.quotient);
    if (pan >= target)
        negate16(zCommand);
}

/*
 * @routine SPC:0FCE FindPlayingEffect
 * WHAT IT DOES: Looks whether an effect that is asked for is playing already.
 * HOW: Looks through vVoiceEffect from the top. If it plays and the command does not ask
 * for a new start, two pops drop the return address and the command is over. Else X and
 * zVoiceBit are counted down together from where the caller starts to the voice found.
 * WAITS: no.
 * Entry: X the last track the caller may use, zVoiceBit its voice, zParam1 the effect,
 * zParam2. Exit: Y 0 if it does not play, else its voice's number plus one, X its track
 * and zVoiceBit its voice. The C hands back Y, or EFFECT_LEFT_ALONE when the original
 * returns to its caller's caller.
 */
u8 FindPlayingEffect(u8 *track)
{
    u8 effect = rd8(zParam1);
    u8 slot;

    for (slot = 8; slot != 0; slot--)
        if (rd8(vVoiceEffect - 1 + slot) == effect)
            break;
    if (slot == 0)
        return 0;
    if ((rd8(zParam2) & RESTART_BITS) == 0)
        return EFFECT_LEFT_ALONE;
    wr8(zTemp, slot);
    (void)decrease(zTemp);
    (void)shift_up(zTemp);
    set_bits(zTemp, FIRST_EFFECT_TRACK);
    while (rd8(zTemp) != *track) {
        (void)shift_down(zVoiceBit);
        *track -= 2;
    }
    return slot;
}
