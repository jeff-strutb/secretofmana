/* object_appear.c: the people and monsters of a map: read in with it, and brought into play near the picture. */
#include "engine/object_appear.h"

#include <string.h>

#include "actor/actor.h"
#include "engine/event_flags.h"
#include "engine/object_animate.h"
#include "engine/map_view.h"
#include "engine/object_ground.h"
#include "engine/objects.h"
#include "engine/views.h"
#include "menu/record_setup.h"
#include "sprite/script_run.h"

/* These kinds are bosses, with programs of their own. */
enum { BOSS_KINDS = 0x57, BOSS_KINDS_END = 0x80 };

static KEEP int place_next;             /* where in the table the search in play goes on */

void ObjectsForgetMap(void)
{
    place_next = 0;
    g.place_count = 0;
    memset(g.places, 0, sizeof g.places);
    g.boss_in_play = false;
    g.object_palettes_swapped = false;
}

/* ---- the map's table ---- */

/*
 * @routine C0:DD55 ObjectPlaceRead
 * WHAT IT DOES: Reads one object of the map's list into its entry of the table; it waits to appear.
 */
static void ObjectPlaceRead(Place *place, const MapObject *object)
{
    *place = (Place){
        .state = PLACE_WAITS,
        .flag = object->flag, .flag_least = object->flag_least, .flag_most = object->flag_most,
        .tile_x = object->tile_x, .tile_y = object->tile_y, .second_plane = object->second_plane,
        .facing = object->facing, .palette = object->palette, .cover = object->cover,
        .kind = object->kind,
        .event = object->event, .event_by = (EventBy)object->event_by, .can_be_pushed = object->can_be_pushed,
        .scriptless = object->scriptless, .stays = object->stays
    };
}

/*
 * @routine C0:DCFC ObjectPlacesRead
 * WHAT IT DOES: Reads the map's list of objects into the table. On the way back to a map they get the places they had before.
 */
static void ObjectPlacesRead(void)
{
    const MapObjects *maps = (const MapObjects *)data_at(SET_MAP_OBJECTS, 0);
    const MapObjects *list = &maps[g.map_number];
    const MapObject *objects = (const MapObject *)(maps + MAPS) + list->first;
    bool as_noted = g.map_arrival_kind & ARRIVAL_AS_NOTED;

    place_next = 0;
    g.place_count = (u8)list->count;            /* 48 at most: the converter sees to that, as the original stops for ever */
    g.map_arrival_kind &= (u8)~ARRIVAL_AS_NOTED;
    for (int i = 0; i < g.place_count; i++) {
        ObjectPlaceRead(&g.places[i], &objects[i]);
    }
    if (g.place_count == 0 || !as_noted) {
        return;
    }
    for (int i = 0; i < PLACES; i++) {
        g.places[i].tile_x = g.way_back.places[i].x;
        g.places[i].tile_y = g.way_back.places[i].y;
        g.places[i].second_plane = g.way_back.places[i].second_plane;
    }
}

void ObjectWritePlace(const Actor *a, Place *place)
{
    place->tile_x = (a->x >> 4) & 0x7F;
    place->tile_y = (a->y >> 4) & 0x7F;
    place->second_plane = a->plane & PLANE_SECOND;
}

/*
 * @routine C0:E2E1 ObjectNotePlace
 * WHAT IT DOES: Writes an object's place back into the map's table, so that it appears again where it was, and frees its entry.
 */
static void ObjectNotePlace(const Actor *a)
{
    Place *place = object_place(a);

    ObjectWritePlace(a, place);
    if (place->state == PLACE_IN_PLAY) {
        place->state = PLACE_WAITS;
    }
}

/* ---- one object appears ---- */

/*
 * @routine C0:DF55 ObjectSetPriority
 * WHAT IT DOES: Sets whether the layers of the map cover an object that has just appeared: as its entry says, or by the ground it
 * stands on.
 */
static void ObjectSetPriority(Actor *a, u8 cover)
{
    enum { PRIORITY = 0x3000, PRIORITY_SHIFT = 12, OVER_BOTH_LAYERS = 2, BY_GROUND_END = 4 };

    a->body_tile &= (u16)~PRIORITY;
    if (cover < BY_GROUND_END) {
        a->body_tile |= OVER_BOTH_LAYERS << PRIORITY_SHIFT;
        ObjectLookUpGround(a);
    } else {
        a->body_tile |= (u16)((cover - BY_GROUND_END) << PRIORITY_SHIFT);
    }
}

/*
 * @routine C0:E038 ObjectLoadKind
 * @routine C0:E034 ObjectLoadKindFar
 * WHAT IT DOES: Loads what belongs to an object's kind: its values, its shape and colours, its pictures; its script starts.
 */
