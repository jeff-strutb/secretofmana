/* Casting a spell: gathering power, letting it go, and what then flies or lands. */
#include "som.h"

enum { FIRST_ENEMY = 0x600, SECOND_ROW = 0x400 };
enum { GATHERS = 0x20, CASTS = 0x80, SHOTS = 0xE0 };   /* kinds of effect in $E060 */
enum { NO_TARGET = 0x80 };                              /* high byte of a target that is not one */

/* What stands in $E118 and $E11A: how far the caster's effect is from him, across and down. */
enum { BEFORE = 0x0018, BEHIND = 0xFFE8 };

/*
 * @routine C1:8707 MagicSpellLetGo
 * WHAT IT DOES: The gathering of power is over and the spell is let go.
 * HOW: With bit 7 of $F1 set the effect is dropped. An enemy's spell sets out at once. A hero first has
 * the casting picture before him: its script is the first word of the spell's record, its tiles, colours
 * and list of frames come from one of eight entries at $D0:2A80, chosen by the low bits of $E177. The
 * first two heroes' records take the low half of the entry's first byte as the row of colours, the third
 * the high half; the second byte is the number of the picture.
 * WAITS: no.
 * Entry: a, the caster's record, y, the carry. Exit: the record, a, y, carry and overflow as they are left;
 * a, y and carry as given when the effect is dropped.
 */
struct r_a16_x16_y16_c_v MagicSpellLetGo(u16 a, u16 who, u16 y, bool c)
{
    enum { COLOUR_ROWS = 0xF0 };

    wr8(object_frame_time + who, 0);
    wr8(object_held_shift + who, 0);
    wr8(object_held_pieces + who, 0);
    u8 halted = rd8(hold_marks);
    if (halted & 0x80) {
        wr8(object_effect + who, 0);
        struct r_a16_x16_y16_c_v end = { a, who, y, c, (halted & 0x40) != 0 };
        return end;
    }
    if (who >= FIRST_ENEMY) {
        return MagicSpellRelease(who);
    }

    wr16(object_now, who);
    (void)MagicPlaceBeforeCaster(who);
    wr8(object_effect + who, CASTS);
    u16 spell = (u16)((rd8(object_cast_spell + who) & 0x7F) << 6);
    wr16(object_effect_script + who, rd16(spell_cast_script + spell));
    u16 look = (u16)((rd16(actor_spell_spirit + who) & 7) << 2);
    wr16(object_held_list + who, rd16(casting_looks + 2 + look));
    u16 colours = rd16(casting_looks + look);
    wr16(scratch_a, colours);            /* its high byte, at $01, is the picture */
    u8 row = LO(colours);
    if (who >= SECOND_ROW) {
        row >>= 4;
    }
    wr8(object_effect_colours + who, row | COLOUR_ROWS);
    return EffectPictureCast(who);
}

/*
 * @routine C1:8775 MagicSpellRelease
 * WHAT IT DOES: Sends a spell from its caster to its targets.
 * HOW: Prepares up to three shots. If the kind of spell has no flight it goes to the targets straight
 * away; else the picture is opened out and colours, list of frames and script are set from the spell's
 * look, and the effect becomes shots on their way.
 * WAITS: no.
 * Entry: the caster's record. Exit: junk in a, the record, y, carry and overflow as they are left.
 */
struct r_a16_x16_y16_c_v MagicSpellRelease(u16 who)
{
    wr16(object_now, who);
    wr8(object_frame_time + who, 0);
    wr8(object_held_pieces + who, 0);
    struct r_a16_x16_c flight = MagicShotsPrepare(who);
    who = flight.x;
    if (!flight.c) {
        return MagicSpellWithoutFlight(flight.a);
    }

