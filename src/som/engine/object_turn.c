/* What has befallen an object since its last turn, and the running of the effect it is under. */
#include "som.h"

enum { FIRST_ENEMY = 0x600 };

/* What the fighting rules answer when asked about an actor. */
enum {
    BEFELL_NOTHING = 0,
    BEFELL_NUMBER = 1,          /* a number is to be shown */
    BEFELL_ANIMATION = 2,       /* it is to go into another animation */
    BEFELL_HEALTH = 3,          /* the health shown on the screen has changed */
    BEFELL_CHANGE = 4           /* bits say what else has changed */
};

/*
 * @routine C1:8089 ObjectTurnRules
 * WHAT IT DOES: Asks the fighting rules what has happened to an object, unless the fight stands still.
 * HOW: Not while $52, $FF, bit 7 of $F1 or bit 2 of $E8 is set, and not for the actor an event has in
 * hand: of the enemies the one at $3A, of the heroes the led one. An enemy has its turn only with bit 7
 * of $ED set.
 * WAITS: as ObjectTurnBefell does.
 * Entry: the high byte of a, the object's record, y and the overflow flag, all handed back when nothing
 * is done. Exit: those, or what ObjectTurnBefell makes of them; the flag is bit 6 of $ED once that was read.
 */
struct r_a16_x16_y16_v ObjectTurnRules(u16 a, u16 who, u16 y, bool v)
{
    struct r_a16_x16_y16_v same = { a, who, y, v };
    u8 busy = rd8(logo_stage);

    busy |= rd8(leave_state);
    if (busy != 0 || (rd8(hold_marks) & 0x80) || (rd8(map_arrival_kind) & 4)) {
        return same;
    }
    if (rd8(event_state) != 0) {
        u16 held = who < FIRST_ENEMY ? rd16(led_hero) : rd16(event_object);
        if (who == held) {
            return same;
        }
    }
    u8 fight = rd8(map_has_fights);
    same.v = (fight & 0x40) != 0;
    if (!(fight & 0x80) && who >= FIRST_ENEMY) {
        return same;
    }
    return ObjectTurnBefell(0, who, y, same.v);
}

/*
 * @routine C1:80BA ObjectTurnBefell
 * WHAT IT DOES: Has the fighting rules settle what happened to an actor and shows it.
 * HOW: The rules answer with a kind in the low byte of A, a value in its high byte, one in X and one in Y.
 * 1: the number Y over its head in the colours X. 2: the animation in the high byte, from the common
 * list, with the speed taken away and the running animation forgotten. 3: the heroes' health is written
 * anew. 4: the low four bits of X are changes that C1:939C sees to.
 * WAITS: for kind 3, and for a hero's number, until the vertical blank interrupt has cleared bit 1 of $EC.
 * Entry: a number for the rules, the actor's record, y and the overflow flag. Exit: what the last step
 * leaves in a and y, the record, the overflow flag.
 */
struct r_a16_x16_y16_v ObjectTurnBefell(u8 a, u16 who, u16 y, bool v)
{
    struct r_a16_x16_y16 said = StatusDoorActorStruck(a, who, y);
    struct r_a16_x16_y16_v end = { said.a, who, said.y, v };

    switch (LO(said.a)) {
    case BEFELL_NOTHING:
        break;
    case BEFELL_NUMBER:
        wr8(object_effect_colours + who, LO(said.x));
        wr16(work_o, said.y);
        return EffectNumberStart(W(HI(said.a), said.x), who, said.y, v);
    case BEFELL_ANIMATION:
        wr8(object_animation + who, HI(said.a) | 0x80);
        end.v = ObjectDropAttack(HI(said.a) | 0x80, who);
        wr8(object_deed + who, 0x40);
        wr8(object_speed_x + who, 0);
        wr8(object_speed_y + who, 0);
        wr8(object_animated + who, 0xFF);
        end.a = W(BEFELL_ANIMATION, 0xFF);
        break;
    case BEFELL_HEALTH: {
        struct r_a16_y16_v shown = ScreenHealthShow(said.a, said.y);
        end.a = shown.a;
        end.y = shown.y;
        end.v = shown.v;
        break;
    }
    case BEFELL_CHANGE:
        end.a = W(HI(said.a), said.x);
        if (said.x & 0x0F) {
            return ObjectConditionChanged(end.a, who, said.y, v);
        }
        break;
    default:
        break;
    }
    return end;
}

