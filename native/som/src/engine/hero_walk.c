/* hero_walk.c: the heroes' steps, the ground under them, and the edges of the picture that hold the party together. */
#include "engine/object_walk.h"

#include "engine/map_scroll.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/views.h"
#include "plus/plus.h"
#include "video/view.h"

enum {
    HERO_WIDTH = 12,
    HELD_BY_SPELL = 0x40, HELD_BY_EVENT = 0x80         /* g.hold_marks */
};

/* A part of the screen, from its first dots across and down to those behind the last. */
typedef struct Middle { s16 left, right, top, bottom; } Middle;

/* The middle of the screen, outside which the picture has to scroll. */
static const Middle middle = { 0x38, 0xC8, 0x48, 0xB0 };

/* The same in a "New Game +": smaller, so that more is seen of what lies ahead, or hardly anything. */
static const Middle *scrolls_outside(void)
{
    static const Middle sooner = { 0x5B, 0xA3, 0x61, 0x94 }, at_once = { 0x7F, 0x81, 0x7B, 0x7D };

    return plus(PLUS_CENTERED_CAMERA) ? &at_once : plus(PLUS_SCROLL_HACK) ? &sooner : &middle;
}

/* Where a hero has to stay: in the middle, or in a "New Game +" just in sight. */
static Middle stays_inside(void)
{
    if (!plus(PLUS_WALK_TO_EDGES_OF_SCREEN))
        return middle;
    return (Middle){ (s16)(0x09 - view.x), (s16)(0xF7 + view.x), (s16)(0x20 - view.y), (s16)(0xC2 + view.y) };
}

/* How far a place on the map is from the edge of the picture. */
static int place_on_screen(int at, int camera, int map_size)
{
    enum { NEAR = 128 };
    int seen = at < camera ? at - camera + map_size : at - camera;

    /* Who may walk to the edges can be a little before the first dot as well. */
    if (plus(PLUS_WALK_TO_EDGES_OF_SCREEN) && seen >= SCREEN_ACROSS + view.x && seen >= map_size - NEAR - view.x)
        seen -= map_size;
    return seen;
}

/* Whether a step that ends at `at` leads out of the middle of the screen, on the side it goes to. */
static bool leaves_middle(int at, int step, int camera, int map_size, int low, int high)
{
    int seen = place_on_screen(at, camera, map_size);
    return step < 0 ? seen < low : seen >= high;
}

/*
 * @routine C0:D962 ObjectWalkWouldScrollAcross
 * WHAT IT DOES: Tells whether a hero's step to the side would scroll the picture.
 * HOW: It does when the step ends less than 56 dots from the left edge, going left, or 200 and more, going right.
 */
static bool ObjectWalkWouldScrollAcross(const ObjectStep *step)
{
    int at = place_after(step->from_x, step->across, g.map_wrap_width);
    return leaves_middle(at, step->across, step->camera_x, g.map_wrap_width, stays_inside().left, stays_inside().right);
}

/*
 * @routine C0:D9E8 ObjectWalkWouldScrollDown
 * WHAT IT DOES: Tells whether a hero's step up or down would scroll the picture.
 * HOW: It does when the step ends less than 72 dots from the top, going up, or 176 and more, going down.
 */
static bool ObjectWalkWouldScrollDown(const ObjectStep *step)
{
    int at = place_after(step->from_y, step->down, g.map_wrap_height);
    return leaves_middle(at, step->down, step->camera_y, g.map_wrap_height, stays_inside().top, stays_inside().bottom);
}

/* "New Game +": whom no player leads does not hold the picture. He is fetched when he is out of sight. */
static bool has_no_say(const Actor *hero)
{
    return plus(PLUS_CPUS_DONT_BLOCK_SCREEN) && hero->player == 0 && hero->player_waits == 0;
}

/* Takes a part of a step back when the scrolling it makes would bring a hero, who stands at `place`, out of the middle of the
   screen. Hands back whether he would go out on the right or below; one who is absent has no say and leaves `before`. */
static bool hold_back(const Actor *hero, bool before, s8 *part, int place, int camera, int map_size, int low, int high)
{
    if (!actor_in_play(hero))
        return before;
    int seen = place_on_screen(place_after(place, -*part, map_size), camera, map_size);
    if (seen < low || seen >= high)
        *part = 0;
    return seen >= high;
}

