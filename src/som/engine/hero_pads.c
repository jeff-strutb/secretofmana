/* What the pads make the heroes do on a map: walking, striking, charging and talking. */
#include "som.h"

enum { HERO_RECORD = 0x0200, FIRST_OBJECT = 0x0600, OUT_OF_PLAY = 0x80, FIGHTS_HERE = 0x80 };

/* The speeds a pad gives, and the directions a hero can face. */
enum { STEP_ON = 0x02, STEP_BACK = 0x82 };
enum { FACES_UP = 0, FACES_DOWN = 1, FACES_ASIDE = 2, TURNED_OVER = 0x80 };

/* Moves the lowest bit out of a byte in memory. */
static bool take_low_bit(u32 at)
{
    u8 bits = rd8(at);
    wr8(at, bits >> 1);
    return bits & 1;
}

/*
 * @routine C0:B710 ObjectSteerHero
 * WHAT IT DOES: Turns one player's pad into the speed of his hero and into the
 * marks for running.
 * HOW: Right and down give 2, left and up $82. Without the B button the marks
 * of L and R are dropped. A hero who is stunned or busy keeps what he had. When
 * the A button asks for running, animation 2 lets nothing change; otherwise
 * the running bit is dropped again, and if bit 0 of $E063 is set, or when a hero
 * who ran stops, the recharge starts from 50 and half of what $E189 lacks to 100.
 * WAITS: no.
 * Entry: the pad's high byte in $10, its low byte in $12, the hero's bit in $11
 * (used up). Exit: a the last value looked at: what holds the hero, the animation,
 * or the speed across.
 */
u8 ObjectSteerHero(void)
{
    enum {
        RIGHT = 0x01, RIGHT_LEFT = 0x03, DOWN = 0x04, DOWN_UP = 0x0C, B_BUTTON = 0x80,
        L_AND_R = 0x30, RUNS = 0x80, ANIMATION_HELD = 2
    };

    u8 across = 0;
    u8 down = 0;
    u8 buttons = rd8(work_a) & RIGHT_LEFT;
    if (buttons != 0) {
        across = buttons & RIGHT ? STEP_ON : STEP_BACK;
    }
    buttons = rd8(work_a) & DOWN_UP;
    if (buttons != 0) {
        down = buttons & DOWN ? STEP_ON : STEP_BACK;
    }
    if (!(rd8(work_a) & B_BUTTON)) {
        clear8(work_c, L_AND_R);
    }

    u16 hero = 2 * HERO_RECORD;
    if (take_low_bit(work_b)) {
        hero = 0;
    } else if (take_low_bit(work_b)) {
        hero = HERO_RECORD;
    }

    wr8(object_walking + hero, 0);
    u8 held = rd8(object_deed + hero);
    held |= rd8(object_effect + hero);
    held |= rd8(object_stun + hero);
    if (held != 0) {
        return held;
    }

    u8 marks = rd8(work_c);
    bool recharges;
    if (marks & RUNS) {
        wr8(hero_buttons + hero, marks);
        u8 animation = rd8(object_animation + hero);
        if (animation == ANIMATION_HELD) {
            return animation;
        }
        clear8(work_c, RUNS);
        recharges = rd8(hero_run_and_figure + hero) & 1;
        if (!recharges) {
            marks = rd8(work_c);
        }
    } else {
        recharges = rd8(hero_buttons + hero) & RUNS;
    }
    if (recharges) {
        u8 lacking = (u8)(100 - rd8(actor_agility + hero));
        wr8(object_recharge + hero, (u8)((lacking >> 1) + 50));
        marks = rd8(work_c);
    }
    wr8(hero_buttons + hero, marks);
    wr16(object_speed_x + hero, W(down, across));
    return across;
}

/* The B button of one player: a new press talks or strikes; on a map with
   fights a button held charges and one let go releases the charge. */
