/* views.c: see views.h. */
#include "engine/views.h"

#include <stdlib.h>
#include <string.h>

#include "engine/frame_sprites.h"
#include "engine/map_parts.h"
#include "engine/map_picture.h"
#include "engine/map_run.h"
#include "engine/map_screen.h"
#include "engine/map_view.h"
#include "engine/object_draw.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/screen_fades.h"
#include "engine/vertical_blank.h"
#include "system/frame.h"
#include "system/step.h"
#include "video/view.h"

enum { NO_VIEW = 0xFF };

/* What of g belongs to a view: the places of both layers, and how those go that move by themselves. */
typedef struct Camera {
    u16 scroll_x[LAYERS], scroll_y[LAYERS], shown_x[LAYERS], shown_y[LAYERS], edge_x[LAYERS], edge_y[LAYERS];
    LayerMotion motion[LAYERS][DIRECTIONS];
} Camera;

static KEEP Camera cameras[MACHINES];   /* that of the view in g is out of date */
static KEEP bool apart;
static KEEP bool in_net;
static KEEP u8 main_view, loaded;       /* the view in g */
static KEEP u8 round;
static KEEP u8 machine_of[PLAYERS];
static KEEP u8 view_of[HEROES];         /* as it was in the last frame; NO_VIEW: he was not in play */

bool ViewsApart(void) { return apart; }

void ViewsSeats(const struct Seats *seats, bool in_net_game)
{
    memcpy(machine_of, seats->machine, sizeof machine_of);
    in_net = in_net_game;
}

void ViewsForget(void)
{
    apart = false;
    main_view = loaded = 0;
}

/* ---- the camera in g ---- */

static Camera camera_in_g(void)
{
    Camera c;

    memset(&c, 0, sizeof c);
    for (int i = 0; i < LAYERS; i++) {
        const MapLayer layer = MapLayerOf(i);

        c.scroll_x[i] = *layer.scroll_x;
        c.scroll_y[i] = *layer.scroll_y;
        c.shown_x[i] = *layer.shown_x;
        c.shown_y[i] = *layer.shown_y;
        c.edge_x[i] = *layer.edge_x;
        c.edge_y[i] = *layer.edge_y;
    }
    memcpy(c.motion, g.layer_motion, sizeof c.motion);
    return c;
}

static void camera_to_g(const Camera *c)
{
    for (int i = 0; i < LAYERS; i++) {
        const MapLayer layer = MapLayerOf(i);

        *layer.scroll_x = c->scroll_x[i];
        *layer.scroll_y = c->scroll_y[i];
        *layer.shown_x = c->shown_x[i];
        *layer.shown_y = c->shown_y[i];
        *layer.edge_x = c->edge_x[i];
        *layer.edge_y = c->edge_y[i];
    }
    memcpy(g.layer_motion, c->motion, sizeof g.layer_motion);
}

/* Without its objects. */
static void load(int which)
{
    if (which == loaded)
        return;
    cameras[loaded] = camera_in_g();
    camera_to_g(&cameras[which]);
    loaded = (u8)which;
}

static void place_all(void)
{
    for (int i = 0; i < ACTORS; i++)
        if (g.actors[i].state != ACTOR_FREE)
            ObjectFindOnScreen(&g.actors[i]);
}

static void turn_to(int which)
{
    if (!apart || which == loaded)
        return;
    load(which);
    place_all();
}

/* ---- whose view ---- */

/* The one the others follow (party_follow.c). */
static Actor *leader(void)
{
    enum { HEROES_BITS = 7 };

    for (int player = 0; player < PLAYERS; player++) {
        const u8 bits = g.player_hero_bits[player] & HEROES_BITS;

        if (bits != 0)
            return &g.actors[bits / 2];
    }
    return &g.actors[BOY];
}

static int view_of_hero(const Actor *hero)
{
    if (hero->player == 0)
        hero = leader();
    return hero->player != 0 ? machine_of[hero->player - 1] : 0;
}

bool ViewsTogether(const Actor *one, const Actor *other) { return !apart || view_of_hero(one) == view_of_hero(other); }

/* Somebody is led in it. */
static bool is_played(int which)
{
    for (int i = 0; i < HEROES; i++)
        if (actor_in_play(&g.actors[i]) && g.actors[i].player != 0 && machine_of[g.actors[i].player - 1] == which)
            return true;
    return false;
}

static int views_played(void)
{
    int count = 0;

    for (int which = 0; which < MACHINES; which++)
        count += is_played(which);
    return count;
}

