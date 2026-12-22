/* The commands of the animation scripts. Each is an odd byte in a script, with what it needs after it. */
#include "som.h"

enum {
    HERO_RECORDS = 0xE000,
    MIRROR_ACROSS = 0x0040,     /* in an actor's look: the picture is turned over from left to right */
    MIRROR_DOWN = 0x0080,       /* and upside down */
    PULSING = 0x0006            /* in an actor's flags: drawn every second frame, and whose turn it is */
};

/* Where the script's byte at an offset lies. */
static u32 script(u16 at)
{
    return rd24(actor_script) + at;
}

/* The record of the character the actor is after. */
static u16 target_hero(u16 self)
{
    return (u16)(((rd16(actor_nearest_hero + self) & 0x00FF) << 9) + HERO_RECORDS);
}

/*
 * @routine C2:1462 AnimationTurnAcross
 * WHAT IT DOES: Command $01: turns the actor's picture over from left to right, or back.
 * HOW: Turns bit 6 of its look over.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationTurnAcross(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_look + self, rd16(actor_look + self) ^ MIRROR_ACROSS);
    return self;
}

/*
 * @routine C2:146E AnimationTurnDown
 * WHAT IT DOES: Command $03: turns the actor's picture upside down, or back.
 * HOW: Turns bit 7 of its look over.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationTurnDown(void)
{
    u16 self = rd16(actor_now);

    wr16(actor_look + self, rd16(actor_look + self) ^ MIRROR_DOWN);
    return self;
}

/*
 * @routine C2:147A AnimationPlainAcross
 * WHAT IT DOES: Command $05: shows the actor's picture as it is drawn from left to right.
 * HOW: Clears bit 6 of its look.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationPlainAcross(void)
{
    u16 self = rd16(actor_now);

    clear16(actor_look + self, MIRROR_ACROSS);
    return self;
}

/*
 * @routine C2:1486 AnimationPlainDown
 * WHAT IT DOES: Command $09: shows the actor's picture the right way up.
 * HOW: Clears bit 7 of its look.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationPlainDown(void)
{
    u16 self = rd16(actor_now);

    clear16(actor_look + self, MIRROR_DOWN);
    return self;
}

/*
 * @routine C2:1492 AnimationMirrorAcross
 * WHAT IT DOES: Command $07: shows the actor's picture turned over from left to right.
 * HOW: Sets bit 6 of its look.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationMirrorAcross(void)
{
    u16 self = rd16(actor_now);

    set16(actor_look + self, MIRROR_ACROSS);
    return self;
}

/*
 * @routine C2:149E AnimationMirrorDown
 * WHAT IT DOES: Command $0B: shows the actor's picture upside down.
 * HOW: Sets bit 7 of its look.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationMirrorDown(void)
{
    u16 self = rd16(actor_now);

    set16(actor_look + self, MIRROR_DOWN);
    return self;
}

/* Reads a signed byte of the script to `place`, and turns its sign over if the look has the bit. */
static void read_step(u32 place, u16 at, u16 self, u8 mirror)
{
    wr8(place, rd8(script(at)));
    if (rd8(actor_look + self) & mirror) {
        wr8(place, (u8)-rd8(place));
    }
}

/* Moves the actor by a step along one axis. If it is barred there the step is taken back; true then. */
static bool step_is_barred(u16 *self, u32 place, u32 step)
{
    struct r_x16_c barred;
    u16 way = rd16(step);
    u16 now;

    wr16(place + *self, (u16)(way + rd16(place + *self)));
    barred = ActorTouchesWall(*self);
    if (!barred.c) {
        barred = ActorTouchesHero(barred.x);
    }
    *self = barred.x;
    if (!barred.c) {
        return false;
    }
    now = rd16(place + *self);
    wr16(place + *self, (u16)(now - rd16(step)));
    return true;
}

/*
 * @routine C2:14AA AnimationMove
 * WHAT IT DOES: Command $0D: moves the actor by a number of dots across and down, unless something bars it.
 * HOW: Two signed bytes, across and down, each turned over with the picture. Each way is tried by itself;
 * where a wall or a character stands the step is taken back and the actor slips a little along it instead.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
 */
struct r_x16_y16 AnimationMove(u16 at)
{
    u16 self;