/*
 * @routine C0:D9AE ObjectWalkHoldAcross
 * WHAT IT DOES: Takes back a step to the side when it would push one of the other two heroes to the edge of the screen.
 * HOW: Each has to stay between 56 and 199 dots from the left. The answer is that of the last one asked, and yes when
 * there is no other hero.
 */
static bool ObjectWalkHoldAcross(ObjectStep *step)
{
    bool pushed = !ViewsApart();        /* with nobody else in his view he does slide along walls */
    s8 scroll = step->across;

    for (Actor *hero = &g.actors[0]; actor_is_hero(hero); hero++) {
        if (hero == step->a || has_no_say(hero) || !ViewsTogether(hero, step->a))
            continue;
        s8 part = scroll;
        pushed = hold_back(hero, pushed, &part, hero->x, step->camera_x, g.map_wrap_width, stays_inside().left, stays_inside().right);
        if (part == 0)
            step->across = 0;
    }
    return pushed;
}

/*
 * @routine C0:DA34 ObjectWalkHoldDown
 * WHAT IT DOES: Takes back a step up or down when it would push one of the other two heroes to the edge of the screen.
 * HOW: As for a step to the side, with 72 and 175 dots from the top.
 */
static bool ObjectWalkHoldDown(ObjectStep *step)
{
    bool pushed = !ViewsApart();
    s8 scroll = step->down;

    for (Actor *hero = &g.actors[0]; actor_is_hero(hero); hero++) {
        if (hero == step->a || has_no_say(hero) || !ViewsTogether(hero, step->a))
            continue;
        s8 part = scroll;
        pushed = hold_back(hero, pushed, &part, hero->y, step->camera_y, g.map_wrap_height, stays_inside().top, stays_inside().bottom);
        if (part == 0)
            step->down = 0;
    }
    return pushed;
}

/*
 * @routine C0:D6C8 ObjectWalkKeepTogether
 * WHAT IT DOES: Takes back the part of a hero's step that would scroll another hero off the screen.
 * HOW: Across and down apart. Only a step that leaves the middle of the screen scrolls it; a hero whom no player leads may not
 * take it at all, one who is led may when both others stay in sight. Nothing is done while the map is being left.
 *
 * The answer decides whether a step may be turned aside along a wall, and it is not simply whether something was
 * taken back: it is yes after a refused step of a follower, else what the last hero asked for said, who only counts when he
 * would have gone out on the right or below. For a hero who is alone it is yes wherever the picture would scroll: he does
 * not slide along walls there. The original does so.
 */
static bool ObjectWalkKeepTogether(ObjectStep *step)
{
    bool held = false;
    bool led = step->a->player != 0;

    if (g.leave_state != 0)
        return false;
    if (step->across != 0 && ObjectWalkWouldScrollAcross(step)) {
        held = true;
        if (led)
            held = ObjectWalkHoldAcross(step);
        else
            step->across = 0;
    }
    if (step->down == 0)
        return held;
    if (!ObjectWalkWouldScrollDown(step))
        return false;
    if (led)
        return ObjectWalkHoldDown(step);
    step->down = 0;
    return true;
}

/* Whether a hero walks through everything: by flag 1, while the party walks off a map or onto it, or while an event has the
   party. */
static bool walks_freely(void)
{
    enum { WALKS_THROUGH_WALLS = 1, STEPS_AT_DOOR = 5 };

    if (g.event_flags[WALKS_THROUGH_WALLS] & 1)
        return true;
    if ((g.leave_state & LEAVING_WALKS) && g.map_walk_way < STEPS_AT_DOOR)
        return true;
    if ((g.hold_marks | g.party_gathering) & HELD_BY_EVENT)
        return true;
    if (g.event_state == EVENT_NONE)
        return false;
    return ((g.actors[0].look_flags | g.actors[1].look_flags | g.actors[2].look_flags) & OBJECT_HIDDEN) != 0;
}

/* A step along a wall was turned aside: what is left of the way the hero wanted to go must still not take the party apart.
   True when it would. */