void ObjectLoadKind(Actor *a)
{
    EnemySetUpRecord(a, a->place_kind);
    ObjectLoadLook(a);
    ActorScriptStart(a, a->place_kind);
}

/*
 * @routine C0:DF48 ObjectLoadColoursAndLook
 * @routine C0:DF51 ObjectLoadColoursAndLookFar
 * WHAT IT DOES: Loads an object's colours, then its shape and pictures.
 */
void ObjectLoadColoursAndLook(Actor *a)
{
    ObjectLoadColours(a);
    ObjectLoadKind(a);
}

/* What the object before it in this record left of its movement, its deeds and its animation. */
static void forget_object_before(Actor *a)
{
    a->speed_x = 0;
    a->speed_y = 0;
    a->rise = 0;
    a->stun = 0;
    a->new_frame = 0;
    a->look_flags = 0;
    a->hidden = 0;
    a->frame_time = 0;
    a->slant = 0;
    a->script_next = NULL;
    a->script_start = NULL;
    a->charge_step = 0;
    a->charge_level = 0;
    a->charge_wait = 0;
    a->deed = DEED_NONE;
    a->runs = false;
    a->buttons = 0;
    a->screen_x = 0;
    a->screen_y = 0;
    a->held_form = 0;
    a->held_shift_x = 0;
    a->held_shift_y = 0;
    a->frame = 0;
    a->flags = 0;
    a->met_flags = 0;
    a->player = 0;
    a->blocked = 0;
    a->detour_and_hits = 0;
    a->set_animation = 0;
    a->leaves_for_good = false;
    a->pace = 0;
    a->pace_count = 0;
    a->tremble_time = 0;
    a->pushed_x = 0;
    a->pushed_y = 0;
    a->forced_frame = 0;
    a->forced_time = 0;
    a->event_waits = false;
    a->asleep = false;
    a->lift = 0;
    a->colour_pace = 0;
    a->ground = 0;
    a->ground_event = 0;
    a->tile_calls = false;
    a->tile_new = 0;
    a->tile = 0;
    a->ground_seen = 0;
    a->near_marks = 0;
    a->effect_colours = 0;
    memset(a->gaps, 0, sizeof a->gaps);
    for (int i = 0; i < COUNT(a->gaps); i++) {
        a->gaps[i].across = a->gaps[i].down = 0xFF;     /* far from everybody, until it is measured */
    }
    a->hit_by = 0;
    a->has_hit = 0;
    a->pusher = NULL;
    a->steps_away = 0;
    a->steps_back = NULL;
    a->target = &g.actors[BOY];         /* the original has no "nobody" here */
    a->effect = EFFECT_NONE;
    a->missiles_fly = false;
    a->effect_tiles_new = false;
}

/* The middle of a field, in dots. */
static s16 field_middle(u8 tile)
{
    return (s16)(tile << 4 | 4);
}

/*
 * @routine C0:DF85 ObjectPlaceInArea
 * WHAT IT DOES: Tells whether an object of the map's table lies in the area that is being looked at. A map joins up with itself, both
 * layers at the size of the first.
 */
static bool ObjectPlaceInArea(const Place *place, const MapArea *area)
{
    if (area->whole_map) {
        return true;
    }

    const AreaPart *part = MapViewHidesField(place->second_plane, place->tile_x, place->tile_y) ? &area->screen : &area->view;
    if (ViewsOthersSeeField(place->second_plane, place->tile_x, place->tile_y)) {
        return false;                   /* nobody appears before somebody's eyes */
    }

    int across = place->tile_x - (place->second_plane ? part->second_x : part->first_x);
    int down = place->tile_y - (place->second_plane ? part->second_y : part->first_y);

    if (across < 0) {
        across += g.layer_1_tiles_x;
    }
    if (down < 0) {
        down += g.layer_1_tiles_y;
    }
    /* a place more than a map before the corner counts as far behind it */
    return (u8)across < part->width && (u8)down < part->height;
}

/*
 * @routine C0:DDE3 ObjectAppear
 * WHAT IT DOES: Brings an object of the map into play if its turn has come: the story must allow it, and it must lie in the area, or be one
 * that stays. A boss comes with the boss code. On a map with fights its pictures and colours are loaded; on others they are there
 * already, and it takes one of the four palettes.
 */