    wr8(picture_scratch_1 + 1, 0);
    wr8(picture_scratch_2 + 1, 0);
    self = rd16(actor_now);
    read_step(picture_scratch_1, at, self, MIRROR_ACROSS);
    at++;
    read_step(picture_scratch_2, at, self, MIRROR_DOWN);
    if (rd8(picture_scratch_1) & 0x80) {
        wr8(picture_scratch_1 + 1, 0xFF);
    }
    if (rd8(picture_scratch_2) & 0x80) {
        wr8(picture_scratch_2 + 1, 0xFF);
    }
    at++;
    if (step_is_barred(&self, actor_map_x, picture_scratch_1)) {
        self = ActorSlideDown(self);
    }
    if (step_is_barred(&self, actor_map_y, picture_scratch_2)) {
        self = ActorSlideAcross(self);
    }
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:17E4 AnimationNothing
 * WHAT IT DOES: Command $0F: does nothing.
 * HOW: Only hands the actor's record back.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationNothing(void)
{
    return rd16(actor_now);
}

/*
 * @routine C2:17E7 AnimationGoTo
 * WHAT IT DOES: Command $11: goes on at another place of the script.
 * HOW: The word after it is the offset; it is noted in the record too.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the new offset.
 */
struct r_x16_y16 AnimationGoTo(u16 at)
{
    u16 self = rd16(actor_now);

    at = rd16(script(at));
    wr16(actor_animation_at + self, at);
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:17F0 AnimationSetNumber
 * WHAT IT DOES: Command $13: puts a word into one of the numbers the actor keeps for itself.
 * HOW: The first word is an offset from $B0 of the record, the second the value.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the two words.
 */
struct r_x16_y16 AnimationSetNumber(u16 at)
{
    u16 place = rd16(script(at));

    place = (u16)(place + rd16(actor_now));
    at += 2;
    wr16(actor_owner + place, rd16(script(at)));
    at += 2;
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * @routine C2:1802 AnimationChange
 * WHAT IT DOES: Command $15: goes over to another animation, from its start.
 * HOW: Notes the number in the record and takes that script's address from the table.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and offset 0.
 */
struct r_x16_y16 AnimationChange(u16 at)
{
    u16 self = rd16(actor_now);
    u16 animation = rd16(script(at));

    wr16(actor_animation + self, animation);
    wr16(actor_animation_at + self, 0);
    wr16(actor_script, rd16(animation_scripts + (u16)(animation * 2)));
    return (struct r_x16_y16){ rd16(actor_now), 0 };
}

/*
 * @routine C2:181A AnimationSound
 * WHAT IT DOES: Command $17: plays a sound.
 * HOW: Of the word after it the low byte is the sound's number.
 * WAITS: as the sound program's routine does.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
 */
struct r_x16_y16 AnimationSound(u16 at)
{
    SoundActorEffect((u8)rd16(script(at)), 0x000F);
    at += 2;
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * @routine C2:1827 AnimationSetBank
 * WHAT IT DOES: Command $19: sets the bank the actor's pictures are read from.
 * HOW: One byte, into the third byte of the picture's address in the record.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the byte.
 */
struct r_x16_y16 AnimationSetBank(u16 at)
{
    u16 self = rd16(actor_now);
    u16 bank = rd16(script(at));

    at++;
    wr8(actor_picture + 2 + self, (u8)bank);
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:1834 AnimationRepeat
 * WHAT IT DOES: Command $1B: begins the animation again.
 * HOW: Hands back offset 0.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record and offset 0.
 */
struct r_x16_y16 AnimationRepeat(void)
{
    return (struct r_x16_y16){ rd16(actor_now), 0 };
}

/*
 * @routine C2:183A AnimationHeroPose
 * WHAT IT DOES: Command $1D: gives the character the actor is after a number for the byte at $E5 of the
 * second half of his record.
 * HOW: Left out if one of the bits $C568 of his condition is set or the byte at $60 of his record is not 0.
 * The number is one byte.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the byte.
 */
struct r_x16_y16 AnimationHeroPose(u16 at)
{
    u16 hero = target_hero(rd16(actor_now));