static bool aside_goes_too_far(ObjectStep *step, bool aside_across, bool aside_down)
{
    if (aside_across) {
        if (step->across == 0)
            return false;
        s8 down = step->down;
        step->down = 0;
        if (ObjectWalkKeepTogether(step))
            return true;
        step->down = down;
    } else if (aside_down) {
        if (step->down == 0)
            return false;
        s8 across = step->across;
        step->across = 0;
        if (ObjectWalkKeepTogether(step))
            return true;
        step->across = across;
    }
    return false;
}

/*
 * @routine C0:D74F ObjectWalkTryGround
 * WHAT IT DOES: Tries an object's step against the map and looks at the tile it comes to stand on.
 * HOW: The test of the walls may turn the step aside. The tile's level, when below 3, becomes the object's; from 3 on only the
 * mark of a crossing goes. A tile that leads from one plane to the other changes the plane when it is entered, and the
 * mark is set so that it changes only once.
 */
bool ObjectWalkTryGround(ObjectStep *step)
{
    if (!actor_is_hero(step->a) || !walks_freely()) {
        bool aside_across = false, aside_down = false;

        if (!ObjectCheckStep(step, &aside_across, &aside_down))
            return false;
        if (actor_is_hero(step->a) && aside_goes_too_far(step, aside_across, aside_down)) {
            step->across = 0;
            step->down = 0;
            return false;
        }
    }

    int column = place_after(step->from_x, step->across, g.map_wrap_width) / 16;
    int row = place_after(step->from_y, step->down, g.map_wrap_height) / 16;
    step->tile = map_tile_at(step->plane, column, row);
    step->ground = ground_of_tile(step->plane, step->tile);

    if (step->ground->flags & GROUND_BETWEEN_PLANES) {
        if (!(step->plane & PLANE_CROSSING))
            step->plane = ((step->plane ^ (PLANE_SECOND | PLANE_CROSSING)) & 0xF8);
        return true;
    }
    u8 level = step->ground->flags & GROUND_PLANE;
    if (level >= PLANE_LEVEL)
        step->plane &= (u8)~PLANE_CROSSING;
    else
        step->plane = (step->plane & 0xF0) | level;
    return true;
}

/* "New Game +": whether the picture may go along with a hero's step now that all of it may be walked on: only with one whom a player
   leads, and as long as it takes nobody else who has a say out of sight. */
static bool may_scroll(const Actor *hero, int step, bool down)
{
    if (hero->player == 0 && hero->player_waits == 0)
        return false;
    for (const Actor *other = &g.actors[0]; actor_is_hero(other); other++) {
        if (other == hero || !actor_in_play(other) || has_no_say(other))
            continue;
        int seen = down ? other->screen_y : other->screen_x;
        if (step > 0 ? seen < (down ? stays_inside().top : stays_inside().left)
            : seen >= (down ? stays_inside().bottom : stays_inside().right))
            return false;
    }
    return true;
}

static int dot_further(s8 part) { return part < 0 ? part - 1 : part + 1; }

/*
 * @routine C0:D890 ObjectWalkTakeStep
 * WHAT IT DOES: Carries out a step: the object's place, plane and ground change, and for a hero it is worked out how far the
 * picture has to scroll.
 * HOW: On a tile between two planes a follower takes the plane of the hero the others go by. What the ground does is noted when
 * it is new. The step is the scrolling, unless the hero is still in the middle of the screen. An object that is no hero does not
 * scroll, and in the last fight nobody does.
 */
