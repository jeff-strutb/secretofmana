/*
 * voices.c: what a voice sounds like between its notes: volume, pan and
 * pitch as fades, slides, vibrato, tremolo and pan loops move them.
 */
#include "driver.h"

enum {
    SWING_SCALE = 15,                   /* a full vibrato is 15/256 of the pitch */
    EFFECT_SCALE = 0x90                 /* effects play at 9/16 of their volume */
};

/* One tick of a volume or pan fade; time is its counter's address. */
static void step_fade(u16 time, u16 level, u16 step)
{
    u8 left = rd8(time);
    u8 before;
    u16 sum;

    if (left == 0)
        return;
    wr8(time, left - 1);
    copy16(zTemp, level);
    sum = rd16_high_first(step);
    sum += rd16(zTemp);
    wr8(level, low_byte(sum));
    before = rd8((u16)(level + 1));
    wr8((u16)(level + 1), high_byte(sum));
    if (high_byte(sum) != before)
        set_bits(zVolumeChanged, rd8(zVoiceBit));
}

/* One tick of a pitch slide. */
static void step_slide(u8 track)
{
    u8 left;
    u16 pitch;

    copy16(zTemp, vSlideStep + track);
    if (rd16(zTemp) == 0)
        return;
    left = rd8(vSlideTime + track) - 1;
    if (left == 0) {
        wr8(vSlideStep + track, 0);
        wr8(vSlideStep + 1 + track, 0);
    }
    wr8(vSlideTime + track, left);
    pitch = rd16_high_first(vPitch + track);
    pitch += rd16(zTemp);
    wr16(vPitch + track, pitch);
    set_bits(zPitchChanged, rd8(zVoiceBit));
}

/* One tick of the pan loop, which stops at either end and turns round when its time is up. */
static void step_pan_loop(u8 track)
{
    u8 before, high, left;
    u16 level;

    if (rd8(vPanLoopDepth + track) == 0)
        return;
    copy16(zTemp, vPanLoopStep + track);
    before = rd8(vPanLoopLevel + 1 + track);
    wr8(zTemp + 2, before);
    level = word(rd8(vPanLoopLevel + track), before);
    level += rd16(zTemp);
    wr8(vPanLoopLevel + track, low_byte(level));
    high = high_byte(level);
    if (rd8(zTemp + 1) & 0x80) {
        if (rd8(zTemp + 2) & 0x80 && !(high & 0x80))
            high = 0x80;
    } else {
        if (!(rd8(zTemp + 2) & 0x80) && high & 0x80)
            high = 0x7F;
    }
    before = rd8(vPanLoopLevel + 1 + track);
    wr8(vPanLoopLevel + 1 + track, high);
    if (high != before)
        set_bits(zVolumeChanged, rd8(zVoiceBit));

    left = rd8(vPanLoopTimer + track) - 1;
    if (left == 0) {
        negate16(zTemp);
        copy16(vPanLoopStep + track, zTemp);
        left = rd8(vPanLoopRate + track);
    }
    wr8(vPanLoopTimer + track, left);
}

/*
 * @routine SPC:09DF StepTrackFades
 * WHAT IT DOES: One tick of everything that moves in a track by itself: volume and pan
 * fades, the pitch slide, the pan loop.
 * HOW: A fade adds its step while it has ticks left, and marks the voice only when the
 * high byte changes. The slide adds its step to the pitch and clears it when its time is
 * up. The pan loop's level stops at $7F and $80, and its step is negated every time its
 * timer runs out.
 * WAITS: no.
 * Entry: X the track, zVoiceBit its voice. Exit: X kept.
 */
void StepTrackFades(u8 track)
{
    step_fade(vVolumeFadeTime + track, vVolume + track, vVolumeStep + track);
    step_fade(vPanFadeTime + track, vPan + track, vPanStep + track);
    step_slide(track);
    step_pan_loop(track);
}

/* What a vibrato adds to the pitch: 15/256 of it times how far the swing is out. */
static u16 swing_in_pitch(u8 track, u8 swing)
{
    u8 far = (u8)(swing << 1);
    u16 full, part;

    full = (u16)(rd8(vPitch + 1 + track) * SWING_SCALE);
    wr16(zTemp + 2, full);
    full = scale(rd8(vPitch + track), SWING_SCALE);
    full += rd16(zTemp + 2);
    wr8(zTemp + 2, low_byte(full));
    wr16(zTemp + 4, (u16)(high_byte(full) * far));
    part = scale(rd8(zTemp + 2), far);
    part += rd16(zTemp + 4);
    if (swing & 0x80) {
        wr8(zTemp + 4, (u8)~low_byte(part));
        wr8(zTemp + 5, (u8)~high_byte(part));
        (void)increase16(zTemp + 4);
        part = rd16(zTemp + 4);
    }
    return part;
}

