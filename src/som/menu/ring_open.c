/* Opening a ring: which one comes next, its place on the screen, its entries. */
#include "som.h"

enum { RING_ITEMS = 0, RING_MAGIC = 1, RING_WEAPONS = 3, RING_HELMETS = 4, RING_ACCESSORIES = 6 };
enum { SHOP_BUY = 1, SHOP_SELL = 2 };
enum { GEAR_RINGS = 0x08 };                     /* bit of $1803: only the three armour rings are open */
enum { BOY = 0 };
enum { OPENING = 1, FROM_OUTSIDE = 3 };         /* what the ring is doing ($1812) */
enum { OFF_SCREEN = 0xE8 };
enum { ENTRIES = 0x18C0, ENTRY_SIZE = 0x10 };
enum { MARK_SPRITES = 0x082C, FRAME_SPRITES = 0x0838 };

/*
 * @routine C0:6EF0 RingStepKind
 * WHAT IT DOES: Goes on to the next or the last ring when up or down was pressed.
 * HOW: $1814 is the step, and $1809 the ring. With the armour rings open it goes round among helmets, body
 * armour and accessories; when selling, among the items and those three; otherwise among items, magic,
 * settings and weapons. The boy has no magic and going down from the settings skips it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingStepKind(void)
{
    u8 ring;

    if (rd8(ring_pick_flags) & GEAR_RINGS) {
        ring = rd8(ring_step);
        ring = (u8)(ring + rd8(ring_kind));
        if (ring < RING_HELMETS) {
            ring = RING_ACCESSORIES;
        } else if (ring > RING_ACCESSORIES) {
            ring = RING_HELMETS;
        }
    } else if (rd8(ring_menu_kind) == SHOP_SELL) {
        do {
            ring = rd8(ring_kind);
            ring = (u8)(ring + rd8(ring_step));
            if (ring & 0x80) {
                ring = RING_ACCESSORIES;
            } else if (ring > RING_ACCESSORIES) {
                ring = RING_ITEMS;
            }
            wr8(ring_kind, ring);
        } while (ring != RING_ITEMS && ring < RING_HELMETS);
    } else {
        ring = rd8(ring_kind);
        ring = (u8)(ring + rd8(ring_step));
        if (ring & 0x80) {
            ring = RING_WEAPONS;
        } else if (ring > RING_WEAPONS) {
            ring = RING_ITEMS;
        }
        if (rd8(ring_character) == BOY && ring == RING_MAGIC && (rd8(ring_step) & 0x80)) {
            ring = RING_ITEMS;
        }
    }
    wr8(ring_kind, ring);
}

/*
 * @routine C0:6F5E RingOpenSound
 * WHAT IT DOES: Plays the sound of the ring opening, one for each way it opens.
 * HOW: One sound for the ring that comes in from outside, another for all else.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingOpenSound(void)
{
    if (rd8(ring_motion) == FROM_OUTSIDE) {
        RingSoundComeIn();
    } else {
        RingSoundOpen();
    }
}

/*
 * @routine C0:6F72 RingOpenSame
 * WHAT IT DOES: Opens the ring that is set, with its sound.
 * HOW: The sound, then the building of the ring. The other width does the same.
 * WAITS: for the frames in which the entries' pictures are sent.
 * Entry: nothing. Exit: what the building leaves.
 */
struct r_a16_y16 RingOpenSame(void)
{
    RingOpenSound();
    struct r_a16_x8_y16 built = RingBuild();
    return (struct r_a16_y16){ built.a, built.y };
}

struct r_a16_y8 fn_C06F72_x8(void)
{
    RingOpenSound();
    return fn_C06F7D_x8();
}

/*
 * @routine C0:6F77 RingOpenNext
 * WHAT IT DOES: Opens the next ring, with its sound.
 * HOW: The sound, then the step to the next ring and its building.
 * WAITS: for the frames in which the entries' pictures are sent.
 * Entry: nothing. Exit: what the building leaves.
 */
struct r_x8_y16 RingOpenNext(void)
{
    RingOpenSound();
    struct r_a16_x8_y16 built = RingStepAndBuild();
    return (struct r_x8_y16){ built.x, built.y };
}