/* The number over the head, at its place in the swing. */
static void swing_number(u16 who)
{
    u8 phase = rd8(object_free_pause + who);

    if (phase & 0x80) {
        phase ^= 0xFF;
    }
    u16 wave = rd16(quarter_sine + (u16)((phase & 0x7F) << 2));
    wr8(WRMPYA, wave >= 0x100 ? 0xFF : (u8)wave);
    wr8(WRMPYB, rd8(object_free_speed_y + who));
    u8 up = HI(rd16(RDMPYL));
    wr16(object_free_y + who, (u16)-up);
    u16 height = rd16(object_height + who) & 0x7F;
    wr16(object_free_y + who, (u16)(height + rd16(object_free_y + who)));
    wr8(object_held_list_made + 1 + who, up >> 1);
    wr8(object_held_list_made + 9 + who, up >> 2);
}

/* The outer digits one dot nearer to the middle one. */
static void close_up_digits(u16 who)
{
    u8 left = rd8(object_held_list_made + who);
    if (left != rd8(object_held_list_made + 4 + who)) {
        inc8(object_held_list_made + who);
    }
    u8 right = rd8(object_held_list_made + 8 + who);
    if (right != rd8(object_held_list_made + 4 + who)) {
        dec8(object_held_list_made + 8 + who);
    }
}

/*
 * @routine C1:833A ObjectEffectMove
 * WHAT IT DOES: One frame of the effect an object is under. A number over the head swings up and down,
 * less each time, then its digits close up and it goes; spells go on in routines of their own.
 * HOW: The kind is in the top three bits of $E060: $E0 shots, $C0 a spell on its target, $40 a number,
 * others nothing. A number's record: $E11C pace, $E11D height of the swing, $E11E its phase, $E11F time
 * left once it has come to rest. The height is a quarter sine wave of 128 steps mirrored for the second
 * half, times $E11D; the whole number goes up by it and the outer digits lie a half and a quarter of it
 * lower. When the phase comes round to 0 the pace doubles and the height halves; under 2 the time starts
 * at $FF and goes down by 7. From below $38 on the outer digits move towards the middle one. At the end
 * the effect is cleared, the held weapon gets its colours back and the list of tiles is emptied; an
 * enemy, with bit 7 of $5C set, only gets 1 in $E001.
 * WAITS: no.
 * Entry: the object's record and y. Exit: y as it is left.
 */
u16 ObjectEffectMove(u16 who, u16 y)
{
    enum { KIND = 0xE0, NUMBER = 0x40, ON_TARGET = 0xC0, SHOTS = 0xE0, REST_STEP = 7, CLOSE_UP = 0x38 };
    u8 kind = rd8(object_effect + who) & KIND;

    if (kind == SHOTS) {
        return MagicShotsMove(who, y);
    }
    if (kind == ON_TARGET) {
        return MagicLandedMove(who, y);
    }
    if (kind != NUMBER) {
        return y;
    }

    u8 left = rd8(object_free_pause_left + who);
    if (left == 0) {
        u8 phase = rd8(object_free_pause + who);
        phase = (u8)(phase + rd8(object_free_speed_x + who));
        wr8(object_free_pause + who, phase);
        if (phase != 0) {
            swing_number(who);
            return EffectNumberColours(who);
        }
        wr8(object_free_speed_x + who, (u8)(rd8(object_free_speed_x + who) << 1));
        u8 height = rd8(object_free_speed_y + who) >> 1;
        wr8(object_free_speed_y + who, height);
        if (height >= 2) {
            swing_number(who);
            return EffectNumberColours(who);
        }
        left = 0xFF;
    }

    bool over = left < REST_STEP;
    left = (u8)(left - REST_STEP);
    wr8(object_free_pause_left + who, left);
    if (!over) {
        if (left < CLOSE_UP) {
            close_up_digits(who);
        }
        return EffectNumberColours(who);
    }

    wr8(object_new_frame + who, 0);
    wr8(object_hit_by + who, 0);
    wr8(object_effect + who, 0);
    wr8(object_held_pieces + who, 0);
    if ((rd8(boss_flags) & 0x80) && who >= FIRST_ENEMY) {
        wr8(object_effect_done + who, 1);
        return y;
    }
    wr8(object_new_frame + who, 1);
    wr16(object_now, who);
    struct r_a16_x16_y16 colours = EffectColoursOfWeapon();
    return EffectTilesEmpty(colours.x);
}