    if (!(rd16(actor_conditions + hero) & 0xC568) && !(rd16(actor_effect + hero) & 0x00FF)) {
        wr8(actor_act_wanted + hero, (u8)rd16(script(at)));
    }
    at++;
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * Reads two signed bytes of the script into the words at actor_scratch_3 and actor_scratch_4. The high bytes must be 0
 * before.
 */
static void read_offsets(u16 at)
{
    u8 way = rd8(script(at));

    wr8(actor_scratch_3, way);
    if (way & 0x80) {
        wr8(actor_scratch_3 + 1, 0xFF);
    }
    at++;
    way = rd8(script(at));
    wr8(actor_scratch_4, way);
    if (way & 0x80) {
        wr8(actor_scratch_4 + 1, 0xFF);
    }
}

/* Turns the two offsets over as the actor's picture is turned. */
static void mirror_offsets(u16 self)
{
    if (rd16(actor_look + self) & MIRROR_ACROSS) {
        wr16(actor_scratch_3, (u16)-rd16(actor_scratch_3));
    }
    if (rd16(actor_look + self) & MIRROR_DOWN) {
        wr16(actor_scratch_4, (u16)-rd16(actor_scratch_4));
    }
}

/* The sum of two words. */
static u16 sum(u32 a, u32 b)
{
    u16 first = rd16(a);

    return (u16)(first + rd16(b));
}

/*
 * @routine C2:186C AnimationPlaceHero
 * WHAT IT DOES: Command $1F: puts the character the actor is after at a place seen from the actor, as when
 * it holds him.
 * HOW: Two signed bytes, across and down from the actor's place, turned over with the picture.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
 */
struct r_x16_y16 AnimationPlaceHero(u16 at)
{
    u16 self = rd16(actor_now);
    u16 hero;

    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    wr8(actor_scratch_3 + 1, 0);
    wr8(actor_scratch_4 + 1, 0);
    read_offsets(at);
    at += 2;
    mirror_offsets(self);
    hero = target_hero(self);
    wr16(hero_x + hero, sum(actor_scratch_1, actor_scratch_3));
    wr16(hero_y + hero, sum(actor_scratch_2, actor_scratch_4));
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/* Five times a byte of the script, in 8 bits: four times the number read there before, and the byte again. */
static u8 five_times(u8 number, u16 at)
{
    return (u8)(number * 4 + rd8(script(at)));
}

/*
 * @routine C2:18D6 AnimationHeroPush
 * WHAT IT DOES: Command $21: writes two bytes at $40 and $41 of the record of the character the actor is
 * after, five times the second at $0A, and stops his two speeds.
 * HOW: Two bytes follow; the second is used twice.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
 */
struct r_x16_y16 AnimationHeroPush(u16 at)
{
    u16 hero = target_hero(rd16(actor_now));
    u8 number;

    wr8(actor_speed_y + hero, rd8(script(at)));
    at++;
    number = rd8(script(at));
    wr8(actor_speed_y + 1 + hero, number);
    wr8(hero_stun + hero, five_times(number, at));
    at++;
    wr8(hero_speed_x + hero, 0);
    wr8(hero_speed_y + hero, 0);
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * @routine C2:1906 AnimationHeroSpeed
 * WHAT IT DOES: Command $23: gives the character the actor is after two speeds, across and down, and writes
 * five times a third number at $0A of his record.
 * HOW: Three bytes follow. The speeds are not turned over with the picture.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the three bytes.
 */
struct r_x16_y16 AnimationHeroSpeed(u16 at)
{
    u16 hero = target_hero(rd16(actor_now));
    u8 number;

    wr8(hero_speed_x + hero, rd8(script(at)));
    at++;
    wr8(hero_speed_y + hero, rd8(script(at)));
    at++;
    number = rd8(script(at));
    wr8(hero_stun + hero, five_times(number, at));
    at++;
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/* Makes a new actor that plays an animation at the place worked out before. */
static void make_companion(u16 look)
{
    u16 made = ActorMake(at_ActorCarriedUpdate, look).x;

    wr16(actor_animation + made, rd16(actor_scratch_2));
    wr16(actor_map_x + made, rd16(actor_scratch_6));
    wr16(actor_map_y + made, rd16(actor_scratch_7));
    wr16(actor_altitude + made, rd16(actor_scratch_5));
    wr16(actor_owner + made, rd16(actor_scratch_8));
    wr16(actor_script_place + made, rd16(actor_scratch_3));
    wr16(actor_start_routine + made, rd16(actor_scratch_4));
}

/*
 * @routine C2:1933 AnimationAddActor
 * WHAT IT DOES: Command $25: puts another actor beside this one that only plays an animation.
 * HOW: A word, its animation, and two signed bytes, where it stands seen from the actor. Its look is taken
 * from the actor's with some bits changed. It gets the height of the actor, the actor's record and the two
 * offsets. Whether there was room for one is not looked at: with all records in use the numbers are written
 * to places between $34 and $BE of the first page of memory.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the four bytes.
 */
struct r_x16_y16 AnimationAddActor(u16 at)
{
    struct r_x16_y16 next;

    wr16(actor_scratch_3 + 1, 0);
    wr16(actor_scratch_4 + 1, 0);
    wr16(actor_scratch_2, rd16(script(at)));
    at += 2;
    next = AnimationReadPlace(at);
    make_companion((rd16(actor_look + next.x) & 0x88E7) | 0x0220);
    return (struct r_x16_y16){ rd16(actor_now), next.y };
}

/*
 * @routine C2:1978 AnimationReadPlace
 * WHAT IT DOES: Reads a place seen from the actor out of the script and works out where on the map it is.
 * HOW: Two signed bytes, across and down, turned over with the picture and added to the actor's place. The
 * actor's height and its record are put down beside them.
 * WAITS: no.
 * Entry: at, the offset in the script; the words at (actor_scratch_3 + 1) and (actor_scratch_4 + 1) cleared. Exit: the actor's
 * record and the offset after the two bytes.
 */
struct r_x16_y16 AnimationReadPlace(u16 at)
{
    u16 self;

