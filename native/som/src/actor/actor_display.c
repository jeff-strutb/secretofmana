/* actor_display.c: showing a big enemy: with sprites, or as a layer of the screen for the large ones. */
#include "actor/actor.h"

#include "actor/actor_colours.h"
#include "actor/actor_drawing.h"
#include "actor/actor_vblank.h"
#include "plus/plus.h"
#include "video/view.h"

static KEEP bool has_layer;             /* somebody is drawn as the second layer */
static KEEP s16 layer_across, layer_down;    /* and the scroll that shows him, also where the original puts him aside */

static KEEP enum { NOTHING_NEW, NEW_LAYER, NEW_TURNING_LAYER } layer_news;

void ActorLayerChanged(bool turning) { layer_news = turning ? NEW_TURNING_LAYER : NEW_LAYER; }

void ActorLayerForget(void)
{
    layer_news = NOTHING_NEW;
    has_layer = false;
}

/* For a view larger than the screen: the scroll of the second layer. One who is out of sight is put behind the right edge. */
bool ActorLayerPlace(s16 *x, s16 *y)
{
    enum { WIDTH = 256 };

    if (!has_layer)
        return false;
    *x = layer_across >= WIDTH + view.x || layer_across < -WIDTH - view.x ? (s16)(-WIDTH - view.x) : layer_across;
    *y = layer_down;
    return true;
}

/* Where the layer belongs: the actor's place with half its height taken off. */
void ActorNoteLayerPlace(const Actor *a)
{
    g.actor_layer_x = whole(a->boss.place_x);
    g.actor_layer_y = (s16)(whole(a->boss.place_y) - ((u16)whole(a->boss.altitude) >> 1));
}

/*
 * What a new piece of map and the drawing of the actor have in common: both scroll values are the negative of the actor's
 * place on the screen, moved by the picture's own shift. On a map that joins up with itself the screen may be at the seam:
 * then the camera is taken one map height back; in a "New Game +", which goes past the edges, one map width as well.
 */
void ActorScrollLayer(const Actor *a)
{
    enum { SCREEN_LINES = 224 };
    u16 camera = g.map_scroll_y, camera_x = g.map_scroll_x;
    s16 across, down;

    if (plus(PLUS_CENTERED_CAMERA) ? ActorCameraBeforeMap(camera, g.map_wrap_height) : (u16)(g.map_wrap_height - SCREEN_LINES) < camera)
        camera = (u16)(camera - g.map_wrap_height);
    if (ActorCameraBeforeMap(camera_x, g.map_wrap_width))
        camera_x = (u16)(camera_x - g.map_wrap_width);
    across = (s16)-(g.actor_layer_x + g.actor_layer_shift_x - camera_x);
    down = (s16)(g.actor_layer_y + g.actor_layer_shift_y - camera);
    g.actor_layer_scroll_x = (u16)across;
    g.actor_layer_screen_y = (u16)down;
    if (a->boss.look & LOOK_ON_FIRST_LAYER) {
        g.layer_1_shown_x = (u16)across;
        g.layer_1_shown_y = (u16)-down;
    } else {
        g.layer_2_shown_x = (u16)across;
        g.layer_2_shown_y = (u16)-down;
        has_layer = true;
        layer_across = across;
        layer_down = (s16)-down;
    }
}

/*
 * @routine C2:102B ActorPlaceLayer
 * WHAT IT DOES: Scrolls the layer an actor is drawn on so that the actor stands in its place on the map.
 * HOW: On the second layer an actor out of sight to a side gets -272, so that the layer does not come round.
 */
static void place_layer(Actor *a)
{
    enum { LEFT_OF_SCREEN = 272, SEEN_WIDTH = 416 };

    ActorNoteLayerPlace(a);
    ActorScrollLayer(a);
    if (!(a->boss.look & LOOK_ON_FIRST_LAYER)) {
        int from_left = (s16)g.actor_layer_scroll_x + LEFT_OF_SCREEN;

        if (from_left < 0 || from_left >= SEEN_WIDTH)
            g.layer_2_shown_x = (u16)-LEFT_OF_SCREEN;
    }
    ActorPlaceOnScreen(a);
}

/* Sends the layer's new picture, if there is one. Its movement can have given the actor another, so this comes after that. */
static void send_layer(const Actor *a)
{
    if (!(a->boss.look & LOOK_IS_LAYER))
        return;
    if (layer_news == NEW_LAYER)
        ScreenSendLayerMap();
    else if (layer_news == NEW_TURNING_LAYER)
        ScreenSendTurnLayer();
    layer_news = NOTHING_NEW;
}

/*
 * @routine C2:10AC ActorRunColourOrders
 * WHAT IT DOES: Carries out the orders for the colours that stand in an actor's record.
 * HOW: The second is only looked at when there is a first, and it is carried out before it.
 */
void ActorRunColourOrders(Actor *a)
{
    ColourOrders *orders = &a->colour_orders;

    if (orders->order == 0)
        return;
    if (orders->second_order != 0)
        ActorColourOrder(a, &orders->second_order, orders->second_number);
    ActorColourOrder(a, &orders->order, orders->number);
}

/*
 * @routine C2:0F91 ActorShowOne
 * @routine C2:023A ActorShowOneFar
 * WHAT IT DOES: Draws one actor.
 * HOW: The layer of one that has one is placed first. Behind a menu only those of the first slots are drawn any further,
 * as the others' tiles are gone. Then come its orders for the colours, its movement, and its sprites; one that flickers has
 * them only every second time.
 */
void ActorShowOne(Actor *a)
{
    actor_look_seen = a->boss.look;
    if (a->boss.look & LOOK_IS_LAYER)
        place_layer(a);
    if (g.menu_draws && !(a->boss.look & LOOK_FIRST_SLOTS)) {
        send_layer(a);
        return;
    }
    ActorRunColourOrders(a);
    ActorStep(a);
    send_layer(a);
    if (a->boss.flags & ACTOR_FLICKERS) {
        a->boss.flags ^= ACTOR_FLICKER_TURN;
        if (!(a->boss.flags & ACTOR_FLICKER_TURN))
            return;
    }
    ActorShow(a);
}