static void act_for_player(u32 hero_at, u32 presses_at, u32 pad_at)
{
    enum { B_PRESSED = 0x08, B_HELD = 0x80 };

    u8 hero = rd8(hero_at);
    if (hero == 0 || hero & 0x80) {
        return;
    }
    u8 presses = rd8(presses_at);
    wr8(presses_at, (u8)(presses & ~B_PRESSED));
    if (presses & B_PRESSED) {
        (void)ObjectTalkOrStrike(rd8(hero_at));
        return;
    }
    if (!(rd8(map_has_fights) & FIGHTS_HERE)) {
        return;
    }
    hero = rd8(hero_at);
    if (rd8(pad_at) & B_HELD) {
        (void)WeaponCharge(hero);
    } else {
        (void)WeaponLetGo(hero);
    }
}

/* The charge of a hero whom no player leads goes on by itself. */
static void charge_alone(u32 player_at, u32 charging_at, u8 hero_bit)
{
    if (rd8(player_at) != 0) {
        return;
    }
    if (rd8(charging_at) == 0) {
        return;
    }
    WeaponChargeUnled(hero_bit);
}

/*
 * @routine C0:B799 ObjectActOnButtons
 * WHAT IT DOES: Lets each player's B button act, and charges the weapons of the
 * heroes nobody leads.
 * HOW: Nothing happens while $F1 is set, which is looked at after the call that
 * comes first. A press is taken out of $CC to $CE and goes to talking and
 * striking; without one, and only where there are fights, the button held or not
 * decides between charging and letting go.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectActOnButtons(void)
{
    PlayerRunAll();
    if (rd8(hold_marks) != 0) {
        return;
    }
    act_for_player(player_hero_bits, pads_pressed, pads_held + 1);
    act_for_player(player_hero_bits + 1, pads_pressed + 1, pads_held + 3);
    act_for_player(player_hero_bits + 2, pads_pressed + 2, pads_held + 5);
    if (!(rd8(map_has_fights) & FIGHTS_HERE)) {
        return;
    }
    charge_alone(object_player, object_charges_alone, 1);
    charge_alone(girl_player, girl_charges_alone, 2);
    charge_alone(sprite_child_player, sprite_child_charges_alone, 4);
}

/* How an object with an event starts it, in bits 4 to 6 of $E03F. */
enum { HOW_MASK = 0x70, HOW_NEAR = 0x40, HOW_FAR = 0x50, HOW_FACING = 0x60 };

enum meeting { NO_MEETING, IT_TURNS_ROUND, IT_LOOKS_BACK };

static u8 facing_back(u8 facing)
{
    return facing < FACES_ASIDE ? facing ^ 1 : facing ^ TURNED_OVER;
}

/* Is the object ready to be talked to, and near enough? Leaves the hero's side of
   it at $00, its way of starting at $01 and the two limits at $02 and $03. */
static bool within_reach(u16 hero, u16 object, bool *v)
{
    u8 state = rd8(object_state + object);
    if (state == 0 || state & OUT_OF_PLAY) {
        return false;
    }
    u8 busy = rd8(object_deed + object);
    busy |= rd8(object_effect + object);
    if (busy != 0) {
        return false;
    }
    if (!(rd8(object_place_kind + object) & 0x80)) {
        return false;
    }

    u8 how = rd8(object_event + 1 + object);
    wr8(scratch_b, how);
    how &= HOW_MASK;
    u8 reach;
    if (how == HOW_NEAR) {
        reach = 8;
    } else if (how == HOW_FAR || how == HOW_FACING) {
        reach = 28;
    } else {
        return false;
    }
    wr8(scratch_c, reach);
    wr8(scratch_d, reach);
    if (rd8(object_facing + hero) < FACES_ASIDE) {
        wr8(scratch_c, 1);
    } else {
        wr8(scratch_d, 3);
    }

    u16 gaps;
    if (hero == 0) {
        wr8(scratch_a, rd8(object_sides_first + object));
        gaps = rd16(object_gaps_first + object);
    } else if (hero == HERO_RECORD) {
        wr8(scratch_a, rd8(object_sides_second + object));
        gaps = rd16(object_gaps_second + object);
    } else {
        wr8(scratch_a, rd8(object_sides_third + object));
        gaps = rd16(object_gaps_third + object);
    }
    if (LO(gaps) >= rd8(scratch_c) || HI(gaps) >= rd8(scratch_d)) {
        return false;
    }

    u8 planes = rd8(object_plane + hero);
    planes ^= rd8(object_plane + object);
    if (planes & 0x80 || (planes & 3) == 3) {
        return false;
    }

    u8 lift = rd8(object_lift + hero);
    u8 other = rd8(object_lift + object);
    u8 sum = (u8)(lift + other);
    *v = (lift ^ sum) & (other ^ sum) & 0x80;
    return sum < 4;
}

