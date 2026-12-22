/* object_draw.c: all objects into the sprites, in the order in which they cover each other. */
#include "engine/object_draw.h"

#include "actor/actor.h"
#include "engine/missiles.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/party_icons.h"

enum { MENU_SPRITES = 64 };             /* so many come first behind a menu, and are its own */
enum { PICTURE_APART = 0x20, PICTURE_AT_CASTER = 0x10 };        /* Actor.flags of the picture of a spell */

/*
 * @routine C0:E355 SpriteTableClear
 * @routine C0:E351 SpriteTableClearFar
 * WHAT IT DOES: Takes all sprites off the picture and sorts the objects for drawing.
 */
void SpriteTableClear(void)
{
    for (int i = 0; i < SPRITES; i++) {
        Sprite *s = &g.sprites[i];
        s->x = 255;
        s->y = SPRITE_OFF;
        s->large = false;
        s->effect = false;
    }
    g.sprite_next = 0;
    ObjectSortDrawOrder();
}

/*
 * @routine C0:E382 ObjectCountHidden
 * WHAT IT DOES: Counts down the time for which an object is hidden, two each time. False: it is drawn again.
 */
static bool ObjectCountHidden(Actor *a)
{
    a->hidden -= 2;
    return (s8)a->hidden > 0;
}

/* Where the object is on the screen, on its own layer of the map. */
static void find_on_screen(Actor *a)
{
    bool second = a->plane & PLANE_SECOND;
    u16 scroll_x = second ? g.map_second_scroll_x : g.map_scroll_x;
    u16 scroll_y = second ? g.map_second_scroll_y : g.map_scroll_y;

    a->screen_x = place_seen((u16)a->x, scroll_x, g.map_wrap_width, NEAR_ACROSS);
    a->screen_y = place_seen((u16)a->y, scroll_y, g.map_wrap_height, NEAR_DOWN);
}

/* A dot to the side and a dot down, each by a bit of its own, in every second frame. */
static void tremble(Actor *a)
{
    if (--a->tremble_time == 0)
        a->look_flags &= 0xF0;
    else if (!(g.frame_counter & 1)) {
        a->screen_x ^= a->look_flags & 1;
        a->screen_y ^= a->look_flags >> 1 & 1;
    }
}

static void put_held_then_body(Actor *a, ScreenSpot at)
{
    SpritePutPieces(a->held_list_made, a->held_pieces, at.x, at.y);
    SpritePutBodyUnlessDone(a);
}

/* What he holds in his hand, before his body or behind it. */
static void draw_in_hand(Actor *a)
{
    if (a->held_form & 0x80) {
        SpritePutPiecesAtObject(a, a->held_list_made, a->held_pieces);
        SpritePutObjectBody(a);
    } else {
        SpritePutObjectBody(a);
        SpritePutPiecesAtObject(a, a->held_list_made, a->held_pieces);
    }
}

/* The picture of a spell or an item on its target. It has a place of its own: from the target, from the caster, or on the screen. */
static void draw_landed(Actor *a)
{
    if ((a->look_flags & OBJECT_HELD_FLICKERS) && (g.frame_counter & 1))
        SpritePutBodyUnlessDone(a);
    else if (a->landed_kind >= SPELL_CHAIN && a->held_motion == HELD_IN_CHAIN)
        SpritePutHeldFlipped(a);
    else if (!(a->flags & PICTURE_APART))
        put_held_then_body(a, spot_beside(a, a->free_x, a->free_y));
    else if (a->flags & PICTURE_AT_CASTER)
        put_held_then_body(a, spot_beside(a->spell_caster, a->free_x, a->free_y));
    else
        put_held_then_body(a, (ScreenSpot){ (s16)(a->free_x + 0x80), (s16)(a->free_y + 0x70) });
}

/* Whether the object shows what it holds. Where there are no fights only the heroes do, and only for a pose, an effect, or with an ailment
   that is seen in their hands; never behind a menu. */