void ObjectWalkTakeStep(const ObjectStep *step)
{
    enum { FIRST_PERSON_KIND = 0x80, MAP_LAST_FIGHT = 0x0FD };
    Actor *a = step->a;
    bool hero = actor_is_hero(a);
    const bool scrolls = hero && g.map_number != MAP_LAST_FIGHT;
    bool faster = plus(PLUS_QUICKER_ENEMIES) && g.map_has_fights && a->kind < FIRST_PERSON_KIND;

    a->plane = step->plane;
    if (hero && (step->plane & PLANE_CROSSING) && a->player == 0) {
        /* before anybody has led, the first hero counts as the leader */
        const Actor *leader = g.leader_record != NULL ? g.leader_record : &g.actors[0];
        a->plane = (step->plane & (u8)~PLANE_SECOND) | (leader->plane & PLANE_SECOND);
    }
    if (step->ground->edge != a->ground_seen) {
        a->ground_seen = step->ground->edge;
        a->ground = step->ground->edge;
        a->ground_event = step->ground->other;
    }

    s8 across = ObjectHeldFast(a) ? 0 : step->across, down = ObjectHeldFast(a) ? 0 : step->down;
    g.scroll_step_x = across;
    if (across != 0) {
        a->x = place_after(a->x, faster ? dot_further(across) : across, g.map_wrap_width);
        if (!scrolls || !leaves_middle(a->x, across, step->camera_x, g.map_wrap_width, scrolls_outside()->left, scrolls_outside()->right)
            || (hero && plus(PLUS_WALK_TO_EDGES_OF_SCREEN) && !may_scroll(a, across, false)))
            g.scroll_step_x = 0;
    }
    g.scroll_step_y = down;
    if (down != 0) {
        a->y = place_after(a->y, faster ? dot_further(down) : down, g.map_wrap_height);
        if (!scrolls || !leaves_middle(a->y, down, step->camera_y, g.map_wrap_height, scrolls_outside()->top, scrolls_outside()->bottom))
            g.scroll_step_y = 0;
        if (hero && plus(PLUS_WALK_TO_EDGES_OF_SCREEN) && !may_scroll(a, down, true))
            g.scroll_step_y = 0;
    }
}

/*
 * @routine C0:D65D ObjectWalkHeroStep
 * WHAT IT DOES: Tries a hero's step and carries it out, or counts how often a follower was held up.
 * HOW: The step is first cut where it would take the party apart, then tried against the map. When it works out, a hero
 * led by a player notes the number of a new tile, and a tile for heroes only asks for what it does; not while the map is
 * being left, an event runs or he is hidden. The tile gives his priority in the picture. Then the place changes and the
 * picture scrolls. When the step fails, a hero led by nobody and not stunned was held up once more.
 */
static void ObjectWalkHeroStep(ObjectStep *step)
{
    Actor *a = step->a;

    (void)ObjectWalkKeepTogether(step);
    if (!ObjectWalkTryGround(step)) {
        if (a->player == 0 && a->stun == 0)
            a->blocked++;
        return;
    }

    if (g.leave_state == 0 && g.event_state == EVENT_NONE && a->player != 0 && !(a->look_flags & OBJECT_HIDDEN)) {
        if (step->tile != a->tile) {
            a->tile_new = step->tile;
            a->tile = step->tile;
        }
        if (step->ground->flags & GROUND_HEROES_ONLY) {
            g.led_hero = a;
            a->tile_calls = true;
        }
    }
    a->blocked = 0;
    ObjectTakePriority(step);
    ObjectWalkTakeStep(step);
    MapScrollAfterHero(a->plane & PLANE_SECOND);
}

/*
 * @routine C0:D5ED ObjectWalkHero
 * WHAT IT DOES: Moves one hero by his speed.
 * HOW: Nothing for a hero who is not to act or is absent.
 */
static void ObjectWalkHero(Actor *a, const TileGround **ground)
{
    enum { HIDDEN_BUT_MOVES = 0x80 };
    ObjectStep step = { .ground = *ground };

    if (a->hidden != 0 && !(a->hidden & HIDDEN_BUT_MOVES))
        return;
    if (ObjectStepBegin(&step, a, HERO_WIDTH))
        ObjectWalkHeroStep(&step);
    *ground = step.ground;
}

/*
 * @routine C0:D5C0 ObjectWalkParty
 * WHAT IT DOES: Moves the three heroes and then the other objects by their speeds.
 * HOW: Left out while a great spell holds everybody. What the heroes meet is looked at first.
 */
void ObjectWalkParty(void)
{
    const TileGround *ground = &object_no_ground;

    if (g.hold_marks & HELD_BY_SPELL)
        return;
    ObjectMeetAll();
    for (int i = 0; i < HEROES; i++) {
        ViewsTurnTo(&g.actors[i]);
        ObjectWalkHero(&g.actors[i], &ground);
    }
    ViewsTurnToMain();
    ObjectWalkOthers(ground);
}