static bool ObjectAppear(Actor *a, Place *place, const MapArea *area)
{
    enum { PALETTE_LOW_BITS = 0x0600, PALETTE_SHIFT = 9, PERSON_SHAPE = 16, FIRST_PERSON = 0x80 };

    if (!EventFlagInRange(place) || !(place->stays || ObjectPlaceInArea(place, area))) {
        return false;
    }
    if (place->kind >= BOSS_KINDS && place->kind < BOSS_KINDS_END) {
        g.boss_in_play = true;
        ActorSetupBigEnemies();
        return true;
    }

    a->state = ACTOR_IN_PLAY;
    a->effect_done = 0;
    if (a->asleep) {
        ObjectNotePlace(a);
    }
    forget_object_before(a);
    a->event = place->event;
    a->event_by = place->event_by;
    a->can_be_pushed = place->can_be_pushed;
    a->colours = 0;
    a->palette_cycle.flags = 0;
    a->part_cycle.flags = 0;
    a->spell_waits = false;
    a->place_kind = place->kind;
    a->kind = place->kind;
    a->body_set = place->kind >= FIRST_PERSON ? SET_PERSON_FRAMES : SET_ENEMY_FRAMES;
    a->body_pieces = 0;
    ObjectCopyKindValues(a);

    a->frame_list = (const FrameEntry *)data_at(SET_OBJECT_ANIMATIONS, data.shape_frame_lists[PERSON_SHAPE]);
    a->x = field_middle(place->tile_x);
    a->y = field_middle(place->tile_y);
    a->place = place;
    a->scriptless = place->scriptless;
    a->stays = place->stays;
    place->actor = a;
    place->state = PLACE_IN_PLAY;

    a->plane = place->second_plane ? PLANE_SECOND : 0;
    a->facing = a->body_traits & TRAIT_NO_WALK ? FACING_UP : place->facing;
    a->animation = 0;
    a->animated = ANIMATE_ANEW;

    if (g.map_has_fights) {
        ObjectSetPriority(a, place->cover);
        ObjectLoadColoursAndLook(a);
        return true;
    }
    a->body_tile = (a->body_tile & (u16)~PALETTE_LOW_BITS) | (u16)(place->palette << PALETTE_SHIFT);
    a->colours_at = (u8)((a->body_tile >> PALETTE_SHIFT & 7) * 16 + 1);
    ObjectSetPriority(a, place->cover);
    ActorScriptStart(a, a->place_kind);
    return true;
}

/*
 * @routine C0:DDBE ObjectPlacesSearch
 * WHAT IT DOES: Looks through the table for an object to bring into play in a free record: `tries` entries at most, from `at` on to the
 * table's end; the first that appears ends it.
 */
static void ObjectPlacesSearch(Actor *a, int at, int tries, const MapArea *area)
{
    for (; tries > 0 && at < PLACES && g.places[at].state != PLACE_FREE; at++, tries--) {
        if (g.places[at].state == PLACE_WAITS && ObjectAppear(a, &g.places[at], area)) {
            return;
        }
    }
}

/* ---- when objects appear ---- */

/*
 * @routine C0:DD8B ObjectPlacesFill
 * WHAT IT DOES: Fills the object records with the objects near the picture when a map is entered; a boss who comes has them all.
 */
static void ObjectPlacesFill(void)
{
    int records = g.map_has_fights ? ENEMIES : ACTORS - HEROES;

    for (int i = 0; i < records; i++) {
        MapArea area = ObjectAreaAtStart();

        ObjectPlacesSearch(&g.actors[HEROES + i], 0, g.place_count, &area);
        if (g.boss_in_play) {
            return;
        }
    }
}

/*
 * @routine C0:DCDC ObjectPlacesStart
 * WHAT IT DOES: Sets up all objects of a map that is being entered.
 */
void ObjectPlacesStart(void)
{
    ObjectRecordsClear();
    ObjectPlacesRead();
    ObjectPlacesFill();
}

/*
 * @routine C0:DFD4 ObjectPlacesLookAhead
 * WHAT IT DOES: Looks in play for an object that should appear just outside the picture, for a record that is free. Only an eighth of the
 * table is gone through each time. Nothing while the map is left or the logo is up.
 */
void ObjectPlacesLookAhead(Actor *spare)
{
    if (g.leave_state != 0 || g.logo_stage != LOGO_OFF || (g.map_arrival_kind & ARRIVAL_ENDS_MAP) || g.place_count == 0) {
        return;
    }

    ViewsTurnRound();
    MapArea area = ObjectAreaAhead();
    int some = g.place_count / 8 + 1;

    place_next += some;
    if (place_next >= g.place_count) {
        place_next -= g.place_count;
    }
    ObjectPlacesSearch(spare, place_next, some, &area);
}

/*
 * @routine C0:E00C ObjectReplace
 * WHAT IT DOES: Takes an object out of play and fills its record with the first object of the table that the story allows, wherever it is.
 */
void ObjectReplace(Actor *a)
{
    static const MapArea everywhere = { .whole_map = true };

    if (a->state != ACTOR_FREE) {
        a->state = ACTOR_FREE;
        ObjectNotePlace(a);
    }
    a->asleep = false;
    ObjectPlacesSearch(a, 0, g.place_count, &everywhere);
}