    u8 power = rd8(object_cast_power + who);
    u8 spell = rd8(object_cast_spell + who);
    struct r_x16_v opened = EffectPictureOfSpell(W(power, spell), who);
    who = opened.x;
    struct r_a16_c_v look = EffectSpellLookOf(who, opened.v);
    wr8(object_effect_colours + who, rd8(spell_cast_script + look.a));
    wr8(object_effect + who, SHOTS);
    wr16(object_held_list + who, rd16(spell_look_frames + look.a));
    u16 script = rd16(spell_look_flight_script + look.a);
    wr16(object_effect_script + who, script);
    wr16(object_effect_script_start + who, script);
    struct r_a16_y16 loaded = EffectColoursLoad(rd8(object_effect_colours + who), who);
    struct r_a16_x16_y16_c_v end = { loaded.a, who, loaded.y, look.c, look.v };
    return end;
}

/*
 * @routine C1:8898 MagicPlaceBeforeCaster
 * WHAT IT DOES: Puts the effect 24 dots before a caster, whichever way he faces.
 * HOW: By $E010: 0 up, 1 down, bit 7 left, else right. The other direction is cleared.
 * WAITS: no.
 * Entry: the caster's record. Exit: the distance.
 */
u16 MagicPlaceBeforeCaster(u16 who)
{
    u8 facing = rd8(object_facing + who);

    if (facing == 0 || facing == 1) {
        u16 down = facing == 0 ? BEHIND : BEFORE;
        wr16(object_free_y + who, down);
        wr16(object_free_x + who, 0);
        return down;
    }
    u16 across = facing & 0x80 ? BEHIND : BEFORE;
    wr16(object_free_x + who, across);
    wr16(object_free_y + who, 0);
    return across;
}

/*
 * @routine C1:88C7 MagicSpellGather
 * WHAT IT DOES: An actor starts to gather power for its spell.
 * HOW: Not with bit 7 of $F1 set, not for the led hero during an event, not for one out of play and not
 * for one under another effect. $E111 becomes the power, with bit 7 when there is a second or a third
 * target. A hero stops, goes into the common animation $14 and gets the picture for gathering; an
 * enemy only has the place of its effect set.
 * WAITS: no.
 * Entry: a, the caster's record, y. Exit: when nothing is begun a as it came with bit 7 of $F1 set, else
 * its low byte the last one looked at; when something is, the last value worked on. The record, y as it is
 * left, the overflow flag: bit 6 of $F1, or as the unpacker leaves it.
 */
struct r_a16_x16_y16_v MagicSpellGather(u16 a, u16 who, u16 y)
{
    enum { ROW_FIRST_TWO = 0xCE, ROW_THIRD = 0xCF, ANIMATION = 0x94, BUSY = 0x40, ON_SEVERAL = 0x80 };
    struct r_a16_x16_y16_v end = { a, who, y, false };

    wr16(object_now, who);
    u8 halted = rd8(hold_marks);
    end.v = (halted & 0x40) != 0;
    if (halted & 0x80) {
        return end;
    }
    u8 seen = rd8(event_state);
    if (seen != 0 && who == rd16(led_hero)) {
        end.a = W(HI(a), seen);
        return end;
    }
    seen = rd8(object_state + who);
    if (seen == 0 || (seen & 0x80)) {
        end.a = W(HI(a), seen);
        return end;
    }
    seen = rd8(object_effect + who);
    if (seen != 0) {
        end.a = W(HI(a), seen);
        return end;
    }

    wr8(object_cast_power + who, 0);
    u8 others = rd8(actor_spell_targets + 1 + who);
    others |= rd8(actor_spell_targets + 2 + who);
    if (others & 7) {
        wr8(object_cast_power + who, ON_SEVERAL);
    }
    u8 power = rd8(actor_spell_level + who) & 0x0F;
    power |= rd8(object_cast_power + who);
    wr8(object_cast_power + who, power);
    wr8(object_spell_waits + who, 0);

