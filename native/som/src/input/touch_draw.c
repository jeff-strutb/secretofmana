/*
 * touch_draw.c: the picture of the controls on the glass. They are the game's own windows, in the skin and colour the players have chosen,
 * with the game's own pictures in them: the weapon as it is on the ring menu, the heroes' faces from the line with their points, the
 * colours of the charge's gauge, the letters. Everything is in dots as large as each other, near the size the game's are.
 */
#include "input/touch.h"
#include "input/told.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "engine/objects.h"
#include "engine/party_icons.h"
#include "engine/players.h"
#include "engine/weapon_charge.h"
#include "input/touch_signs.h"
#include "menu/actor_values.h"
#include "menu/ring.h"
#include "menu/ring_list.h"
#include "menu/window_background.h"
#include "nshvc/nshvc.h"
#include "pause/canvas.h"
#include "pause/pause.h"
#include "plus/quick.h"
#include "plus/second_weapon.h"
#include "system/language.h"

enum { NO_ICON = -1, GAUGE_CELLS = 64, FACE_BYTES = 128 };

/* What of a hero's charge the frame round the weapon shows. */
typedef struct Gauge {
    int cells;                          /* so many are filled */
    u16 filled[2], below[2];            /* two colours each: the original shows them by turns */
} Gauge;

/* All that a piece's picture depends on: it is drawn anew when any of this changes. */
typedef struct Look {
    int across, down;                   /* pixels of a dot */
    int skin;
    u16 main_colour;
    const u8 *pattern;
    bool pressed, ready;
    TouchSign sign;
    int weapon;                         /* number of the icon in data.ring_icons, or NO_ICON */
    const u8 *face;                     /* a hero's tiles, or NULL */
    u16 face_colours[15];
    int facing;                         /* FACING_ value for the picture of the kept facing */
    const char *arrow, *word;           /* NULL: none */
    bool has_gauge;
    Gauge gauge;
    int cells[QUICK_CELLS];             /* of the quick menu's panel: numbers in data.ring_icons, or NO_ICON */
    bool cells_ready[QUICK_CELLS], cells_lit[QUICK_CELLS];
} Look;

/* ---- what is to be seen ---- */

static const char *const words[TOUCH_PIECES][2] = {           /* English, Japanese */
    [TOUCH_JOIN] = { "JOIN", "入る" }, [TOUCH_BACK] = { "BACK", "戻る" }, [TOUCH_RUN] = { "DASH", "ダッシュ" },
    [TOUCH_RING] = { "MENU", "リング" }, [TOUCH_ALL] = { "ALL", "みんな" }, [TOUCH_DONE] = { "OK", "OK" }, [TOUCH_ERASE] = { "ERASE", "けす" },
    [TOUCH_QUICK] = { "QUICK", "すぐに" }, [TOUCH_BAG] = { "ITEMS", "アイテム" }, [TOUCH_BLOCK] = { "BLOCK", "ふせぐ" },
    [TOUCH_STATUS] = { "STATUS", "ステータス" }, [TOUCH_SET_SECOND] = { "2ND", "2つめ" },
    [TOUCH_RISE] = { "RISE", "上へ" }, [TOUCH_SINK] = { "SINK", "下へ" }, [TOUCH_MAP] = { "MAP", "ちず" }
};

static const char *const arrows[TOUCH_PIECES] = {
    [TOUCH_NEXT_KIND] = "↑", [TOUCH_KIND_BEFORE] = "↓", [TOUCH_RISE] = "↑", [TOUCH_SINK] = "↓"
};

static void take_pair(u16 to[2], int pair)
{
    to[0] = data.recharge_colours[pair * 2];
    to[1] = data.recharge_colours[pair * 2 + 1];
}

static bool look_at_gauge(const Actor *hero, Gauge *gauge)
{
    GaugeShown shown;

    if (!WeaponGaugeShown(hero, &shown))
        return false;
    gauge->cells = shown.part * GAUGE_CELLS / shown.whole;
    take_pair(gauge->filled, shown.filled);
    if (shown.below >= 0)
        take_pair(gauge->below, shown.below);
    return true;
}