    read_offsets(at);
    at += 2;
    self = rd16(actor_now);
    mirror_offsets(self);
    wr16(actor_scratch_6, sum(actor_map_x + self, actor_scratch_3));
    wr16(actor_scratch_7, sum(actor_map_y + self, actor_scratch_4));
    wr16(actor_scratch_5, rd16(actor_altitude + self));
    wr16(actor_scratch_8, self);
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:19CE AnimationClearLayer
 * WHAT IT DOES: Command $27: fills the map layer an actor is drawn on, $400 bytes from 7F:BC00, with one
 * value.
 * HOW: Channel 7 copies a fixed byte of the program, the one before the routine at C2:0D53, into work RAM.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void AnimationClearLayer(void)
{
    wr16(WMADDL, 0xBC00);
    wr16(A1T7L, VER(0x0D52, 0x0D27));
    wr16(DAS7L, 0x0400);
    wr8(WMADDH, 0x01);
    wr8(DMAP7, 0x08);
    wr8(BBAD7, 0x80);
    wr8(A1B7, 0xC2);
    wr8(MDMAEN, 0x80);
}

/*
 * @routine C2:1A06 AnimationFlickerOn
 * WHAT IT DOES: Command $29: lets the actor flicker.
 * HOW: Sets bit 2 of its flags, with which it is drawn only every second frame.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationFlickerOn(void)
{
    u16 self = rd16(actor_now);

    set16(actor_flags + self, 0x0004);
    return self;
}

/*
 * @routine C2:1A12 AnimationFlickerOff
 * WHAT IT DOES: Command $2B: ends the actor's flickering.
 * HOW: Clears bits 1 and 2 of its flags.
 * WAITS: no.
 * Entry: nothing. Exit: the actor's record.
 */
u16 AnimationFlickerOff(void)
{
    u16 self = rd16(actor_now);

    clear16(actor_flags + self, PULSING);
    return self;
}

/*
 * @routine C2:1A1E AnimationEvent
 * WHAT IT DOES: Command $2D: starts an event.
 * HOW: The word after it is the event's number.
 * WAITS: as the event's start does.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
 */
struct r_x16_y16 AnimationEvent(u16 at)
{
    (void)ActorAskForMessage(rd16(script(at)));
    at += 2;
    return (struct r_x16_y16){ rd16(actor_now), at };
}

/*
 * @routine C2:1A2A AnimationSetLine
 * WHAT IT DOES: Command $2F: sets the line by which it is decided who is drawn in front of the actor.
 * HOW: One word, into the record's place from the top on the screen. It stays only for an actor with bit 5 of
 * its look, whose line is not worked out anew when it is drawn.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the word.
 */
struct r_x16_y16 AnimationSetLine(u16 at)
{
    u16 line = rd16(script(at));
    u16 self = rd16(actor_now);

    at += 2;
    wr16(actor_screen_y + self, line);
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:1A34 AnimationShiftPicture
 * WHAT IT DOES: Command $31: moves the actor's picture against its place.
 * HOW: Two bytes, across and down, kept in the record and added to each sprite.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the two bytes.
 */
struct r_x16_y16 AnimationShiftPicture(u16 at)
{
    u16 shift = rd16(script(at));
    u16 self = rd16(actor_now);

    wr16(actor_picture_shift + self, shift);
    at += 2;
    return (struct r_x16_y16){ self, at };
}

/*
 * @routine C2:1A3E AnimationAddActorAs
 * WHAT IT DOES: Command $33: puts another actor beside this one that only plays an animation, with a look of
 * its own.
 * HOW: As command $25, but a word with the look follows the animation's number.
 * WAITS: no.
 * Entry: at, the offset in the script. Exit: the actor's record and the offset after the six bytes.
 */
struct r_x16_y16 AnimationAddActorAs(u16 at)
{
    struct r_x16_y16 next;

    wr16(actor_scratch_3 + 1, 0);
    wr16(actor_scratch_4 + 1, 0);
    wr16(actor_scratch_2, rd16(script(at)));
    at += 2;
    wr16(aim_step_x_part, rd16(script(at)));
    at += 2;
    next = AnimationReadPlace(at);
    make_companion(rd16(aim_step_x_part));
    return (struct r_x16_y16){ rd16(actor_now), next.y };
}
