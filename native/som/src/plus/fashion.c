/* fashion.c: see fashion.h. */
#include "plus/fashion.h"

#include "data/data.h"
#include "engine/object_animate.h"
#include "engine/screen_colours.h"
#include "menu/ring.h"
#include "plus/art.h"
#include "plus/plus.h"

enum { HEAD, BODY, ARMS };
enum { LIGHT = 1, MIDDLE, DARK };           /* of the five colours of an icon */

/* Which colour of whose clothes is what: nothing for skin, hair and what stays. */
static const struct { u8 armour, shade; } clothes[HEROES][HERO_COLOURS] = {
    { [7] = { HEAD, DARK }, { HEAD, LIGHT }, { BODY, DARK }, { BODY, MIDDLE }, { BODY, LIGHT }, { ARMS, DARK }, { ARMS, LIGHT } },
    { [7] = { HEAD, DARK }, { HEAD, LIGHT }, { BODY, DARK }, { BODY, MIDDLE }, { BODY, LIGHT }, { ARMS, LIGHT } },
    { [4] = { ARMS, DARK }, [9] = { BODY, DARK }, { BODY, MIDDLE }, { BODY, LIGHT }, { HEAD, DARK }, { HEAD, LIGHT } }
};

/* An icon with the first set of colours stands for nothing worn. */
void plus_dress(u16 colours[HERO_COLOURS], int who, const u8 armour[3])
{
    enum { FIRST_KIND = 0x80, ICON_COLOURS = 5 };

    for (int i = 0; i < HERO_COLOURS; i++) {
        const int part = clothes[who][i].armour, shade = clothes[who][i].shade;
        const int set = data.ring_icons[ICONS_HELMETS + armour[part]].colours;

        colours[i] = shade != 0 && set != 0 ? plus_icon_colour(set * ICON_COLOURS + shade)
                                            : data.object_colour_sets[(FIRST_KIND + who) * HERO_COLOURS + i];
    }
}

/* Green in the face: the skin is that of the poisoned, with little red left in it. */
void plus_look_poisoned(u16 colours[HERO_COLOURS], int who)
{
    enum { FIRST_SET = 231, LITTLE_RED = 0xFFF8, ALL = 0xFFFF };
    static const struct { u8 to, from; u16 keep; } looks[HEROES][6] = {
        { { 1, 4, LITTLE_RED }, { 2, 5, LITTLE_RED }, { 3, 6, LITTLE_RED }, { 4, 4, ALL }, { 5, 5, ALL }, { 6, 6, ALL } },
        { { 1, 4, LITTLE_RED }, { 2, 5, LITTLE_RED }, { 3, 6, LITTLE_RED }, { 5, 5, ALL }, { 6, 6, ALL } },
        { { 2, 4, LITTLE_RED }, { 3, 5, LITTLE_RED }, { 4, 4, ALL }, { 5, 5, ALL }, { 6, 6, ALL }, { 7, 6, LITTLE_RED } }
    };

    for (int i = 0; i < COUNT(looks[who]) && looks[who][i].to != 0; i++)
        colours[looks[who][i].to] = data.object_colour_sets[(FIRST_SET + who) * HERO_COLOURS + looks[who][i].from] & looks[who][i].keep;
}

void plus_dress_anew(Actor *hero)
{
    if (!plus(PLUS_FUNCTIONAL_FASHION))
        return;
    ObjectLoadColours(hero);
    ScreenSpriteColoursKeepSome(hero->colours_at, HERO_COLOURS);        /* for when the ring closes */
    g.blank_wanted |= WANT_COLOURS;
}