/* One tick of the vibrato. */
static void step_vibrato(u8 track)
{
    u8 depth = rd8(vVibratoDepth + track);
    u8 left;

    if (depth == 0 || rd8(vVibratoDelayLeft + track) != 0)
        return;
    left = rd8(vVibratoTimer + track) - 1;
    if (left == 0) {
        u8 swing;
        u16 part = 0;

        wr16(zTemp, word(rd8(vVibratoGrowth + track), depth));
        copy8(zTemp + 2, vVibratoSwing + track);
        swing = TurnLfo(depth);
        wr8(vVibratoSwing + track, swing);
        if ((u8)(swing << 1) != 0) {
            copy8(vVibratoGrowth + track, zTemp);
            part = swing_in_pitch(track, swing);
        }
        wr16(vVibratoPitch + track, part);
        set_bits(zPitchChanged, rd8(zVoiceBit));
        left = rd8(vVibratoRate + track);
    }
    wr8(vVibratoTimer + track, left);
}

/* One tick of the tremolo. */
static void step_tremolo(u8 track)
{
    u8 depth = rd8(vTremoloDepth + track);
    u8 left;

    if (depth == 0 || rd8(vTremoloDelayLeft + track) != 0)
        return;
    left = rd8(vTremoloTimer + track) - 1;
    if (left == 0) {
        u8 swing;

        wr16(zTemp, word(rd8(vTremoloGrowth + track), depth));
        copy8(zTemp + 2, vTremoloSwing + track);
        swing = TurnLfo(depth);
        wr8(vTremoloSwing + track, swing);
        wr8(vTremoloLevel + track, swing);
        copy8(vTremoloGrowth + track, zTemp);
        set_bits(zVolumeChanged, rd8(zVoiceBit));
        left = rd8(vTremoloRate + track);
    }
    wr8(vTremoloTimer + track, left);
}

/* Where a voice stands as the left side's share: the pan and its loop, turned round;
   the middle in mono. */
static void work_out_pan(u8 track)
{
    u16 pan;

    wr8(zTemp + 2, MIDDLE);
    if (rd8(zFlags) & FLAG_MONO)
        return;
    pan = rd8(vPan + 1 + track);
    pan += rd8(vPanLoopLevel + 1 + track);
    if (rd8(vPanLoopLevel + 1 + track) & 0x80)
        pan = pan > 0xFF ? pan : 0;
    else
        pan = pan > 0xFF ? 0xFF : pan;
    wr8(zTemp + 2, (u8)~pan);
}

/* How loud a voice is: its volume, its tremolo, and the volumes over it. */
static u8 work_out_volume(u8 track)
{
    u8 volume = rd8(vVolume + 1 + track);
    u8 tremolo, far, full;

    wr8(zTemp + 3, volume);
    tremolo = rd8(vTremoloLevel + track);
    far = (u8)(tremolo << 1);
    if (far != 0) {
        if (tremolo & 0x80) {
            volume = scale(volume, (u8)-far);
        } else {
            u16 sum = scale(volume, far);

            sum += rd8(zTemp + 3);
            volume = sum > 0xFF ? 0xFF : (u8)sum;
        }
    }
    if (track >= FIRST_EFFECT_TRACK)
        return scale(volume, EFFECT_SCALE);
    volume = scale(volume, rd8(zMusicVolume + 1));
    full = rd8(vFullVolumeInstrument);
    if (full == rd8(zInstrument + track))
        return volume;
    return scale(volume, rd8(zSongVolume));
}

/* A voice's volume, left and right. zTemp is twice the voice's number, where its
   pair starts in zVoiceLevels, and zTemp + 1 its first DSP register. */
static void write_volume(u8 track)
{
    u8 side, volume, at;

    work_out_pan(track);
    wr8(zTemp + 3, work_out_volume(track));
    if (track >= FIRST_EFFECT_TRACK) {
        bool swapped = rd8(zFlags) & FLAG_SWAPPED;

        put_bit(zTemp, 1, swapped);
    }
    side = rd8(zTemp + 2);
    do {
        volume = scale(rd8(zTemp + 3), side);
        at = rd8(zVoiceBit);
        if (at & rd8(zMutedVoices))
            volume = 0;
        at = rd8(zTemp);
        wr8(zVoiceLevels + at, volume);
        at = rd8(zTemp + 1);
        if (track >= FIRST_EFFECT_TRACK && rd8(zFlags) & FLAG_SWAPPED)
            at ^= 1;
        wr8(DSP_ADDRESS, at);
        wr8(DSP_DATA, volume >> 1);
        side = (u8)~rd8(zTemp + 2);
        flip_bits(zTemp, 1);
        (void)increase(zTemp + 1);
    } while (!(rd8(zTemp + 1) & DSP_PITCH));
}