static void look_at_face(const Actor *hero, Look *look)
{
    const u16 *palette = &g.sprite_palettes_plain[ScreenIconPalette(hero) * 16 + 1];

    look->face = ScreenIconTiles(hero);
    memcpy(look->face_colours, palette, sizeof look->face_colours);
}

/* Chests and things that somebody can talk to are among the kinds of the people; shops and inns are told by their events. */
static TouchSign sign_for(const Actor *person)
{
    enum { THINGS = 0xD0, THINGS_END = 0xE0, CHEST = 0xEB, LEFT_CHESTS = 0xF9, SHOPS = 0x300, SHOPS_END = 0x330 };
    const u8 kind = person->place_kind;

    if (person->event >= SHOPS && person->event < SHOPS_END)
        return SIGN_SHOP;
    if ((kind >= THINGS && kind < THINGS_END) || kind == CHEST || kind >= LEFT_CHESTS)
        return SIGN_LOOK;
    return SIGN_TALK;
}

static void look_at_act(const TouchOffers *o, Look *look)
{
    enum { HEROES_WEAPONS = 72 };

    if (o->scene != SCENE_MAP)
        look->sign = o->asks ? SIGN_CHOOSE : SIGN_NEXT;
    else if (o->person != NULL)
        look->sign = sign_for(o->person);
    else if (o->hero->first_weapon == WEAPON_MANA_SWORD)
        look->weapon = ICONS_WEAPONS + WEAPON_BEST_SWORD;
    else if (o->hero->first_weapon < HEROES_WEAPONS)
        look->weapon = ICONS_WEAPONS + o->hero->first_weapon;
    if (o->scene == SCENE_MAP && g.map_has_fights)
        look->has_gauge = look_at_gauge(o->hero, &look->gauge);
}

/* The pictures of what the quick menu has. */
static void look_at_panel(Look *look)
{
    const Quick *q = plus_quick(player_here());
    u8 cells[QUICK_CELLS];

    plus_quick_panel(player_here(), cells);
    for (int i = 0; i < QUICK_CELLS; i++) {
        look->cells[i] = cells[i] == QUICK_NONE ? NO_ICON : plus_quick_icon(cells[i]);
        look->cells_ready[i] = plus_quick_ready(PlayerHero(player_here()), q->whose, cells[i]);
        look->cells_lit[i] = cells[i] != QUICK_NONE && plus_quick_row_open(q, cells[i]);
    }
}

/* What is in it, for whom there is something: a spirit, else an item. */
static int icon_for_quick(void)
{
    enum { SPIRIT = 1 };

    return plus_quick_opens(GIRL) || plus_quick_opens(SPRITE_CHILD) ? ICONS_ELEMENTS + SPIRIT : ICONS_ITEMS + g.pack[PACK_ITEMS].thing;
}

static void look_at_piece(const TouchOffers *o, const TouchLayout *l, TouchPiece piece, Look *look)
{
    memset(look, 0, sizeof *look);              /* all of it, as it is compared byte for byte */
    look->across = l->across;
    look->down = l->down;
    look->skin = g.window_skin;
    look->main_colour = canvas_main_colour();
    look->pattern = WindowFindPattern();
    look->pressed = touch_presses(piece);
    look->ready = touch_ready(o, piece);
    look->weapon = NO_ICON;
    look->arrow = arrows[piece];
    look->word = o->word[piece] != NULL ? o->word[piece] : words[piece][japanese];
    switch (piece) {
    case TOUCH_ACT:
        look_at_act(o, look);
        break;
    case TOUCH_PERSON:
        look->sign = sign_for(o->person);
        break;
    case TOUCH_RUN:
        look->sign = SIGN_BOOT;
        break;
    case TOUCH_BLOCK:
        look->sign = SIGN_SHIELD;
        break;
    case TOUCH_RING:
        look_at_face(o->hero, look);
        break;
    case TOUCH_ALLY: case TOUCH_OTHER_ALLY:
        look_at_face(o->ally[piece - TOUCH_ALLY], look);
        break;
    case TOUCH_SECOND:
        look->weapon = ICONS_WEAPONS + RingWeaponNumber(plus_second_weapon(o->hero));
        break;
    case TOUCH_QUICK:
        look->weapon = icon_for_quick();
        break;
    case TOUCH_BAG:
        look->weapon = ICONS_ITEMS + g.pack[PACK_ITEMS].thing;
        break;
    case TOUCH_PANEL:
        look_at_panel(look);
        break;
    case TOUCH_KEEP_FACING:
        look->facing = o->hero->facing;
        break;
    default:
        break;
    }
}