    if (who >= FIRST_ENEMY) {
        end.a = W(HI(MagicPlaceBeforeCaster(who)), GATHERS);
        wr8(object_effect + who, GATHERS);
        end.x = rd16(object_now);
        return end;
    }
    wr8(object_effect_colours + who, who < SECOND_ROW ? ROW_FIRST_TWO : ROW_THIRD);
    wr8(object_deed + who, BUSY);
    wr8(object_animated + who, 0xFF);
    wr8(object_animation + who, ANIMATION);
    wr8(object_speed_x + who, 0);
    wr8(object_speed_y + who, 0);
    wr8(object_rise + who, 0);
    wr8(object_effect + who, GATHERS);
    end.v = EffectPictureGather().v;
    struct r_a16_x16_y16 loaded = EffectColoursOfEffect();
    end.a = loaded.a;
    end.x = rd16(object_now);
    end.y = loaded.y;
    return end;
}

/* The number of a target, 1 for the first record, as the high byte of its record's offset. */
static u8 record_page(u8 number)
{
    return (u8)(((number & 7) - 1) << 1);
}

/*
 * @routine C1:8B82 MagicShotsPrepare
 * WHAT IT DOES: Prepares the up to three shots of a spell in the caster's record.
 * HOW: The shots' records are at $E110, $E120 and $E130: 0 kind, 2 heading, 3 speed, 4 frames to wait, 5
 * top speed, 6 target, 8 and $0A place. They start about the place before the caster. The
 * second and the third target are the first when they are missing. Power 8 sets bit 6 of $F1, which
 * stops all others. Kind 0 and those over 4 have no flight; there a target that comes twice is
 * dropped. Kind 4 is prepared in MagicTrailPrepare. For kinds 1 to 3 the shots leave after 5, 15 and
 * 25 frames, headed away to three sides of the caster; a circle has 256 steps, 0 to the right and $40 down.
 * WAITS: no.
 * Entry: the caster's record. Exit: junk in a, the record, the carry set when there is a flight.
 */
struct r_a16_x16_c MagicShotsPrepare(u16 who)
{
    enum { GREAT = 8, OTHERS_STOP = 0x40, KIND_TRAIL = 4, TOP_SPEED = 0x70 };
    enum { RIGHT = 0x00, DOWN = 0x40, LEFT = 0x80, UP = 0xC0 };

    u16 across = (u16)(rd16(object_free_x + who) + 8);
    wr16(second_shot_x + who, across);
    wr16(third_shot_x + who, (u16)(across - 0x10));
    bool carry = false;
    u16 down = add16(rd16(object_free_y + who), 5, &carry);
    wr16(second_shot_y + who, down);
    down = add16(down, 3, &carry);
    wr16(third_shot_y + who, down);
    wr16(object_free_y + who, (u16)(down - 0x10));
    wr16(object_free_speed_x + who, 0);

    u16 look = EffectSpellLookOf(who, false).a;
    u8 kind = rd8(spell_look_flight_kind + look);
    wr8(shot_kind + who, kind);
    wr8(second_shot_kind + who, kind);
    wr8(third_shot_kind + who, kind);
    if ((rd8(object_cast_power + who) & 0x0F) == GREAT) {
        set8(hold_marks, OTHERS_STOP);
    }

    if (rd8(actor_spell_targets + 1 + who) == 0) {
        wr8(actor_spell_targets + 1 + who, rd8(actor_spell_targets + who));
    }
    if (rd8(actor_spell_targets + 2 + who) == 0) {
        wr8(actor_spell_targets + 2 + who, rd8(actor_spell_targets + who));
    }
    wr8(object_chain_left + who, record_page(rd8(actor_spell_targets + who)));
    wr8(object_chain_shown + who, 0);
    wr8(second_shot_target + 1 + who, record_page(rd8(actor_spell_targets + 1 + who)));
    wr8(second_shot_target + who, 0);
    wr8(third_shot_target + 1 + who, record_page(rd8(actor_spell_targets + 2 + who)));
    wr8(third_shot_target + who, 0);

    struct r_a16_x16_c end = { look, who, false };
    if (kind == KIND_TRAIL) {
        struct r_a16_c trail = MagicTrailPrepare(who);
        end.a = trail.a;
        end.c = trail.c;
        return end;
    }
    if (kind == 0 || kind > KIND_TRAIL) {
        u8 first = rd8(actor_spell_targets + who);
        if (first == rd8(actor_spell_targets + 2 + who)) {
            wr8(third_shot_target + 1 + who, NO_TARGET);
        }
        first = rd8(actor_spell_targets + who);
        if (first == rd8(actor_spell_targets + 1 + who)) {
            wr8(second_shot_target + 1 + who, NO_TARGET);
        }
        return end;
    }

