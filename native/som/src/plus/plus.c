/* plus.c: which game is played, and the switches. */
#include "plus/plus.h"

#include <string.h>

#include "data/data.h"
#include "engine/objects.h"
#include "menu/window.h"
#include "plus/plus_data.h"
#include "plus/second_weapon.h"
#include "sprite/script_run.h"
#include "system/kept.h"
#include "system/language.h"

enum { WORD = 32 };

/* A line of features.inc. */
typedef struct Line {
    bool is_part, is_switch, needs_art, always;
    PlusFeature feature;
    const char *name[2];                /* English, Japanese */
} Line;
static const Line lines[] = {
#define PLUS_PART(english, in_japanese) { .is_part = true, .name = { english, in_japanese } },
#define PLUS_ALWAYS(feature_name) { .always = true, .feature = PLUS_##feature_name },
#define PLUS_FIXED(feature_name) { .feature = PLUS_##feature_name },
#define PLUS_ART(feature_name) { .needs_art = true, .feature = PLUS_##feature_name },
#define PLUS_SWITCH(feature_name, english, in_japanese) { .is_switch = true, .feature = PLUS_##feature_name, .name = { english, in_japanese } },
#include "plus/features.inc"
#undef PLUS_PART
#undef PLUS_ALWAYS
#undef PLUS_FIXED
#undef PLUS_ART
#undef PLUS_SWITCH
};

static KEEP bool changed_game;
static KEEP u32 chosen[PLUS_WORDS];     /* what the game has, with the switches that are on */
static KEEP u32 holds[PLUS_WORDS];      /* the same, but for those that give way to others */

static void set(u32 features[PLUS_WORDS], PlusFeature feature, bool on)
{
    const u32 bit = 1u << feature % WORD;

    features[feature / WORD] = on ? features[feature / WORD] | bit : features[feature / WORD] & ~bit;
}

/* Two that would do different things with the same: the switch goes before what is fixed. */
static void settle(void)
{
    static const struct { PlusFeature on, off; } gives_way[] = {
        { PLUS_BLACK_HEX_REPLACES_EVIL_GATE, PLUS_HELLFIRE_REPLACES_EXPLODER },
        { PLUS_BLACK_HEX_REPLACES_EVIL_GATE, PLUS_EVIL_GATE_MORE_USEFUL },
        { PLUS_ITEM_LIMIT_INCREASE, PLUS_SEVEN_ITEMS_MAX },
        { PLUS_STARDUST_HERB, PLUS_MAGICAL_HERB },
        { PLUS_STARDUST_HERB, PLUS_FAERIE_COCONUT },
        { PLUS_STARDUST_HERB, PLUS_ADD_RUBY_ARMET },
        { PLUS_FASTEST_CHEST_OPENING, PLUS_FASTER_CHEST_OPENING }
    };

    memcpy(holds, chosen, sizeof holds);
    for (int i = 0; i < COUNT(gives_way); i++)
        if (plus(gives_way[i].on))
            set(holds, gives_way[i].off, false);
    plus_data_update();
}

bool plus(PlusFeature feature) { return holds[feature / WORD] >> feature % WORD & 1; }
bool plus_game(void) { return changed_game; }
const u32 *plus_held(void) { return holds; }

void plus_begin(bool with_changes)
{
    changed_game = with_changes;
    plus_forget_second_weapons();
    memset(chosen, 0, sizeof chosen);
    for (int i = 0; i < COUNT(lines); i++)
        if ((with_changes || lines[i].always) && !lines[i].is_part && !lines[i].is_switch
            && (!lines[i].needs_art || data_art(&(u32){ 0 }) != NULL))
            set(chosen, lines[i].feature, true);
    settle();
}

/* ---- the switches ---- */

int plus_switches(void)
{
    int count = 0;

    for (int i = 0; i < COUNT(lines); i++)
        count += lines[i].is_switch;
    return count;
}

/* The line of a switch, and through `part` that of its heading. */
static const Line *switch_line(int number, const Line **part)
{
    const Line *line = lines;

    for (;; line++) {
        if (line->is_part)
            *part = line;
        if (line->is_switch && number-- == 0)
            return line;
    }
}