/* ---- the game's pictures ---- */

enum { PICTURE = 16 };                          /* a picture is two tiles by two */

static void put_dot(Canvas *c, int x, int y, u16 colour, bool grey)
{
    const u32 dot = canvas_colour(colour);

    canvas_dot(c, x, y, grey ? canvas_grey(dot) : dot);
}

/* ---- the pieces ---- */

/* A cell of the frame round the weapon, two dots long and two wide, clockwise from the middle of the upper side. */
static void put_gauge_cell(Canvas *c, int cell, const u16 colours[2])
{
    enum { FROM = 7, SIDE = GAUGE_CELLS / 4, LAST = 2 * SIDE };
    const int at = (cell + SIDE / 2) % GAUGE_CELLS, side = at / SIDE, along = at % SIDE * 2;

    for (int i = 0; i < 4; i++) {
        const int a = along + i % 2, b = i / 2;         /* along the side, and from the outer line to the inner */
        const int x = side == 0 ? a : side == 1 ? LAST + 1 - b : side == 2 ? LAST + 1 - a : b;
        const int y = side == 0 ? b : side == 1 ? a : side == 2 ? LAST + 1 - b : LAST + 1 - a;

        put_dot(c, FROM + x, FROM + y, colours[b], false);
    }
}

static void put_gauge(Canvas *c, const Gauge *gauge)
{
    for (int cell = 0; cell < GAUGE_CELLS; cell++)
        put_gauge_cell(c, cell, cell < gauge->cells ? gauge->filled : gauge->below);
}

static void put_facing(Canvas *c, int facing)
{
    const char *arrow = facing == FACING_UP ? "↑" : facing == FACING_DOWN ? "↓" : facing == FACING_RIGHT ? "→" : "←";

    canvas_corners(c, (Area){ 6, 6, 20, 20 });
    canvas_text_centred(c, arrow, (Area){ 0, 8, 32, 16 }, INK_WHITE);
}

static void put_panel(Canvas *c, const Look *look)
{
    enum { CELL = 24, INTO = (CELL - PICTURE) / 2 };

    for (int i = 0; i < QUICK_CELLS; i++) {
        const int x = WINDOW_CELL + i % QUICK_ACROSS * CELL, y = WINDOW_CELL + i / QUICK_ACROSS * CELL;

        if (look->cells[i] == NO_ICON)
            continue;
        canvas_icon(c, look->cells[i], x + INTO, y + INTO, !look->cells_ready[i]);
        if (look->cells_lit[i])
            canvas_corners(c, (Area){ x, y, CELL, CELL });
    }
}

static void put_pause(Canvas *c, TouchSize size)
{
    enum { HALF_HIGH = 4, FROM = 1, WIDE = 2 };

    for (int y = -HALF_HIGH; y < HALF_HIGH; y++)
        for (int x = FROM; x < FROM + WIDE; x++) {
            put_dot(c, size.w / 2 + x, size.h / 2 + y, 0x7FFF, false);
            put_dot(c, size.w / 2 - 1 - x, size.h / 2 + y, 0x7FFF, false);
        }
}