/* Does the hero look at the object? The overflow flag goes on to the event. */
static enum meeting look_for_meeting(u16 hero, u16 object, bool *v)
{
    enum { HERO_LEFT = 0x40, HERO_ABOVE = 0x80 };

    if (!within_reach(hero, object, v)) {
        return NO_MEETING;
    }
    u8 how = rd8(scratch_b) & HOW_MASK;
    u8 facing = rd8(object_facing + hero);
    if (how >= HOW_FACING) {
        return rd8(object_facing + object) == facing_back(facing) ? IT_LOOKS_BACK : NO_MEETING;
    }

    u8 side = rd8(scratch_a);
    *v = side & HERO_LEFT;
    bool looks;
    switch (facing) {
    case FACES_UP:
        looks = !(side & HERO_ABOVE);
        break;
    case FACES_DOWN:
        looks = side & HERO_ABOVE;
        break;
    case FACES_ASIDE:
        looks = side & HERO_LEFT;
        break;
    default:
        looks = !(side & HERO_LEFT);
        break;
    }
    return looks ? IT_TURNS_ROUND : NO_MEETING;
}

/*
 * @routine C0:B851 ObjectTalkOrStrike
 * WHAT IT DOES: A press of the B button: the hero talks to whom he faces, or
 * strikes where there are fights.
 * HOW: Goes through the objects from the last one down, fewer where there are
 * enemies and fewer still with a boss. One counts that has an event of kind 4, 5
 * or 6 in $E03F, is near by the gaps it keeps for this hero, stands on the same
 * plane and at about the same height, and is looked at. Kinds 4 and 5 turn to
 * the hero; kind 6 must face him already. Both stand still and the event starts.
 * While another event runs nobody is turned, and the search is over.
 * WAITS: no.
 * Entry: a the hero's bit, 1, 2 or 4. Exit: a the low byte the event, the stroke
 * or the last look left.
 */
u8 ObjectTalkOrStrike(u8 a)
{
    enum { AFTER_OBJECTS = 0x1600, AFTER_FEW = 0x0A00, AFTER_FEWEST = 0x0800, BOSS_HERE = 0x80 };

    wr8(work_c, a);
    u16 hero = 2 * HERO_RECORD;
    if (a & 1) {
        hero = 0;
    } else if (a & 2) {
        hero = HERO_RECORD;
    }
    (void)WeaponRestoreParty();
    wr16(work_a, hero);

    u16 object = AFTER_OBJECTS;
    if (rd8(map_has_fights) & FIGHTS_HERE) {
        object = rd8(boss_flags) & BOSS_HERE ? AFTER_FEWEST : AFTER_FEW;
    }

    u8 last = 0;
    bool v = false;
    do {
        enum meeting found = look_for_meeting(hero, object, &v);
        if (found == IT_TURNS_ROUND) {
            last = rd8(event_state);
            if (last != 0) {
                break;
            }
            wr8(object_stun + object, 0);
            wr8(object_deed + object, 0);
            wr8(object_animation + object, 0);
            wr8(object_facing + object, facing_back(rd8(object_facing + hero)));
        }
        if (found != NO_MEETING) {
            wr16(event_object, object);
            wr16(led_hero, hero);
            wr16(object_speed_x + hero, 0);
            wr16(object_rise + hero, 0);
            wr16(object_speed_x + object, 0);
            wr16(object_rise + object, 0);
            u16 event = rd16(object_event + object) & 0x0FFF;
            return LO(EventStartFar(event, object, v).a);
        }
        object -= HERO_RECORD;
    } while (object >= FIRST_OBJECT);

    if (rd8(map_has_fights) & FIGHTS_HERE) {
        return WeaponStrikeByHero(rd8(work_c));
    }
    return last;
}