/*
 * @routine C0:6F7A RingStepAndBuild
 * WHAT IT DOES: Goes on to the next ring and builds it.
 * HOW: One after the other. The other width does the same.
 * WAITS: for the frames in which the entries' pictures are sent.
 * Entry: nothing. Exit: what the building leaves.
 */
struct r_a16_x8_y16 RingStepAndBuild(void)
{
    RingStepKind();
    return RingBuild();
}

struct r_a16_y8 fn_C06F7A_x8(void)
{
    RingStepKind();
    return fn_C06F7D_x8();
}

/* The tile and colours of the three marks that tell who has an entry equipped. */
static void set_mark_sprites(void)
{
    u16 tile = RingMarkColours(1);
    wr16(DP(at_pointer + 2, MARK_SPRITES), (u16)(tile + 0x010A));
    tile = RingMarkColours(2);
    wr16(DP(at_pointer + 6, MARK_SPRITES), (u16)(tile + 0x010C));
    tile = RingMarkColours(3);
    wr16(DP(at_pointer + 10, MARK_SPRITES), (u16)(tile + 0x010E));
}

/* The frame round the chosen entry: one corner's picture, mirrored for the other three. */
static void set_frame_sprites(void)
{
    enum { MIRROR_X = 0x4000, MIRROR_Y = 0x8000 };

    u16 place = (u16)(((rd16(ring_middle_x) & 0xFF) | OFF_SCREEN << 8) - 8);
    wr16(DP(at_pointer, FRAME_SPRITES), place);
    wr16(DP(at_pointer + 8, FRAME_SPRITES), place);
    place = (u16)(place + 0x10);
    wr16(DP(at_pointer + 4, FRAME_SPRITES), place);
    wr16(DP(at_pointer + 12, FRAME_SPRITES), place);

    u16 who = rd16(ring_character) & 0xFF;
    u16 tile = (u16)(RingMarkColours((u8)(who + 1)) + 0x0108);
    wr16(DP(at_pointer + 2, FRAME_SPRITES), tile);
    tile |= MIRROR_X;
    wr16(DP(at_pointer + 6, FRAME_SPRITES), tile);
    tile |= MIRROR_Y;
    wr16(DP(at_pointer + 14, FRAME_SPRITES), tile);
    tile &= (u16)~MIRROR_X;
    wr16(DP(at_pointer + 10, FRAME_SPRITES), tile);
}

/* One entry's record: hidden, with its picture, its mark and its angle on the ring. */
static void set_entry(u16 entry, u16 number)
{
    wr16(DP(at_pointer, entry), 0);
    wr16(DP(at_pointer + 2, entry), 0);
    wr16(DP(at_pointer + 4, entry), OFF_SCREEN);
    RingSetMark(entry, number);

    u16 picture = (u16)(number << 1);
    if (number >= 8) {
        picture = (u16)(picture + 0x10);
    }
    picture = (u16)(picture + 0xE0);
    if (rd16(ring_flags) & 1) {
        picture = (u16)(picture + 0x0800);
    }
    picture |= 0x3000;
    picture = RingNextColours(picture, number >= 3);
    picture = RingNextColours(picture, number >= 6);
    picture = RingNextColours(picture, number >= 9);
    wr16(DP(at_pointer + 6, entry), picture);
    if (rd16(ring_entry_word) & 0x8000) {
        wr16(DP(at_pointer, entry), rd16(DP(at_pointer, entry)) | 0x8000);
    }

    u16 angle = (u16)(number << 1);
    angle = (u16)(angle + rd16(ring_angle_list));
    angle = rd16(VER(ring_data_bank, ring_tables_bank) + angle);
    angle = (u16)(angle + rd16(ring_spin));
    wr16(DP(at_pointer + 8, entry), angle & 0x03FF);
}

/* Builds the ring that is set in $1809; false if it has no entry. */
static bool build_ring(bool narrow, struct r_a16_x8_y16 *left)
{
    wr8(ring_turn_delay, 0);
    wr8(ring_turn, 0);
    (void)RingMemberDead();
    RingHideSprites();
    RingMakeList();
    struct r_a16_z list = RingPlaceAndCount();
    if (list.z) {
        return false;
    }
    if (narrow) {
        fn_C06977_x8(list.a);
    } else {
        RingLoadNewIcons(list.a);
    }

    bool from_middle = rd16(ring_motion) == OPENING;
    wr16(ring_radius, from_middle ? 0 : 0x00E8);
    wr16(ring_spin, from_middle ? 0x0048 : 0xFE98);
    wr16(ring_scratch, 0);
    RingHideMarks();
    set_mark_sprites();
    set_frame_sprites();

    u16 entry = ENTRIES, number = 0;
    u16 count = rd16(ring_count) & 0xFF;
    do {
        set_entry(entry, number);
        entry = (u16)(entry + ENTRY_SIZE);
        number++;
        count--;
    } while (count != 0);
    RingReturn();
    *left = (struct r_a16_x8_y16){ 0, LO(entry), number };
    return true;
}

