/* quick_draw.c: what the quick menu shows over the game's picture: the choice over the hero's head, and a mark at each target. */
#include "plus/quick.h"

#include <string.h>

#include "data/data.h"
#include "engine/party_icons.h"
#include "engine/players.h"
#include "input/controls.h"
#include "pause/canvas.h"
#include "pause/pause.h"

enum { PICTURE = 16, MOST_ICONS = 4, WIDE = PICTURE * (1 + MOST_ICONS), MARKS = 3 };

/* What the picture over a hero depends on. */
typedef struct Look {
    const u8 *face;
    u16 face_colours[15];
    int icons[MOST_ICONS];              /* numbers of data.ring_icons; -1: none */
    bool grey[MOST_ICONS];
} Look;

typedef struct Shown {
    Patch over_head, mark;
    Look look;
    u16 mark_colours[15];
} Shown;
static Shown all_shown[PLAYERS];

static void colours_of(const Actor *hero, u16 colours[15])
{
    memcpy(colours, &g.sprite_palettes_plain[ScreenIconPalette(hero) * 16 + 1], 15 * sizeof *colours);
}

static void add_icon(Look *look, const Quick *q, const Actor *hero, u8 choice)
{
    for (int i = 0; i < MOST_ICONS; i++) {
        if (look->icons[i] >= 0)
            continue;
        look->icons[i] = plus_quick_icon(choice);
        look->grey[i] = !plus_quick_ready(hero, q->whose, choice);
        return;
    }
}

/* Whose it is, and beside that what is chosen: two elements or a few items while the directions have not come to one alone. */
static void look_at(const Quick *q, const Actor *hero, Look *look)
{
    u8 choices[MOST_ICONS];
    const int count = plus_quick_stands_for(q->shown, choices);

    memset(look, 0, sizeof *look);              /* all of it, as it is compared byte for byte */
    look->face = ScreenIconTiles(&g.actors[q->whose]);
    colours_of(&g.actors[q->whose], look->face_colours);
    for (int i = 0; i < MOST_ICONS; i++)
        look->icons[i] = -1;
    for (int i = 0; i < count; i++)
        if (plus_quick_has(q->whose, choices[i]))
            add_icon(look, q, hero, choices[i]);
}

static void draw_over_head(Shown *s, const Look *look)
{
    static Canvas canvas;
    int icons = 0, x;

    if (patch_fits(&s->over_head) && memcmp(look, &s->look, sizeof *look) == 0)
        return;
    while (icons < MOST_ICONS && look->icons[icons] >= 0)
        icons++;
    canvas_clear(&canvas);
    x = (WIDE - PICTURE * (1 + icons)) / 2;
    canvas_face(&canvas, look->face, look->face_colours, x, 0, false);
    for (int i = 0; i < icons; i++)
        canvas_icon(&canvas, look->icons[i], x + PICTURE * (1 + i), 0, look->grey[i]);
    patch_take(&s->over_head, &canvas, WIDE, PICTURE);
    s->look = *look;
}

/* The ring menu's mark, in the colours of the hero whose player aims. Its pieces are two tiles wide. */
static void draw_mark(Shown *s, const Actor *hero)
{
    enum { UPPER = 0x20, LOWER = 0x30, PIECES = 10, TILE = 32, DOTS = 8 };
    static Canvas canvas;
    u16 colours[15];

    colours_of(hero, colours);
    if (patch_fits(&s->mark) && memcmp(colours, s->mark_colours, sizeof colours) == 0)
        return;
    canvas_clear(&canvas);
    for (int i = 0; i < PIECES; i++) {
        const u8 *tiles = &data.ring_frame_pictures[i * 2 * TILE];
        const int to = data.ring_frame_tiles[i];

        if (to != UPPER && to != LOWER)
            continue;
        canvas_sprite_tile(&canvas, 0, to == UPPER ? 0 : DOTS, tiles, 0, colours);
        canvas_sprite_tile(&canvas, DOTS, to == UPPER ? 0 : DOTS, tiles + TILE, 0, colours);
    }
    patch_take(&s->mark, &canvas, PICTURE, PICTURE);
    memcpy(s->mark_colours, colours, sizeof colours);
}

/* Where RingChooseTarget() has it, and of several each in every other frame. */
static void lay_marks(const Shown *s, const Quick *q, u32 overlay)
{
    enum { HIGHER = 22, ASIDE = 4 };

    for (int i = 0; i < MARKS; i++) {
        const Actor *who = q->targets.who[i];
        const bool all = q->targets.chosen == RING_ALL_TARGETS;

        if (who != NULL && (all ? (g.frame_counter & 1) == 0 : q->targets.chosen == i))
            patch_lay(&s->mark, overlay + (u32)i, who->screen_x + ASIDE, who->screen_y - HIGHER - who->lift);
        else
            sheet_lift(overlay + (u32)i);
    }
}

void plus_quick_draw(bool hidden)
{
    enum { HIGH = 40 };                         /* from the feet up */

    for (int player = 0; player < PLAYERS; player++) {
        const u32 overlay = OVERLAY_QUICK + (u32)player * (1 + MARKS);
        const Quick *q = hidden ? NULL : plus_quick(player);
        const Actor *hero = PlayerHero(player);
        Shown *s = &all_shown[player];
        Look look;

        for (u32 i = 0; i <= MARKS && (q == NULL || q->stage != QUICK_AIMS || i == 0); i++)
            sheet_lift(overlay + i);
        if (q == NULL || hero == NULL)
            continue;
        look_at(q, hero, &look);
        draw_over_head(s, &look);
        patch_lay(&s->over_head, overlay, hero->screen_x - WIDE / 2, hero->screen_y - hero->lift - HIGH - PICTURE);
        if (q->stage != QUICK_AIMS)
            continue;
        draw_mark(s, hero);
        lay_marks(s, q, overlay + 1);
    }
}