static Camera camera_of(int which) { return which == loaded ? camera_in_g() : cameras[which]; }

/* From the middle of a picture so long, the shorter way round. */
static int from_middle(int at, int scroll, int size, int length)
{
    int off = (at - scroll - length / 2) % size;

    if (off < 0)
        off += size;
    return off > size / 2 ? size - off : off;
}

/* How many dots past the edge of a view's picture a place is; 0: it is in it. */
static int past_edge(int which, bool second, int x, int y)
{
    const Camera c = camera_of(which);
    const int across = from_middle(x, c.scroll_x[second], g.map_wrap_width, SCREEN_ACROSS) - SCREEN_ACROSS / 2 - view.x;
    const int down = from_middle(y, c.scroll_y[second], g.map_wrap_height, SCREEN_DOWN) - SCREEN_DOWN / 2 - view.y;
    const int most = across > down ? across : down;

    return most > 0 ? most : 0;
}

static int view_for(const Actor *a)
{
    int best = main_view, least = -1;

    if (actor_is_hero(a))
        return view_of_hero(a);
    for (int which = 0; which < MACHINES; which++) {
        if (!is_played(which))
            continue;
        const int off = past_edge(which, a->plane & PLANE_SECOND, a->x, a->y);

        if (least < 0 || off < least) {
            least = off;
            best = which;
        }
    }
    return best;
}

void ViewsTurnTo(const Actor *a)
{
    if (apart)
        turn_to(view_for(a));
}

void ViewsTurnToMain(void) { turn_to(main_view); }

void ViewsTurnRound(void)
{
    if (!apart)
        return;
    do
        round = (u8)((round + 1) % MACHINES);
    while (!is_played(round));
    turn_to(round);
}

const Actor *ViewsHero(void)
{
    if (!apart)
        return NULL;
    for (int i = 0; i < HEROES; i++)
        if (actor_in_play(&g.actors[i]) && g.actors[i].player != 0 && view_of_hero(&g.actors[i]) == loaded)
            return &g.actors[i];
    return leader();
}

static bool others_see(bool second, int x, int y, int margin)
{
    for (int which = 0; apart && which < MACHINES; which++)
        if (which != loaded && is_played(which) && past_edge(which, second, x, y) <= margin)
            return true;
    return false;
}

bool ViewsOthersSee(const Actor *a, int margin) { return others_see(a->plane & PLANE_SECOND, a->x, a->y, margin); }

bool ViewsOthersSeeField(bool second_plane, u8 column, u8 row)
{
    enum { REACHES = 32 };              /* how far a body stands out of its field */

    return others_see(second_plane, column * FIELD_DOTS, row * FIELD_DOTS, REACHES);
}

void ViewsEach(void (*what)(void))
{
    const int before = loaded;

    if (!apart) {
        what();
        return;
    }
    for (int which = 0; which < MACHINES; which++) {
        if (!is_played(which))
            continue;
        load(which);
        what();
    }
    load(before);
    place_all();
}

/* ---- the main one ---- */

static void draw_objects(void)
{
    ObjectSortDrawOrder();
    SpriteBeginFrame();
    ObjectDrawAll();
    SpriteHideLeftOver();
}

static void draw_picture(void)
{
    MapPictureDraw();
    for (int i = 0; i < LAYERS; i++) {          /* no edge has been passed since */
        const MapLayer layer = MapLayerOf(i);

        *layer.edge_x = (u16)(*layer.scroll_x - *layer.scroll_x % FIELD_DOTS);
        *layer.edge_y = (u16)(*layer.scroll_y - *layer.scroll_y % FIELD_DOTS);
    }
}

static void set_main(int which)
{
    if (which == main_view) {
        turn_to(which);
        return;
    }
    main_view = (u8)which;
    turn_to(which);
    MapViewTurned();
    draw_picture();
}

void ViewsLead(const Actor *a)
{
    if (!apart || view_for(a) == main_view) {
        ViewsTurnToMain();
        return;
    }
    set_main(view_for(a));
    draw_objects();
    SpriteBeginFrame();                         /* the frame it is in the middle of draws its own */
    g.blank_wanted |= WANT_FRAME;
}

/* ---- one view or several ---- */

static bool can_be_apart(void)
{
    enum { HELD_BY_EVENT = 0x80 };

    return in_net && g.event_flags[0] != 0 && !(g.hold_marks & HELD_BY_EVENT) && g.party_gathering == 0 && g.leave_state == 0 && !g.boss_in_play
        && g.map_screen_mode == TWO_LAYERS && g.logo_stage == LOGO_OFF && !(g.map_arrival_kind & ARRIVAL_ENDS_MAP) && g.door_number != 0
        && !(g.screen_effects & SCREEN_TO_HERO) && views_played() > 1;
}