/*
 * @routine C0:6F7D RingBuild
 * WHAT IT DOES: Builds the ring that is set in $1809 for the character in $1808: its list, its pictures
 * and all its sprites, ready to open. A ring without entries is passed over for the next one.
 * HOW: The list is made at $1880 and the pictures sent to video memory. A ring that opens from the middle
 * begins at radius 0 and turned by $48, one from outside at $E8 and turned back by $168, so that both have
 * spun into place when they settle. Each entry has a record of 16 bytes at $18C0: flags, place, picture,
 * angle, mark. The angles come from a table for the number of entries. An entry whose word at $18A0 has
 * bit 15 set blinks. The other width differs only in the routines it calls.
 * WAITS: for the frames in which the pictures are sent.
 * Entry: nothing. Exit: 0, the low byte of the address behind the last record, and the number of entries.
 */
struct r_a16_x8_y16 RingBuild(void)
{
    struct r_a16_x8_y16 left;

    if (!build_ring(false, &left)) {
        return RingStepAndBuild();
    }
    return left;
}

struct r_a16_y8 fn_C06F7D_x8(void)
{
    struct r_a16_x8_y16 left;

    if (!build_ring(true, &left)) {
        return fn_C06F7A_x8();
    }
    return (struct r_a16_y8){ left.a, LO(left.y) };
}

/*
 * @routine C0:709C RingNextColours
 * WHAT IT DOES: Goes on to the next set of colours in a sprite's word, if told to.
 * HOW: Each three entries share a palette; the caller asks three times, once for each three.
 * WAITS: no.
 * Entry: the sprite's word; whether to go on. Exit: the word.
 */
u16 RingNextColours(u16 sprite, bool next)
{
    return next ? (u16)(sprite + 0x0200) : sprite;
}

/*
 * @routine C0:70A3 RingSetMark
 * WHAT IT DOES: Gives an entry the mark of the character who has it equipped, or none.
 * HOW: Bits 0 and 1 of the entry's word at $18A0 are the character's number and one. The mark is one of
 * the three sprites at $082C, given only if that character's record begins with 1. The entry's word stays
 * in $1810.
 * WAITS: no.
 * Entry: the entry's record, its number. Exit: nothing.
 */
void RingSetMark(u16 entry, u16 number)
{
    wr16(DP(at_pointer + 10, entry), 0);
    u16 word = rd16(ring_entry_marks + (u16)(number << 1));
    wr16(ring_entry_word, word);
    u16 wearer = word & 3;
    if (wearer == 0) {
        return;
    }
    wearer--;
    u16 present = rd16(member_in_use + (u16)(wearer << 9)) & 0xFF;
    wr16(DP(at_pointer + 10, entry), present == 1 ? (u16)(MARK_SPRITES + (wearer << 2)) : 0);
}

/*
 * @routine C0:70DB RingMarkColoursFar
 * WHAT IT DOES: RingMarkColours for the other banks.
 * HOW: A call with a far return.
 * WAITS: no.
 * Entry: the number. Exit: the upper byte of a sprite's word, in place.
 */
u16 RingMarkColoursFar(u8 number)
{
    return RingMarkColours(number);
}

/*
 * @routine C0:70DF RingPaletteFar
 * WHAT IT DOES: RingPalette for the other banks.
 * HOW: A call with a far return.
 * WAITS: no.
 * Entry: the number. Exit: the palette.
 */
u8 RingPaletteFar(u8 number)
{
    return LO(RingPalette(number));
}

/*
 * @routine C0:70E3 RingMarkColours
 * WHAT IT DOES: Makes the part of a sprite's word that says its colours and that it lies on top.
 * HOW: The palette in bits 9 to 11 and the highest priority in bits 12 and 13.
 * WAITS: no.
 * Entry: the number the palette is taken by. Exit: the word, tile 0.
 */