    wr8(object_held_motion + who, 5);
    wr8(second_shot_wait + who, 15);
    wr8(third_shot_wait + who, 25);
    wr8(object_chain_next + who, TOP_SPEED);
    wr8(second_shot_top_speed + who, TOP_SPEED);
    wr8(third_shot_top_speed + who, TOP_SPEED);
    wr8(shot_speed + who, 0);
    wr8(second_shot_speed + who, 0);
    wr8(third_shot_speed + who, 0);

    u8 facing = rd8(object_facing + who);
    u8 headings[3];
    if (facing & 0x80) {
        headings[0] = UP;
        headings[1] = DOWN;
        headings[2] = LEFT;
    } else if (facing == 0) {
        headings[0] = UP;
        headings[1] = RIGHT;
        headings[2] = LEFT;
    } else if (facing == 1) {
        headings[0] = DOWN;
        headings[1] = RIGHT;
        headings[2] = LEFT;
    } else {
        headings[0] = UP;
        headings[1] = RIGHT;
        headings[2] = DOWN;
    }
    wr8(shot_heading + who, headings[0]);
    wr8(second_shot_heading + who, headings[1]);
    wr8(third_shot_heading + who, headings[2]);
    end.c = true;
    return end;
}

/* A spell reaches a target; one that is thrown back goes on to whom it is thrown at. */
static struct r_a16_y16_c_v land_on(u16 a, u16 who, u16 target)
{
    struct r_a16_y16_c_v landed = MagicSpellLand(a, who, target);

    if (landed.c) {
        landed = MagicSpellLandNext(landed.a, who);
    }
    return landed;
}

/*
 * @routine C1:8C96 MagicSpellWithoutFlight
 * WHAT IT DOES: A spell without a flight reaches its targets at once.
 * HOW: Kinds from 8 on have a show of their own first: C0:E328, C1:0038 and C0:E351. Then each target is
 * hit; one that throws the spell back sends it to another. If the caster is among those hit, his part starts
 * here; else a hero under no effect gets his weapon back.
 * WAITS: as the show does.
 * Entry: the high byte of a; the caster's record at $14. Exit: junk in a, the record, y, carry and
 * overflow as the last step leaves them.
 */
struct r_a16_x16_y16_c_v MagicSpellWithoutFlight(u16 a)
{
    enum { FIRST_SHOW = 8 };
    u16 who = rd16(object_now);
    u8 kind = rd8(shot_kind + who);

    a = W(HI(a), kind);
    if (kind >= FIRST_SHOW) {
        ObjectDrawForMenuFar();
        wr16(object_now, who);
        SpriteDoorRunParts(who);
        a = SpriteTableClearFar();
        who = rd16(object_now);
    }
    wr8(object_effect + who, 0);

    struct r_a16_y16_c_v landed = land_on(a, who, rd16(object_chain_shown + who));
    u16 y = rd16(second_shot_target + who);
    if (!(y & 0x8000)) {
        landed = land_on(landed.a, who, y);
        y = rd16(third_shot_target + who);
        if (!(y & 0x8000)) {
            landed = land_on(landed.a, who, y);
            y = landed.y;
        }
    }

    u8 pending = rd8(object_spell_waits + who);
    u16 last = W(HI(landed.a), pending);
    struct r_a16_x16_y16_c_v after = { last, who, y, who >= FIRST_ENEMY, landed.v };
    if (pending & 0x80) {
        after = MagicTargetBegin(last, who, who, landed.c, landed.v);
    } else if (who < FIRST_ENEMY) {
        u8 effect = rd8(object_effect + who);
        after.a = W(HI(last), effect);
        if (effect == 0) {
            wr8(part_cycle_flags + who, 0);
            after = MagicWeaponBack(after.a, who, y);
        }
    }
    return after;
}