/* He is far from the others of his view: he is put where they are. */
static void bring(Actor *hero, const Actor *to)
{
    if (hero == to)
        return;
    hero->x = to->x;
    hero->y = to->y;
    hero->plane = to->plane;
    hero->priority = to->priority;
    hero->tile = to->tile;
    hero->ground = to->ground;
    hero->ground_seen = to->ground_seen;
    hero->ground_event = to->ground_event;
    hero->blocked = 0;
    if (hero->player == 0) {
        hero->speed_x = 0;
        hero->speed_y = 0;
    }
}

static bool is_far(const Actor *hero)
{
    enum { WALKS_BACK = 24 };

    return past_edge(view_of_hero(hero), hero->plane & PLANE_SECOND, hero->x, hero->y) > WALKS_BACK;
}

/* Another one who is led in the same view. */
static const Actor *led_beside(const Actor *hero)
{
    for (int i = 0; i < HEROES; i++) {
        const Actor *other = &g.actors[i];

        if (other != hero && actor_in_play(other) && other->player != 0 && view_of_hero(other) == view_of_hero(hero))
            return other;
    }
    return NULL;
}

/* One view again, that of the hero it is about. */
static void unite(void)
{
    const Actor *to = g.led_hero != NULL && actor_in_play(g.led_hero) ? g.led_hero : leader();

    set_main(view_of_hero(to));
    apart = false;
    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];

        if (actor_in_play(hero) && past_edge(loaded, hero->plane & PLANE_SECOND, hero->x, hero->y) > 0)
            bring(hero, to);
    }
    place_all();
}

static void divide(void)
{
    const Camera one = camera_in_g();

    for (int which = 0; which < MACHINES; which++)
        cameras[which] = one;
    for (int i = 0; i < HEROES; i++)
        view_of[i] = NO_VIEW;
    main_view = loaded = (u8)view_of_hero(leader());
    apart = true;
}

/* Who changes his hero, comes or goes finds him in the view where he was. */
static void follow_changes(void)
{
    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];
        const int which = view_of_hero(hero), before = view_of[i];

        if (!actor_in_play(hero)) {
            view_of[i] = NO_VIEW;
            continue;
        }
        view_of[i] = (u8)which;
        if (which != before && before != NO_VIEW && hero->player != 0 && led_beside(hero) == NULL) {
            const Camera c = camera_of(before);

            if (which == loaded)
                camera_to_g(&c);
            else
                cameras[which] = c;
        }
    }
    for (int i = 0; i < HEROES; i++) {
        Actor *hero = &g.actors[i];

        if (!actor_in_play(hero) || !is_far(hero))
            continue;
        if (hero->player == 0)
            bring(hero, leader());
        else if (led_beside(hero) != NULL)
            bring(hero, led_beside(hero));
    }
}

void ViewsKeep(void)
{
    const Actor *about;

    if (!can_be_apart()) {
        if (apart)
            unite();
        return;
    }
    if (!apart)
        divide();
    ViewsTurnToMain();
    follow_changes();
    about = g.event_state != EVENT_NONE && g.led_hero != NULL && actor_in_play(g.led_hero) ? g.led_hero : leader();
    set_main(view_of_hero(about));
    place_all();
}

/* ---- the picture of one machine ---- */

static struct { int across, down; } offset;     /* of this machine alone, for its touch controls */
static bool in_place;

void ViewsTakenBack(void) { in_place = false; }

void ViewsOffset(int *across, int *down)
{
    *across = in_place ? 0 : offset.across;
    *down = in_place ? 0 : offset.down;
}

ViewShown ViewsShow(int machine)
{
    const Actor *hero;
    int x, y;

    in_place = true;
    if (!apart || !game_is_on_map()) {
        offset.across = offset.down = 0;
        return VIEW_IS_THERE;
    }
    if (!is_played(machine))                    /* he only watches */
        machine = view_of_hero(leader());
    if (!MapFrameIsOver())
        return machine == main_view ? VIEW_IS_THERE : VIEW_WAITS;
    ViewsTurnToMain();
    hero = leader();
    x = hero->screen_x;
    y = hero->screen_y;
    turn_to(machine);
    offset.across = hero->screen_x - x;
    offset.down = hero->screen_y - y;
    MapViewTurned();
    draw_picture();
    draw_objects();
    ScreenShowView();
    return VIEW_MADE;
}
