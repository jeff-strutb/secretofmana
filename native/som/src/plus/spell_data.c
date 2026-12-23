/* spell_data.c: "New Game +": the spells that take other places, or are made out of others, in the copies of the data. */
#include "plus/data_work.h"

#include <string.h>

#include "engine/spells.h"

/* The spells whose places the heroes' new ones take are left to the enemies, behind the others. */
static const struct { PlusFeature feature; u8 from, to; } for_enemies[] = {
    { PLUS_STONE_SABER_NPC_VERSION, 0x03, SPELL_SABER_EARTH_OF_ENEMIES },
    { PLUS_BLAZE_WALL_NPC_VERSION, 0x11, SPELL_WALL_OF_FIRE_OF_ENEMIES },
    { PLUS_EVIL_GATE_NPC_VERSION, 0x24, SPELL_GATE_OF_ENEMIES }
};

/* Those that change places, each to another spirit of the same half. */
static const struct { PlusFeature feature; u8 one, other; } change_places[] = {
    { PLUS_DUST_FLARE_REPLACES_FIRE_BOUQUET, 0x04, 0x10 },
    { PLUS_ANALYZER_EARLY_ACCESS, 0x0A, 0x17 },
    { PLUS_HERBAL_BOOST_REPLACES_MOON_ENERGY, 0x1D, 0x21 }
};

void plus_leave_spells(void)
{
    Spell *spells = PLUS_TABLE(Spell, false, spells);

    for (int i = 0; i < COUNT(for_enemies); i++)
        if (plus(for_enemies[i].feature))
            spells[for_enemies[i].to] = spells[for_enemies[i].from];
}

u16 plus_add_spell_script(const u8 *steps, u32 bytes)
{
    u32 offset;

    memcpy(plus_take_room(false, SET_SPELL_SCRIPTS, bytes, &offset), steps, bytes);
    return (u16)offset;
}

/* Fire that takes a part of the hit points: the shade's gate in the colours of fire. */
static void make_hellfire(Spell *fire, const Spell *gate)
{
    enum { COLOURS = 0x8A, PLAIN_LOOKS = 4, COST = 12 };
    static const u8 shown[] = { 0xB0, 0x84, 0xF1, 0x59, 0x0F, 0x27, 0xFF };        /* the red palette, and on as the gate */
    const Spell was = *fire;
    u16 script = plus_add_spell_script(shown, sizeof shown);

    *fire = *gate;
    fire->cast_script = was.cast_script;
    fire->element = was.element;
    fire->cost = COST;
    for (int i = 0; i < COUNT(fire->looks); i++) {
        fire->looks[i].colours = COLOURS;
        if (i < PLAIN_LOOKS)
            fire->looks[i].target_script = script;
    }
}

/* The spell that takes magic off goes to the fire in the place of its explosion, and the shade has one instead that spoils every value,
   with the look of the gate. */
static void make_black_hex(Spell *shade, Spell *fire, RingIcon *icons)
{
    enum { COLOURS = 0x97, AILMENTS = AILMENT_POISONED | AILMENT_TINY | AILMENT_CONFUSED | AILMENT_TANGLED, TARGETS = 0x81, COST = 8 };
    enum { ICON_OF_EXPLOSION = 0x1A, GATE = 0x24, DISPEL = 0x26, EXPLOSION = 0x0D };
    const Spell was = *fire, gate = PLUS_TABLE(Spell, false, spells)[SPELL_GATE_OF_ENEMIES];

    *fire = *shade;
    fire->cast_script = was.cast_script;
    fire->element = was.element;
    memcpy(shade->pictures, gate.pictures, sizeof shade->pictures);
    memcpy(shade->looks, gate.looks, sizeof shade->looks);
    for (int i = 0; i < COUNT(shade->looks); i++)
        shade->looks[i].colours = COLOURS;
    shade->ailments = AILMENTS;
    shade->targets = TARGETS;
    shade->cost = COST;
    icons[EXPLOSION] = icons[DISPEL];
    icons[DISPEL] = (RingIcon){ ICON_OF_EXPLOSION, icons[GATE].colours };
}

/* The shade on a weapon: as the light, in black. */
static void make_shadow_saber(Spell *shade, const Spell *light)
{
    enum { COLOURS = 0x97 };
    static const u8 flies[] = { 0xB9, 0x03, 0xC5, 0xBB, 0xF1, 0xD2, 0x01, 0x27, 0xFF };
    static const u8 lands[] = { 0xF9, 0x48, 0x0F, 0xB0, 0x8F, 0xB4, 0x2F, 0xB9, 0x03, 0xC5, 0xBB, 0x03, 0xFF, 0xF1, 0x91, 0x01, 0x27,
                                0x80, 0x83, 0xB1, 0x10, 0xFF };
    const Spell was = *shade;
    u16 flight = plus_add_spell_script(flies, sizeof flies), landing = plus_add_spell_script(lands, sizeof lands);

    *shade = *light;
    shade->cast_script = was.cast_script;
    shade->element = was.element;
    shade->ailments = 0;
    for (int i = 0; i < COUNT(shade->looks); i++) {
        shade->looks[i].colours = COLOURS;
        shade->looks[i].flight_script = flight;
        shade->looks[i].target_script = landing;
    }
}