bool plus_switch_on(int number)
{
    const Line *part;

    PlusFeature feature = switch_line(number, &part)->feature;

    return chosen[feature / WORD] >> feature % WORD & 1;
}

/* The style of the windows a game begins with. */
void plus_choose_window(void)
{
    enum { CURVED = 3, WOODEN = 5, RED = 0x2C1F, MAIN_COLOUR = 1 };

    if (!changed_game)
        return;
    g.skin_main_colour[WOODEN] = plus(PLUS_CANDY_CANE) ? RED : WindowPaletteColour(WOODEN, false, MAIN_COLOUR);
    if (plus(PLUS_CANDY_CANE))
        g.window_skin = WOODEN;
    else if (plus(PLUS_BETTER_DEFAULT_TEXT_BOXES))
        g.window_skin = CURVED;
}

/* The scripts of the heroes are others now, and nobody may go on in the middle of one. */
static void heroes_begin_anew(void)
{
    for (int i = 0; i < HEROES; i++) {
        if (g.actors[i].state == ACTOR_IN_PLAY)
            ActorScriptStart(&g.actors[i], g.actors[i].kind);
    }
}

void plus_switch_set(int number, bool on)
{
    const Line *part;
    PlusFeature feature = switch_line(number, &part)->feature;
    bool was_on = plus(feature);

    if (changed_game)
        set(chosen, feature, on);
    settle();
    if (feature == PLUS_BETTER_CPU_ALLIES && plus(feature) != was_on)
        heroes_begin_anew();
    if (feature == PLUS_CANDY_CANE && plus(feature) != was_on)
        plus_choose_window();
}

void plus_switches_tell(u8 to[PLUS_SWITCH_BYTES])
{
    int number = 0;

    memset(to, 0, PLUS_SWITCH_BYTES);
    for (int i = 0; i < COUNT(lines); i++) {
        const PlusFeature feature = lines[i].feature;

        if (!lines[i].is_switch)
            continue;
        to[number / 8] |= (u8)((chosen[feature / WORD] >> feature % WORD & 1) << number % 8);
        number++;
    }
}

void plus_switches_follow(const u8 from[PLUS_SWITCH_BYTES])
{
    u8 now[PLUS_SWITCH_BYTES];

    plus_switches_tell(now);
    if (!changed_game || memcmp(now, from, sizeof now) == 0)
        return;
    for (int i = 0; i < plus_switches(); i++)
        if ((now[i / 8] ^ from[i / 8]) >> i % 8 & 1)
            plus_switch_set(i, from[i / 8] >> i % 8 & 1);
}

const char *plus_switch_name(int number)
{
    const Line *part;

    return switch_line(number, &part)->name[japanese];
}

const char *plus_switch_part(int number)
{
    const Line *part;

    (void)switch_line(number, &part);
    return part->name[japanese];
}

/* ---- in a saved game: whether it is one, a bit for each switch, and four for each hero's second weapon, 0 for none ---- */

enum { SWITCHES_AT = 1, WEAPONS_AT = SWITCHES_AT + PLUS_SWITCH_BYTES };

void plus_write(u8 to[PLUS_BYTES])
{
    memset(to, 0, PLUS_BYTES);
    to[0] = changed_game;
    plus_switches_tell(&to[SWITCHES_AT]);
    for (int i = 0; i < HEROES; i++) {
        const u8 kind = plus_second_weapon(&g.actors[i]);

        to[WEAPONS_AT + i / 2] |= (u8)((kind == NO_SECOND ? 0 : kind + 1) << i % 2 * 4);
    }
}

void plus_read(const u8 from[PLUS_BYTES])
{
    const Line *part;

    plus_begin(from[0] == 1);
    for (int i = 0; i < plus_switches() && changed_game; i++)
        set(chosen, switch_line(i, &part)->feature, from[SWITCHES_AT + i / 8] >> i % 8 & 1);
    for (int i = 0; i < HEROES && changed_game; i++)
        plus_set_second_weapon(&g.actors[i], (u8)((from[WEAPONS_AT + i / 2] >> i % 2 * 4 & 0xF) - 1));
    settle();
}