/* A window with what the piece stands for in its middle, and its word, on the lower edge if there is a picture too. */
static void draw_piece(Canvas *c, TouchPiece piece, const Look *look)
{
    enum { TEXT_HIGH = 16 };
    const TouchSize size = touch_size(piece);
    const Area window = { 0, 0, size.w, size.h / WINDOW_CELL * WINDOW_CELL };
    const int middle_x = window.w / 2, middle_y = window.h / 2;
    const int text_y = size.h > window.h ? size.h - TEXT_HIGH + 2 : middle_y - TEXT_HIGH / 2 + 1;

    canvas_clear(c);
    if (piece == TOUCH_PERSON) {
        touch_sign(c, look->sign, size.w / 2, size.h / 2, false);
        return;
    }
    canvas_window(c, window, look->pressed, look->word == NULL || size.h > window.h);     /* behind a picture there are no gaps */
    if (look->has_gauge)
        put_gauge(c, &look->gauge);
    if (look->weapon != NO_ICON)
        canvas_icon(c, look->weapon, middle_x - PICTURE / 2, middle_y - PICTURE / 2, !look->ready);
    if (look->face != NULL)
        canvas_face(c, look->face, look->face_colours, middle_x - PICTURE / 2, middle_y - PICTURE / 2, !look->ready);
    if (look->sign != SIGN_NONE)
        touch_sign(c, look->sign, middle_x, middle_y, !look->ready);
    if (piece == TOUCH_KEEP_FACING)
        put_facing(c, look->facing);
    if (piece == TOUCH_PANEL)
        put_panel(c, look);
    if (piece == TOUCH_PAUSE)
        put_pause(c, size);
    if (look->arrow != NULL)
        canvas_text_centred(c, look->arrow, (Area){ 0, middle_y - TEXT_HIGH / 2, size.w, TEXT_HIGH }, look->ready ? INK_WHITE : INK_GREY);
    if (look->word != NULL)
        canvas_text_centred(c, look->word, (Area){ 0, text_y, size.w, TEXT_HIGH }, look->ready ? INK_WHITE : INK_GREY);
}

/* ---- the stick ---- */

/* The rim's lines from the outside in, as those of a window's frame. */
static u16 rim_colour(float line, bool lit)
{
    enum { LIT = 8 };                           /* the palette of data.menu_colors for a choice */
    static const u8 shades[] = { 0, 1, 2, 1, 0 };
    const u16le *own = &data.window_palettes[data.skin_background_palette[g.window_skin] * 3];

    return lit ? data.menu_colors[LIT * 3 + shades[(int)line]] : own[shades[(int)line]];
}

/* The knob is a ball: a light spot on its upper left, and a step darker at its lower right. */
static u32 ball_colour(u32 colour, float right, float down)
{
    const bool light = hypotf(right + 0.35f, down + 0.35f) < 0.3f, dark = hypotf(right + 0.2f, down + 0.2f) > 0.8f;
    u32 made = 0xFF;

    for (int at = 16; at >= 0; at -= 8) {
        const u32 part = colour >> at & 0xFF;

        made = made << 8 | (light ? part + (0xFF - part) / 2 : dark ? part / 2 : part);
    }
    return made;
}

/* A round window: its dots go by how far they are from the middle in pixels, so that it is round though a dot is wider than high. */
static void draw_round(Canvas *c, TouchSize size, const Look *look, bool knob)
{
    enum { RIM = 5 };
    const float half = (float)(size.h * look->down) / 2;

    canvas_clear(c);
    if (!knob) {
        const int wide = (size.w / WINDOW_CELL + 3) * WINDOW_CELL, high = (size.h / WINDOW_CELL + 3) * WINDOW_CELL;

        canvas_window(c, (Area){ -WINDOW_CELL, -WINDOW_CELL, wide, high }, false, false);       /* its frame is outside */
    }
    for (int y = 0; y < size.h; y++) {
        for (int x = 0; x < size.w; x++) {
            const float over_x = ((float)x + 0.5f - (float)size.w / 2) * (float)look->across;
            const float over_y = ((float)y + 0.5f - (float)size.h / 2) * (float)look->down;
            const float in = (half - hypotf(over_x, over_y)) / (float)look->down;

            if (in < 0)
                canvas_dot(c, x, y, 0);
            else if (in < RIM)
                put_dot(c, x, y, rim_colour(in, look->pressed), false);
            else if (knob)
                canvas_dot(c, x, y, ball_colour(canvas_colour(look->main_colour), over_x / half, over_y / half));
        }
    }
}

/* ---- on the screen ---- */

/* An image is kept by the engine for good, so each piece has one for each size of a dot there has been, and is drawn into it again. */
enum { SCALES = 12 };
typedef struct Shown {
    nshvc_image images[SCALES + 1];
    TouchSize sizes[SCALES + 1];
    Look look;
    TouchPlace at;
    float alpha;
} Shown;
static Shown all_shown[TOUCH_PIECES];