/* Two that bosses show and nobody can cast, with pictures of the water's: a spout, and a barrier of ice. */
static void make_shows(Spell *spells)
{
    enum { WATER = 0xA8, STREAMS = 0x0134 };            /* the steps of all twelve pictures of the great wind */
    static const u8 spout[] = {
        0xB9, 0x03, 0xC7, WATER, 0xF9, 0xB7, 0x0F,
        0xF1, STREAMS & 0xFF, STREAMS >> 8, 0x27, 0xF1, STREAMS & 0xFF, STREAMS >> 8, 0x27, 0xF1, STREAMS & 0xFF, STREAMS >> 8, 0x27, 0xFF
    };
    static const u8 ice[] = {
        0xB0, 0x85, 0xF9, 0x48, 0x0F, 0x03, 0x00, 0x9C, 0x21, 0xAD, 0x40, 0x16, 0x40, 0x11, 0x40, 0x11, 0x01, 0x11, 0x80, 0x9B, 0x00, 0x15,
        0x9B, 0x00, 0x14, 0x9B, 0x00, 0x13, 0xFF
    };
    enum { STONE = 0x05, FREEZE = 0x06, WIND = 0x12, GREAT = 4 };
    u16 flows = plus_add_spell_script(spout, sizeof spout), freezes = plus_add_spell_script(ice, sizeof ice);
    Spell *water = &spells[SPELL_WATERSPOUT], *barrier = &spells[SPELL_BARRIER_OF_ICE];

    *water = spells[WIND];
    *barrier = spells[FREEZE];
    water->cast_script = barrier->cast_script;
    water->cost = barrier->cost = 0;
    water->ailments = barrier->ailments = 0;
    for (int i = 0; i < COUNT(water->looks); i++) {
        water->looks[i] = spells[WIND].looks[GREAT];
        water->looks[i].target_script = flows;
        barrier->looks[i].flight_kind = SPELL_LANDS_AT_ONCE;
        barrier->looks[i].frames = spells[STONE].looks[0].frames;
        barrier->looks[i].flight_script = 0xFFFF;
        barrier->looks[i].target_script = freezes;
    }
    water->pictures[0] = spells[WIND].pictures[1];
    barrier->pictures[1] = barrier->pictures[2] = barrier->pictures[0];
}

/* Two spells change places; what belongs to the spirit stays: how it is called, and its element. */
static void change_spells(Spell *one, Spell *other)
{
    const Spell first = *one, second = *other;

    *one = second;
    one->cast_script = first.cast_script;
    one->element = first.element;
    *other = first;
    other->cast_script = second.cast_script;
    other->element = second.element;
}

static void change_words(u16le *one, u16le *other)
{
    u16 was = *one;

    *one = *other;
    *other = was;
}

void plus_put_spells(void)
{
    /* the remedy in yellow, and on as before */
    static const u8 remedy[] = { 0xB0, 0x87, 0xB4, 0x2F, 0xB9, 0x07, 0xC5, 0x98, 0xF1, 0x33, 0x07, 0x27, 0xFF };
    Spell *spells = PLUS_TABLE(Spell, false, spells);
    RingIcon *icons = PLUS_TABLE(RingIcon, false, ring_icons);

    if (plus(PLUS_KILROY_WATERSPOUT))
        make_shows(spells);
    if (plus(PLUS_BLACK_HEX_REPLACES_EVIL_GATE))
        make_black_hex(&spells[SPELL_TAKES_MAGIC_OFF], &spells[0x0D], icons);
    if (plus(PLUS_HELLFIRE_REPLACES_EXPLODER))
        make_hellfire(&spells[0x0D], &spells[SPELL_GATE_OF_ENEMIES]);
    if (plus(PLUS_SHADOW_SABER_REPLACES_EVIL_GATE))
        make_shadow_saber(&spells[0x24], &spells[0x27]);
    if (plus(PLUS_ANALYZER_EARLY_ACCESS)) {
        u16 script = plus_add_spell_script(remedy, sizeof remedy);

        for (int i = 0; i < COUNT(spells->looks); i++)
            spells[0x0A].looks[i].target_script = script;
    }
    for (int i = 0; i < COUNT(change_places); i++) {
        int one = change_places[i].one, other = change_places[i].other;

        if (!plus(change_places[i].feature))
            continue;
        change_spells(&spells[one], &spells[other]);
        RingIcon was = icons[one];
        icons[one] = icons[other];
        icons[other] = was;
    }
}

/* The names go with them. */
void plus_put_spell_names(int language)
{
    u16le *names = PLUS_TABLE(u16le, language, spell_names), *said = PLUS_TABLE(u16le, language, spell_description_pointers);

    for (int i = 0; i < COUNT(change_places); i++) {
        if (plus(change_places[i].feature)) {
            change_words(&names[change_places[i].one], &names[change_places[i].other]);
            change_words(&said[change_places[i].one], &said[change_places[i].other]);
        }
    }
}

void plus_leave_spell_names(int language)
{
    u16le *names = PLUS_TABLE(u16le, language, spell_names);

    for (int i = 0; i < COUNT(for_enemies); i++)
        if (plus(for_enemies[i].feature))
            names[for_enemies[i].to] = names[for_enemies[i].from];
}
