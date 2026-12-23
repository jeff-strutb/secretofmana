/*
 * objects.inc: people and monsters who are on the maps in a "New Game +" alone, or stand elsewhere there.
 *
 * OBJECT(FEATURE, map, place, the MapObject of engine/object_appear.h): the place is its number on the map from 0 on; NEW puts it behind
 * the others.
 */

/* the snowman with an orb of the sword, where the Mana Fortress is left */
OBJECT(FARMABLE_SWORD_ORB, 0x0F4, NEW, 0x4E, 0x02, 0x0F, 0x34, 0x5A, 0, FACING_DOWN, 0, 0, 0x54, 4, 1, 0, 0, 0x001)

/* Neko and Watts in the fortress */
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x01C, 0, 0x17, 0x00, 0x00, 0x21, 0x11, 0, FACING_DOWN, 0, 0, 0x99, 4, 0, 0, 1, 0x1D7)
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x03E, 0, 0x00, 0x00, 0x0F, 0x23, 0x21, 0, FACING_DOWN, 0, 0, 0x99, 4, 0, 0, 0, 0x318)
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x0F8, 6, 0x00, 0x00, 0x0F, 0x26, 0x2D, 0, FACING_DOWN, 0, 0, 0x99, 4, 0, 0, 0, 0x1D7)
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x0F8, 29, 0x00, 0x00, 0x0F, 0x25, 0x32, 0, FACING_DOWN, 0, 0, 0x49, 4, 1, 0, 0, 0x001)
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x0F9, 4, 0x00, 0x00, 0x0F, 0x40, 0x3A, 0, FACING_DOWN, 0, 0, 0x9C, 4, 0, 1, 0, 0x267)
OBJECT(NEKO_AND_WATTS_IN_FORTRESS, 0x0FB, NEW, 0x00, 0x00, 0x0F, 0x0E, 0x0B, 0, FACING_DOWN, 0, 0, 0x99, 4, 0, 1, 0, 0x1D7)

/* the snowman who trades, in every cold place and in a warm one */
OBJECT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x031, 2, 0x00, 0x01, 0x0F, 0x0B, 0x15, 0, FACING_DOWN, 0, 2, 0xEF, 4, 0, 1, 0, 0x2DE)
OBJECT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x037, 1, 0x20, 0x00, 0x02, 0x0B, 0x15, 0, FACING_UP, 3, 2, 0xEF, 4, 0, 1, 0, 0x2DE)
OBJECT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x0C5, NEW, 0x27, 0x05, 0x0F, 0x18, 0x09, 0, FACING_UP, 3, 2, 0xEF, 4, 0, 1, 0, 0x2DE)
OBJECT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x0CF, 0, 0x00, 0x00, 0x0F, 0x18, 0x18, 0, FACING_DOWN, 0, 2, 0xEF, 4, 0, 1, 0, 0x2DE)
OBJECT(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x167, 4, 0x00, 0x00, 0x0F, 0x21, 0x0E, 0, FACING_DOWN, 0, 2, 0xEF, 4, 0, 1, 0, 0x2DE)