static bool is_round(TouchPiece piece) { return piece == TOUCH_STICK || piece == TOUCH_KNOB; }

/* The stick's size is in points; its picture is as many whole dots as that comes to. */
static TouchSize size_of(TouchPiece piece, const TouchLayout *l)
{
    const TouchPlace *at = &l->piece[piece];

    if (!is_round(piece))
        return touch_size(piece);
    return (TouchSize){ 2 * (int)roundf(at->w / (float)l->across), 2 * (int)roundf(at->h / (float)l->down) };
}

static int scale_of(const TouchLayout *l) { return l->down < SCALES ? l->down : SCALES; }

/* The canvas has two columns for a dot. */
static void take_image(Shown *s, const Canvas *c, TouchSize size, int scale)
{
    const int across = (int)fmaxf(roundf((float)scale * 7 / 12), 1), width = size.w * 2 * across, height = size.h * scale;
    u32 *dots = malloc((size_t)width * (size_t)height * sizeof *dots);

    if (dots == NULL)
        return;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            dots[y * width + x] = c->dot[y / scale][x / across];
    if (s->images[scale].id == 0 || memcmp(&s->sizes[scale], &size, sizeof size) != 0) {
        s->images[scale] = nshvc_image_create((u32)width, (u32)height, NSHVC_IMAGE_RGBA);
        s->sizes[scale] = size;
    }
    nshvc_image_write(s->images[scale], dots);
    free(dots);
}

static void draw_anew(const TouchOffers *o, const TouchLayout *l, TouchPiece piece)
{
    static Canvas canvas;
    Shown *s = &all_shown[piece];
    const TouchSize size = size_of(piece, l);
    const int scale = scale_of(l);
    Look look;

    look_at_piece(o, l, piece, &look);
    if (s->images[scale].id != 0 && memcmp(&look, &s->look, sizeof look) == 0 && memcmp(&s->sizes[scale], &size, sizeof size) == 0)
        return;
    if (is_round(piece))
        draw_round(&canvas, size, &look, piece == TOUCH_KNOB);
    else
        draw_piece(&canvas, piece, &look);
    take_image(s, &canvas, size, scale);
    s->look = look;
}

/* Comes at once and goes slowly: between two pages of a text what is needed again is not away long enough to be missed. */
static float next_alpha(float now, bool there, float full)
{
    const float step = 1.0f / 12;

    return there ? full : fmaxf(now - step, 0);
}

/* The bubble goes up and down a dot, as the game's own cursor does. */
static float bob(const TouchLayout *l) { return g.frame_counter & 0x10 ? (float)l->down : 0; }

static void lay(TouchPiece piece, nshvc_image image, u32 overlay)
{
    const Shown *s = &all_shown[piece];
    const float left = s->at.x - s->at.w, right = s->at.x + s->at.w, top = s->at.y - s->at.h, bottom = s->at.y + s->at.h;

    nshvc_overlay_set(overlay, image, (const float[6]){ left, top, right, top, left, bottom }, s->alpha);
}

void touch_draw(bool hidden)
{
    const bool away = hidden || !touch_shown() || nshvc_display_info().width <= 0;
    u32 overlay = OVERLAY_TOUCH;                /* never so many are seen at once that they do not suffice */
    TouchOffers o;
    TouchLayout l;

    if (!away) {
        o = touch_offers();
        l = touch_layout(&o);
    }
    for (TouchPiece piece = 0; piece < TOUCH_PIECES; piece++) {
        Shown *s = &all_shown[piece];
        const bool there = !away && touch_offered(&o, piece);

        if (there) {
            draw_anew(&o, &l, piece);
            s->at = l.piece[piece];
            if (piece == TOUCH_PERSON)
                s->at.y -= bob(&l);
        }
        s->alpha = away ? 0 : next_alpha(s->alpha, there, piece == TOUCH_PERSON || touch_presses(piece) ? 1 : 0.8f);
        if (s->alpha > 0 && overlay < OVERLAY_NOTICE)
            lay(piece, s->images[scale_of(&l)], overlay++);
    }
    while (overlay < OVERLAY_NOTICE)
        sheet_lift(overlay++);
}
