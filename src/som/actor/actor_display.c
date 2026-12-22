/* Showing the actors of this bank: as sprites, or as a layer of the screen for the large ones. */
#include "som.h"

/*
 * @routine C2:023A ActorShowOneFar
 * WHAT IT DOES: Draws one actor for a caller in another bank.
 * HOW: The original saves the registers and sets this bank's direct page around the drawing.
 * WAITS: no.
 * Entry: record, the actor's record counted from $E000. Exit: what the drawing hands back.
 */
u8 ActorShowOneFar(u16 record)
{
    return ActorShowOne(record);
}

/*
 * @routine C2:0250 ActorStepBetweenFar
 * WHAT IT DOES: Moves and draws the actors that take turns, for a caller in another bank.
 * HOW: The original saves the registers and sets this bank's direct page around the drawing.
 * WAITS: no.
 * Entry: nothing. Exit: a leftover of the drawing.
 */
u8 ActorStepBetweenFar(void)
{
    return ActorStepBetween();
}

/*
 * @routine C2:0F91 ActorShowOne
 * WHAT IT DOES: Draws one actor.
 * HOW: Makes it the running actor. With flag 8 it is a layer, whose place is set first. While bit 6 of $ED
 * is clear an actor without flag $1000 is not drawn any further. Its orders for the colours and its movement
 * routine are run. With bit 2 of $70 it flickers: bit 1 is turned over each time and the sprites are only
 * made every second time. The sprites go on from the game's own count, whose two values, the next sprite
 * and the bit and byte for its ninth x bit, are taken over and handed back; $0FAC tells that this was
 * done.
 * WAITS: no.
 * Entry: record, the actor's record counted from $E000. Exit: a leftover.
 */
u8 ActorShowOne(u16 record)
{
    u16 self = (u16)(record + 0xE000);
    u16 flags, sprite, in_byte;
    u8 bit;

    wr16(actor_now_number, record);
    wr16(actor_now, self);
    wr16(actor_pieces_now, (u16)(((u16)(self - 0xE600) >> 2) + 0xF800));
    flags = rd16(actor_look + self);
    wr16(actor_now_look, flags);
    if ((flags & 0x0008) != 0) {
        ActorPlaceLayer(self);
    }
    self = rd16(actor_now);
    if ((rd16(map_has_fights) & 0x0040) != 0) {
        flags = rd16(actor_look + self);
        if ((flags & 0x1000) == 0) {
            return LO(flags);
        }
    }
    self = ActorRunColourOrders(self);
    ActorStep(self);
    self = rd16(actor_now);
    flags = rd16(actor_flags + self);
    if ((flags & 0x0004) != 0) {
        if ((flags & 0x0002) != 0) {
            flags = 0x0002 ^ rd16(actor_flags + self);
            wr16(actor_flags + self, flags);
            return LO(flags);
        }
        set16(actor_flags + self, 0x0002);
    }

    wr16(actor_next_sprite, rd16(actor_step_flags) >> 2);
    wr16(unread_sprite_high_place, rd16(actor_hit_by));
    wr16(unread_sprite_constant, 0x0080);
    ActorShow();
    wr16(actor_step_flags, (u16)(rd16(actor_next_sprite) << 2));
    in_byte = rd16(actor_next_sprite) & 0x0003;
    sprite = rd16(actor_next_sprite);
    bit = rd8(sprite_x_bits + in_byte);
    wr8(actor_hit_by, bit);
    wr8(actor_has_hit, LO(sprite >> 2));
    wr16(unread_actors_drawn_mark, 0x0001);
    return 0x01;
}

/*
 * @routine C2:102B ActorPlaceLayer
 * WHAT IT DOES: Scrolls the layer an actor is drawn on so that the actor stands in its place on the map.
 * HOW: The place with half the height taken off goes to $0FB0 and $0FB2. Flag 4 chooses the layer: set the
 * first pair of scroll values at $B0, clear the second at $B4. Both are the negative of the actor's place on
 * the screen, moved by $0FB4 and $0FB6. On the second layer an actor out of sight to a side gets -$110, so
 * that the layer does not come round. Down it is allowed for that the screen may be at the seam of a map
 * that joins up with itself. $0FBE keeps the value across, $0FBC the place down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorPlaceLayer(u16 self)
{
    u16 height, down, layer, across, screen, limit;

    wr16(actor_layer_x, rd16(actor_map_x + self));
    height = rd16(actor_altitude + self) >> 1;
    height = (u16)((height ^ rd16(word_ones)) + 1);
    down = rd16(actor_map_y + self);
    wr16(actor_layer_y, (u16)(height + down));

    layer = (rd16(actor_now_look) & 0x0004) ^ 0x0004;
    across = rd16(actor_layer_x);
    across = (u16)(across + rd16(actor_layer_shift_x));
    across = (u16)-(u16)(across - rd16(actor_shadow_size + 1));
    wr16(actor_owner + layer, across);
    wr16(actor_layer_scroll_x, across);
    if ((rd16(actor_now_look) & 0x0004) == 0) {
        across = (u16)(rd16(actor_layer_scroll_x) + 0x0110);
        if ((across & 0x8000) != 0 || ((u16)(across - 0x01A0) & 0x8000) == 0) {
            wr16(actor_owner + layer, 0xFEF0);
        }
    }

    wr16(actor_scratch_1, rd16(actor_nearest_hero + 1));
    limit = (u16)(rd16(actor_strike_box + 2) - 0x00E0);
    if (limit < rd16(actor_scratch_1)) {
        screen = rd16(actor_nearest_hero + 1);
        wr16(actor_scratch_1, (u16)(screen - rd16(actor_strike_box + 2)));
    }
    down = rd16(actor_layer_y);
    down = (u16)(down + rd16(actor_layer_shift_y));
    down = (u16)(down - rd16(actor_scratch_1));
    wr16(actor_layer_screen_y, down);
    wr16(actor_script_place + layer, (u16)-down);
    ActorPlaceOnScreen(rd16(actor_now));
}

/*
 * @routine C2:10AC ActorRunColourOrders
 * WHAT IT DOES: Carries out the orders for the colours that stand in an actor's record.
 * HOW: Two orders of two bytes, the order and a number, at $0100 and $0102. The second is only looked at when
 * there is a first, and it is carried out before it.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the record.
 */
u16 ActorRunColourOrders(u16 self)
{
    u8 order, number;

    if (rd8(actor_colour_order + self) == 0) {
        return self;
    }
    order = rd8(actor_second_colour_order + self);
    if (order != 0) {
        number = rd8(actor_second_order_number + self);
        self = ActorColourOrder(W(number, order), self, (u16)(self + 2));
    }
    order = rd8(actor_colour_order + self);
    number = rd8(actor_colour_order_number + self);
    return ActorColourOrder(W(number, order), self, self);
}
