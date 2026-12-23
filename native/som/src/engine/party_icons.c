/* The little icon beside each hero's hit points: its tiles and its sprite. */
#include "engine/party_icons.h"

#include "data/data.h"
#include "menu/ring.h"
#include "menu/ring_menu.h"
#include "plus/plus.h"
#include "plus/status_line.h"
#include "video/video.h"

static KEEP u8 icon_sprites[HEROES];             /* where each one is, and one; 0: it is not shown */

enum { ICON_TILE = 0x1E8, ICON_TILES_ACROSS = 2, TILE_ROW = 16 };

int ScreenIconPalette(const Actor *hero)
{
    enum { PALETTE_AT = 9, PALETTES = 7 };

    return piece_look(hero->body_list_made[0]) >> PALETTE_AT & PALETTES;
}

const u8 *ScreenIconTiles(const Actor *hero)
{
    enum { ICON_BYTES = 128, FIRST_CHANGED_KIND = 0xEC, FIRST_CHANGED_ICON = 3, KIND_BITS = 3 };
    int icon = hero->kind >= FIRST_CHANGED_KIND ? hero->kind - FIRST_CHANGED_KIND + FIRST_CHANGED_ICON : hero->kind & KIND_BITS;

    return data_item(SET_STATUS_ICONS, (u32)icon, ICON_BYTES);
}

/*
 * @routine C1:E668 ScreenIconDraw
 * WHAT IT DOES: Adds the sprite of one hero's icon: two columns left of his hit points, in front of everything, with the
 * palette of his body.
 */
static void draw_icon(int hero)
{
    enum { LINE = 0xC7, PALETTE_BITS = 0x0E00, IN_FRONT = 0x3000, COLUMNS = 32, COLUMN = 8 };

    u16 palette = piece_look(g.actors[hero].body_list_made[0]) & PALETTE_BITS;
    Sprite *sprite = &g.sprites[g.sprite_next++];
    sprite->x = (s16)((g.gauges[hero].column % COLUMNS - ICON_TILES_ACROSS) * COLUMN);
    sprite->y = (s16)(LINE + plus_game() + view.y);       /* the status line is at the foot of the view */
    sprite->look = (u16)((ICON_TILE + hero * ICON_TILES_ACROSS) | palette | IN_FRONT);
    icon_sprites[hero] = g.sprite_next;
}

void ScreenPlayerMark(int column, int player)
{
    enum { ROW = 25, CORNER = 0x16, FIRST_PLAYER = 0x21 };
    const u8 tile = (u8)(player == 0 ? CORNER : FIRST_PLAYER + player - 1);

    if (!plus_game())
        video_map_tiles(MAP_TEXT, column + 1, ROW, 1, 1, &tile);
}

/* "New Game +": the icon of one who has to wait for his next spell blinks. */
static bool blinks_off(const Actor *hero)
{
    enum { HALF = 8 };

    return hero->spell_wait != 0 && !(hero->spell_wait & HALF);
}

/*
 * @routine C1:E621 ScreenIconsDraw
 * WHAT IT DOES: Puts the sprites of the heroes' icons beside their hit points, one for every hero that has a place in the
 * status line. Nothing before the first value of the story is set, while the game's logo is up, or behind a scene.
 */
void ScreenIconsDraw(void)
{
    for (int hero = 0; hero < HEROES; hero++)
        icon_sprites[hero] = 0;
    if (g.event_flags[0] == 0 || g.logo_stage != 0 || g.map_arrival_kind == ARRIVAL_SCENE)
        return;
    for (int hero = 0; hero < HEROES; hero++) {
        if (g.gauges[hero].column == 0)
            continue;
        if (plus_game())
            plus_status_sprite(hero);
        if (!blinks_off(&g.actors[hero]))
            draw_icon(hero);
    }
}

/* "New Game +": while a hero's own ring is open the icons of the others are grey. */
void ScreenIconsForRing(void)
{
    for (int hero = 0; hero < HEROES; hero++)
        if (icon_sprites[hero] != 0)
            g.sprites[icon_sprites[hero] - 1].from = ring.menu == RING_MENU_CHARACTER && ring.hero != hero ? SPRITE_GREY : SPRITE_COMMON;
}

/*
 * @routine C1:E6DA ScreenIconSend
 * WHAT IT DOES: Sends one icon of two by two tiles, by the kind of the hero's body: the heroes as they are, or one of the
 * shapes they can be changed into.
 */
static void send_icon(int hero)
{
    enum { HALF_BYTES = 64 };
    const u8 *tiles = ScreenIconTiles(&g.actors[hero]);
    int to = ICON_TILE + hero * ICON_TILES_ACROSS;

    video_tiles(TILES_SPRITES, to, tiles, ICON_TILES_ACROSS);
    video_tiles(TILES_SPRITES, to + TILE_ROW, tiles + HALF_BYTES, ICON_TILES_ACROSS);
}

/*
 * @routine C1:E6AC ScreenIconsRefresh
 * @routine C1:E6B6 ScreenIconsSend
 * WHAT IT DOES: Sends the tiles of the three heroes' icons.
 */
void ScreenIconsSend(void)
{
    for (int hero = 0; hero < HEROES; hero++)
        send_icon(hero);
}