/* A voice's pitch: the note's with its vibrato, and for music the S-CPU's ratio. */
static void write_pitch(u8 track)
{
    u16 pitch, part;
    u8 ratio, at;

    copy16(zTemp + 2, vPitch + track);
    pitch = rd16_high_first(vVibratoPitch + track);
    pitch += rd16(zTemp + 2);
    wr16(zTemp + 2, pitch);
    if (track < FIRST_EFFECT_TRACK) {
        ratio = rd8(zPitchScale + 1) ^ MIDDLE;
        wr16(zTemp + 4, (u16)(high_byte(pitch) * ratio));
        part = scale(rd8(zTemp + 2), ratio);
        part += rd16(zTemp + 4);
        if (ratio & MIDDLE)
            pitch = part;
        else
            pitch = (u16)((part << 1) + rd16(zTemp + 2));
    }
    at = rd8(zTemp + 1);
    wr8(DSP_ADDRESS, at);
    wr8(DSP_DATA, low_byte(pitch));
    wr8(DSP_ADDRESS, at + 1);
    wr8(DSP_DATA, high_byte(pitch));
    (void)rd8(zTrack);                  /* X is the track again */
}

/*
 * @routine SPC:0AC0 UpdateVoice
 * WHAT IT DOES: One timer tick of a sounding voice: moves its vibrato and tremolo, and
 * writes its volume and pitch to the DSP if they changed.
 * HOW: Both run once their delay is over, and jump when their timer runs out: TurnLfo
 * gives the new swing. A vibrato's becomes a part of the note's pitch, 15/256 at most.
 * The volume is the track's with the tremolo: louder up to $FF, or down to a part. Music
 * is scaled by the S-CPU's music volume and, unless it plays the one instrument that is
 * left out, by the song's own; effects by a fixed 9/16. The pan with its loop stops at
 * either side, and mono stands in the middle; left and right get the pan's complement
 * and the pan as fractions, a muted voice 0. zVoiceLevels keeps both and the DSP gets
 * half of each. With SwapEffectSides an effect's two sides change places. The pitch is
 * the note's with its vibrato, and for music the S-CPU's ratio: a half to nearly double.
 * WAITS: no.
 * Entry: X and zTrack the track, zVoiceBit its voice. Exit: X kept.
 */
void UpdateVoice(u8 track)
{
    u8 number = track & 0x0F;
    u8 voice;

    step_vibrato(track);
    step_tremolo(track);
    if (rd16(zVolumeChanged) == 0)
        return;

    wr8(zTemp, number);
    wr8(zTemp + 1, (u8)(number << 3));
    voice = rd8(zVoiceBit);
    if (voice & rd8(zVolumeChanged))
        write_volume(track);
    set_bits(zTemp + 1, DSP_PITCH);
    voice = rd8(zVoiceBit);
    if (voice & rd8(zPitchChanged))
        write_pitch(track);
    voice = rd8(zVoiceBit);
    clear_bits(zVolumeChanged, voice);
    clear_bits(zPitchChanged, voice);
}

/* A part of a swing, but never nothing. */
static u8 at_least_1(u8 far) { return far != 0 ? far : 1; }

/*
 * @routine SPC:0C5E TurnLfo
 * WHAT IT DOES: Turns a vibrato or tremolo over: gives the level it jumps to.
 * HOW: Away from the note it goes back to it, and from the note it goes out by twice the
 * depth plus one, to the side the shape names. The shape for both sides first turns the
 * level it is at over to the other side, and only then goes on to the next. A delayed
 * one grows: its first three ways out are a quarter, a half and three quarters of the
 * depth, a bit of the growth for each.
 * WAITS: no.
 * Entry: Y the depth and shape, zTemp the growth left, zTemp + 1 the depth again, zTemp
 * + 2 the level now. Exit: A the new level: bit 7 below or quieter, the rest how far;
 * zTemp the growth left; X kept.
 */
u8 TurnLfo(u8 depth)
{
    u8 far = (u8)(depth << 1 & 0x7F) | 1;

    if (rd8(zTemp + 1) & 0x80 && rd8(zTemp + 1) & 0x40) {       /* LFO_BOTH */
        if (!(rd8(zTemp + 2) & 0x80))
            return rd8(zTemp + 2) | 0x80;
        wr8(zTemp + 2, 0);
    }
    if (shift_up(zTemp + 2) != 0) {
        far = 0;
    } else if (rd8(zTemp) != 0) {
        if (rd8(zTemp) & 1) {
            clear_bits(zTemp, 1);
            far = at_least_1(far >> 2);
        } else if (rd8(zTemp) & 2) {
            clear_bits(zTemp, 2);
            far = at_least_1(far >> 1);
        } else {
            clear_bits(zTemp, 4);
            wr8(zTemp + 4, far >> 1);
            far >>= 2;
            far = at_least_1(far + rd8(zTemp + 4));
        }
    }
    (void)keep_bits(zTemp + 1, LFO_UP);
    (void)shift_up(zTemp + 1);
    flip_bits(zTemp + 1, 0x80);
    return far | rd8(zTemp + 1);
}
