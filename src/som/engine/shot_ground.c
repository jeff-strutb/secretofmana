/* The ground under a shot: its height, and fields that a shot sets off. */
#include "som.h"

/*
 * @routine C2:C171 ObjectShotAddGround
 * WHAT IT DOES: Adds the height of the ground to the height of a new shot.
 * HOW: The high byte of the height is cleared; from then on it counts the frames after a hit.
 * WAITS: no.
 * Entry: the shot's record. Exit: nothing.
 */
void ObjectShotAddGround(u16 shot)
{
    u8 ground = ObjectShotGroundHeight(shot);
    wr8(missile_height + shot, (u8)(ground + rd8(missile_height + shot)));
    wr8(missile_lies_time + shot, 0);
}

/*
 * @routine C2:C183 ObjectShotOverGround
 * WHAT IT DOES: Tells how high the ground under a flying shot is, and lets a shot set off a field that waits
 * for one.
 * HOW: Only shots of a hero whom a player leads do that, while no event runs. Such a field has $F in the high
 * half of its third byte; the other half and the fourth byte are the number of the event. The shot ends
 * there. For the kinds from 3 on the ground counts as flat.
 * WAITS: no.
 * Entry: the object's record, the shot's record. Exit: the height, $FF for a shot that has set off an event.
 */
u8 ObjectShotOverGround(u16 who, u16 shot)
{
    u8 led = rd8(object_player + who);
    struct r_a8_x16 ground = ObjectShotField(shot);
    if (led != 0 && rd8(event_state) == 0 && (rd8(map_fields + 2 + ground.x) & 0xF0) == 0xF0) {
        u8 high = rd8(map_fields + 3 + ground.x);
        u16 event = (u16)(high << 4 | (rd8(map_fields + 2 + ground.x) & 0x0F));
        wr16(led_hero, who);
        (void)EventStartFar(event, shot, false);
        wr8(missile_kind + shot, 0);
        return 0xFF;
    }
    return rd8(missile_kind + shot) < 3 ? ground.a : 0;
}

/*
 * @routine C2:C1D1 ObjectShotGroundHeight
 * WHAT IT DOES: Tells how high the ground under a shot is.
 * HOW: Looks at the field and forgets where its bytes are.
 * WAITS: no.
 * Entry: the shot's record. Exit: the height.
 */
u8 ObjectShotGroundHeight(u16 shot)
{
    return ObjectShotField(shot).a;
}

/*
 * @routine C2:C1D7 ObjectShotField
 * WHAT IT DOES: Looks up the field of the map under a shot.
 * HOW: The first layer is at $7F:0000 with its ground at $7F:B800, the second at $7F:4000 and $7F:BC00. A row
 * has 128 fields of 16 dots, a tile four bytes of ground, whose first has the height in bits 4 and 5.
 * WAITS: no.
 * Entry: the shot's record. Exit: the height, 0 to 48; in x where the ground's bytes are in bank 7F.
 */
struct r_a8_x16 ObjectShotField(u16 shot)
{
    wr16(scratch_k, 0xB800);
    u16 map = 0;
    if (rd8(missile_way + shot) & 0x80) {
        wr16(scratch_k, 0xBC00);
        map = 0x4000;
    }
    wr16(scratch_m, map);
    wr16(scratch_o, rd16(missile_x + shot) >> 4);
    u16 field = (u16)((rd16(missile_y + shot) & 0x0FF0) << 3);
    field |= rd16(scratch_o);
    field = (u16)(field + rd16(scratch_m));
    u16 ground = (u16)((rd16(map_fields + field) & 0x00FF) << 2);
    ground = (u16)(ground + rd16(scratch_k));
    struct r_a8_x16 end = { rd8(map_fields + ground) & 0x30, ground };
    return end;
}
