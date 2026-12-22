/* What the players' buttons do on a map. */
#include "som.h"

enum { PLAYERS = 3 };

/* New presses, at $CC for each player. */
enum {
    PRESS_START = 0x01,
    PRESS_SELECT = 0x02,
    PRESS_Y = 0x04,
    PRESS_B = 0x08,
    PRESS_R = 0x10,
    PRESS_X = 0x40
};

/* For each player: buttons held (A X L R, then B Y Select Start and the
   directions), new presses, and the bit of his hero. */
static const u32 held_first[PLAYERS] = { pads_held, pads_held + 2, (pads_held + 4) };
static const u32 held_second[PLAYERS] = { pads_held + 1, pads_held + 3, (pads_held + 5) };
static const u32 presses[PLAYERS] = { pads_pressed, pads_pressed + 1, (pads_pressed + 2) };
static const u32 hero_bits[PLAYERS] = { player_hero_bits, player_hero_bits + 1, (player_hero_bits + 2) };

/* Clears bits of a place and tells whether any of them was set. */
static bool take_bits(u32 at, u8 bits)
{
    u8 value = rd8(at);
    wr8(at, (u8)(value & ~bits));
    return (value & bits) != 0;
}

/*
 * @routine C0:B136 PlayerObeyMenuButtons
 * WHAT IT DOES: Obeys the buttons that are not for fighting: Y opens the ring of the player's own hero,
 * X that of another one, Select changes heroes, Start lets a player in or out.
 * HOW: Nothing while $CF00 is 0, during a fade, a way out of the map or an event, and while bit 2 of
 * $E8, $F1 or $52 say no. The first player with something to do is the only one served. While he
 * holds B all his new presses but B are thrown away. A player without a hero
 * can only use Start. Hidden: without an event each new R while A and L are held too, and
 * nothing else of that byte, counts $2B up.
 * WAITS: as opening a ring does.
 * Entry: a, of which only the high byte is handed on. Exit: nothing.
 */
void PlayerObeyMenuButtons(u16 a)
{
    enum { HOLDS_A_L_R = 0xB0, HOLDS_B = 0x80, HERO_OFFSET = 0x06 };

    if (rd8(event_flags) == 0) {
        return;
    }
    if (rd8(event_state) == 0 && take_bits(pads_pressed, PRESS_R)) {
        if (rd8(pads_held) == HOLDS_A_L_R) {
            inc8(secret_presses);
        }
    }
    u8 busy = (u8)(rd8(screen_effects) << 2);
    busy |= rd8(map_arrival_kind);
    busy &= 4;
    busy |= rd8(hold_marks);
    busy |= rd8(leave_state);
    busy |= rd8(event_state);
    busy |= rd8(logo_stage);
    if (busy != 0) {
        return;
    }

    for (u8 player = 0; player < PLAYERS; player++) {
        u32 pressed = presses[player];
        u8 held = rd8(held_second[player]);
        if (held & HOLDS_B) {
            clear8(pressed, (u8)~PRESS_B);
        } else if (rd8(hero_bits[player]) != 0) {
            if (take_bits(pressed, PRESS_Y)) {
                u16 hero = (u16)((rd8(hero_bits[player]) & HERO_OFFSET) << 8);
                MenuOpenRingOverMap(hero, hero);
                return;
            }
            if (take_bits(pressed, PRESS_X)) {
                struct r_x16_y16_c other = ObjectFindOtherHero(player);
                if (!other.c) {
                    MenuOpenRingOverMap(other.x, other.y);
                }
                return;
            }
            if (take_bits(pressed, PRESS_SELECT)) {
                HeroChangeForPlayer(player);
                return;
            }
        }
        if (take_bits(pressed, PRESS_START)) {
            (void)PartyJoinOrLeave(W(HI(a), PRESS_START), player, 0, (held & 0x40) != 0);
            return;
        }
    }
}

/*
 * @routine C0:B69C PlayerSteerHeroes
 * WHAT IT DOES: Hands each player's buttons to his hero, or forgets all buttons while nobody may
 * steer.
 * HOW: Buttons are forgotten during a fade, a way out of the map, while bit 6 of $F1 or bit 2 of $E8 is set
 * or $52 is not 0; with only bit 7 of $F1 nothing happens at all. Otherwise the buttons for
 * fighting come first, then for each player with a hero (his bit at $D9, without
 * bit 7) the held buttons are put at $10 and $12 and the bit at $11 for the walking.
 * WAITS: no.
 * Entry: a only handed back. Exit: a the last byte worked on.
 */
u8 PlayerSteerHeroes(u8 a)
{
    enum { ALL_HELD = 0x40, LEFT_ALONE = 0x80, FADING = 0x01, ENDS = 0x04 };

    u8 last = a;
    u8 hold = rd8(hold_marks);
    bool forget = (hold & ALL_HELD) != 0;
    if (!forget) {
        if (hold & LEFT_ALONE) {
            return last;
        }
        last = rd8(leave_state);
        last |= rd8(logo_stage);
        if (last == 0) {
            last = rd8(screen_effects) & FADING;
        }
        if (last == 0) {
            last = rd8(map_arrival_kind) & ENDS;
        }
        forget = last != 0;
    }
    if (forget) {
        for (int i = 0; i < PLAYERS; i++) {
            wr16(held_first[i], 0);
        }
        for (int i = 0; i < PLAYERS; i++) {
            wr8(presses[i], 0);
        }
        return last;
    }

    ObjectActOnButtons();
    for (int i = 0; i < PLAYERS; i++) {
        wr8(work_c, rd8(held_first[i]));
        wr8(work_a, rd8(held_second[i]));
        last = rd8(hero_bits[i]);
        if (last != 0 && !(last & 0x80)) {
            wr8(work_b, last);
            last = ObjectSteerHero();
        }
    }
    return last;
}