static bool shows_held(const Actor *a)
{
    enum {
        SEEN_IN_HAND = AILMENT_BALLOON | AILMENT_BARREL | AILMENT_ON_FIRE | AILMENT_DEAD
    };

    if (a->held_pieces == 0)
        return false;
    if (g.map_has_fights)
        return true;
    if (g.menu_draws || !actor_is_hero(a))
        return false;
    return a->set_animation != 0 || a->effect != EFFECT_NONE || (a->condition & SEEN_IN_HAND);
}

/*
 * @routine C0:E4C1 ObjectDrawHeldAndBody
 * WHAT IT DOES: Draws an object's body together with what it holds, throws or casts, in the order in which they cover each other.
 */
static void ObjectDrawHeldAndBody(Actor *a)
{
    if (!shows_held(a)) {
        SpritePutBodyUnlessDone(a);
        return;
    }
    u8 effect = !g.map_has_fights && a->set_animation != 0 ? EFFECT_NONE : a->effect;

    switch (effect) {
    case EFFECT_NONE:
    case EFFECT_GATHERS:
        draw_in_hand(a);
        break;
    case EFFECT_SHOTS:
        SpritePutHeldParts(a);
        break;
    case EFFECT_NUMBER:
    case EFFECT_CASTS:
        put_held_then_body(a, spot_beside(a, a->free_x, a->free_y));
        break;
    case EFFECT_ON_TARGET:
        draw_landed(a);
        break;
    }
}

/*
 * @routine C0:E40E ObjectDrawPlaced
 * WHAT IT DOES: Works out where an object is on the screen, then draws its missiles, its body and what it holds.
 * HOW: The shadow follows even for one that is hidden or not drawn here; it looks at that itself.
 */
static void ObjectDrawPlaced(Actor *a)
{
    find_on_screen(a);
    if (a->hidden != 0 && ObjectCountHidden(a))
        return;
    if (a->look_flags & OBJECT_HIDDEN)
        return;
    if (a->look_flags & OBJECT_TREMBLES)
        tremble(a);
    if (a->missiles_fly && !g.menu_draws)
        WeaponMissilesDraw(a);
    ObjectDrawHeldAndBody(a);
}

/*
 * @routine C0:E3CF ObjectDraw
 * WHAT IT DOES: Draws one object: its body, what it holds and its shadow.
 * HOW: While a boss is in play the records behind the heroes are drawn by the actors' own code; the first three of them may have a spell
 * or a number on them, which comes before that.
 */
static void ObjectDraw(Actor *a)
{
    if (g.boss_in_play && !actor_is_hero(a)) {
        if (a->state == ACTOR_FREE)
            return;
        if (actor_number(a) < HEROES + ENEMIES && a->effect != EFFECT_NONE)
            ObjectDrawHeldAndBody(a);
        ActorShowOne(a);
        return;
    }
    if (!actor_in_play(a))
        return;
    ObjectDrawPlaced(a);
    SpritePutShadow(a);
}

/*
 * @routine C0:E38E ObjectDrawAll
 * WHAT IT DOES: Draws the heroes' icons and all objects into the sprites.
 * HOW: The sprites that come first cover the others, so each list is gone through from its end, where the objects lowest on the screen
 * are; the objects of the upper plane come before the others.
 */
void ObjectDrawAll(void)
{
    ScreenIconsDraw();
    for (int i = g.draw_list_1_count - 1; i >= 0; i--)
        ObjectDraw(g.draw_list_1[i]);
    for (int i = g.draw_list_0_count - 1; i >= 0; i--)
        ObjectDraw(g.draw_list_0[i]);
    if (g.boss_in_play)
        ActorStepBetween();
}

/*
 * @routine C0:E32C ObjectDrawForMenu
 * @routine C0:E328 ObjectDrawForMenuFar
 * WHAT IT DOES: Draws the objects once more behind a menu, without what they hold.
 */
void ObjectDrawForMenu(void)
{
    bool fights = g.map_has_fights;

    g.map_has_fights = false;
    g.menu_draws = true;
    SpriteTableClear();
    g.sprite_next = MENU_SPRITES;
    ObjectDrawAll();
    g.map_has_fights = fights;
    g.menu_draws = false;
}