u16 RingMarkColours(u8 number)
{
    u16 colours = (u16)(RingPalette(number) << 9 | 0x3000);
    RingReturn();
    return colours;
}

/*
 * @routine C0:70EB RingReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that two routines share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingReturn(void)
{
}

/*
 * @routine C0:70EC RingPalette
 * WHAT IT DOES: Gives the sprite palette for a number, in the half that belongs to the ring's owner.
 * HOW: Owner number 0 (bit 0 of $1802) has the numbers as they are, any other four more; only three bits
 * count.
 * WAITS: no.
 * Entry: the number. Exit: the palette, 0 to 7.
 */
u16 RingPalette(u8 number)
{
    u8 half = (rd8(ring_flags) & 1) ? 0 : 4;
    return (u8)(half + number) & 7;
}

/*
 * @routine C0:7108 RingPlaceAndCount
 * WHAT IT DOES: Finds where the ring stands on the screen and counts its entries.
 * HOW: The middle lies over the character's own sprite, a little higher for the boy and the girl than for
 * the sprite child; when selling 8 higher than the character's place, when buying over the shopkeeper.
 * WAITS: no.
 * Entry: nothing. Exit: a value whose zero (`z`) says that the ring is empty.
 */
struct r_a16_z RingPlaceAndCount(void)
{
    u16 record = (u16)((rd16(ring_character) & 0x0F) << 9);
    RingSetMiddle(record, record >= 0x0400 ? 0xFFEE : 0xFFEB);

    u16 shop = rd16(ring_menu_kind) & 0xFF;
    if (shop == SHOP_BUY) {
        return ShopRingPlace();
    }
    if (shop != 0) {
        RingSetMiddle(record, 0xFFF8);
    }
    return RingCount();
}

/*
 * @routine C0:7134 RingSetMiddle
 * WHAT IT DOES: Puts the ring's middle over somebody on the screen.
 * HOW: From the words at $20 and $22 of the record: 8 to the left, and as far down as told.
 * WAITS: no.
 * Entry: the record's place behind $E000, the distance down (a negative one goes up). Exit: nothing.
 */
void RingSetMiddle(u16 record, u16 down)
{
    u16 at = rd16(object_screen_x + record);
    wr16(ring_middle_x, (u16)(at - 8));
    at = rd16(object_screen_y + record);
    wr16(ring_middle_y, (u16)(at + down));
}

/*
 * @routine C0:714C ShopRingPlace
 * WHAT IT DOES: Puts the ring of a shop's goods over the shopkeeper.
 * HOW: The shopkeeper's record is in $183E; the address of its second part goes to $1844.
 * WAITS: no.
 * Entry: nothing. Exit: as RingCount.
 */
struct r_a16_z ShopRingPlace(void)
{
    u16 keeper = rd16(ring_owner_record);
    wr16(ring_record, (u16)(keeper + 0xE180));
    RingSetMiddle(keeper, 0xFFCF);
    return RingCount();
}

/*
 * @routine C0:715D RingCount
 * WHAT IT DOES: Counts the ring's entries and looks up how they are spread round it.
 * HOW: The list at $1880 ends with $FFFF. The table at D8:FF18 gives, for each number of entries, where
 * their angles are. A ring whose first entry is the end, or the bin (D8:FF16), counts as empty. The
 * character's record as it is counted elsewhere goes to $1849.
 * WAITS: no.
 * Entry: nothing. Exit: a value whose zero (`z`) says that the ring is empty.
 */
struct r_a16_z RingCount(void)
{
    u16 end = 0;

    while (rd16(ring_icon_list + end) != 0xFFFF) {
        end = (u16)(end + 2);
    }
    u8 count = LO(end >> 1);
    wr8(ring_count, count);
    wr16(ring_angle_list, rd16(ring_angle_lists + (u16)(count * 2 - 2)));

    u16 who = rd16(ring_character) & 0xFF;
    wr16(ring_member_record, (u16)((who << 9) & 0x0600));

    u16 first = (u16)(rd16(ring_icon_list) - 0xFFFF);
    if (first != 0) {
        first = rd16(ring_icon_list);
        first = (u16)(first - rd16(ring_bin_picture));
    }
    return (struct r_a16_z){ first, first == 0 };
}
