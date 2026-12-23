/* ring_open.c: opening a ring: which one comes next, its place on the screen, its entries. */
#include "menu/ring_open.h"

#include "audio/orders.h"
#include "engine/views.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "video/view.h"

enum { IN_FRONT = 0x3000, TURNED_ACROSS = 0x4000, TURNED_DOWN = 0x8000 };       /* bits of Sprite.look */
enum { TILE_FRAME = 0x108, TILE_MARKS = 0x10A, TILE_ENTRIES = 0xE0 };

/* The next kind when a ring closes before the first or behind the last one: round to the other end. */
static RingKind go_round(int kind, RingKind first, RingKind last)
{
    if (kind < (int)first)
        return last;
    if (kind > (int)last)
        return first;
    return (RingKind)kind;
}

/*
 * @routine C0:6EF0 RingStepKind
 * WHAT IT DOES: Goes on to the ring before or after, as ring.step says.
 * HOW: With only the armour open it goes round among helmets, body armour and accessories; when selling, among the items
 * and those three; otherwise among items, magic, settings and weapons. The boy has no magic: going down from the
 * settings skips it, and going up finds a ring without entries, which is passed over.
 */
static void step_kind(void)
{
    if (ring.armour_only) {
        ring.kind = go_round((int)ring.kind + ring.step, RING_HELMETS, RING_ACCESSORIES);
    } else if (ring.menu == RING_MENU_SELL) {
        do {
            ring.kind = go_round((int)ring.kind + ring.step, RING_ITEMS, RING_ACCESSORIES);
        } while (ring.kind != RING_ITEMS && ring.kind < RING_HELMETS);
    } else {
        ring.kind = go_round((int)ring.kind + ring.step, RING_ITEMS, RING_WEAPONS);
        if (ring.hero == BOY && ring.kind == RING_MAGIC && ring.step < 0)
            ring.kind = RING_ITEMS;
    }
}

/*
 * @routine C0:6F5E RingOpenSound
 * WHAT IT DOES: Plays the sound of the ring opening: one for the ring that comes in from outside, another for all else.
 */
static void open_sound(void)
{
    if (ring.motion == RING_COMES_IN)
        RingSoundComeIn();
    else
        RingSoundOpen();
}

/*
 * @routine C0:70EC RingPalette
 * WHAT IT DOES: Gives the sprite palette for a number, in the half that is not the icons'.
 */
int RingPalette(int number)
{
    return (number + (ring.upper_palettes ? 0 : 4)) & 7;
}

/*
 * @routine C0:70E3 RingMarkColours
 * WHAT IT DOES: Makes the part of a sprite's look that says its colours and that it lies in front of all.
 */
u16 RingMarkColours(int number)
{
    return (u16)(RingPalette(number) << 9 | IN_FRONT);
}

/*
 * @routine C0:7134 RingSetMiddle
 * WHAT IT DOES: Puts the ring's middle over somebody on the screen, but never so near an edge that the ring would leave it.
 */
static void set_middle(const Actor *over, int higher)
{
    enum { LEFT = 0x08, RIGHT = 0xE8, TOP = 0x2C, BOTTOM = 0xD3 };

    if (actor_is_hero(over) && !ViewsTogether(over, g.led_hero))
        over = g.led_hero;                  /* he is not in the picture of the one who asked for his ring */

    int x = over->screen_x - 8, y = over->screen_y - higher;
    int left = LEFT - view.x, right = RIGHT + view.x, top = TOP - view.y, bottom = BOTTOM + view.y;

    ring.middle_x = (s16)(x < left ? left : x > right ? right : x);
    ring.middle_y = (s16)(y < top ? top : y > bottom ? bottom : y);
}

/*
 * @routine C0:7108 RingPlaceAndCount
 * @routine C0:714C ShopRingPlace
 * WHAT IT DOES: Finds where the ring stands on the screen: over the hero, a little higher for the boy and the girl than
 * for the sprite child; what is sold or forged close above him; a shop's goods over the shopkeeper.
 */
static void place_ring(void)
{
    if (ring.menu == RING_MENU_BUY)
        set_middle(ring.keeper, 49);
    else if (ring.menu != RING_MENU_CHARACTER)
        set_middle(RingHero(), 8);
    else
        set_middle(RingHero(), ring.hero == SPRITE_CHILD ? 18 : 21);
}

/* The second half of RingCount: a ring without entries, or with the bin alone, is no ring. */
static bool is_empty(void)
{
    const RingIcon *bin = &data.ring_icons[ICON_BIN];

    return ring.count == 0
        || (ring.list[0].icon.picture == bin->picture && ring.list[0].icon.colours == bin->colours);
}

/* The tile and colours of the three marks that tell who has an entry equipped. */
static void set_mark_sprites(void)
{
    for (int hero = 0; hero < HEROES; hero++)
        g.sprites[RING_MARK_SPRITES + hero].look = (u16)(RingMarkColours(hero + 1) + TILE_MARKS + 2 * hero);
}

/* The frame round the chosen entry: one corner's picture, turned over for the other three; hidden until the ring rests. */
static void set_frame_sprites(void)
{
    static const u16 turned[4] = { 0, TURNED_ACROSS, TURNED_DOWN, TURNED_ACROSS | TURNED_DOWN };
    u16 look = (u16)(RingMarkColours(ring.hero + 1) + TILE_FRAME);

    for (int corner = 0; corner < 4; corner++) {
        Sprite *s = &g.sprites[RING_FRAME_SPRITES + corner];

        s->x = (s16)(ring.middle_x + (corner & 1 ? 8 : -8));
        s->y = RING_LINE_HIDDEN;
        s->look = look | turned[corner];
    }
}

/*
 * @routine C0:70A3 RingSetMark
 * WHAT IT DOES: Gives an entry the mark of the hero who has it equipped, or none. One who is not in play has no mark.
 */
void RingSetMark(int place)
{
    int wearer = ring.list[place].wearer;

    ring.entries[place].mark = (u8)(wearer != 0 && g.actors[wearer - 1].state == 1 ? wearer : 0);
}

/*
 * @routine C0:709C RingNextColours
 * WHAT IT DOES: One entry: hidden, with its picture, its mark and its angle on the ring. Each three entries share a
 * palette.
 */
static void set_entry(int place, int spin)
{
    RingEntry *entry = &ring.entries[place];
    int tile = TILE_ENTRIES + 2 * place + (place >= 8 ? 16 : 0);
    int palette = place / 3 + (ring.upper_palettes ? 4 : 0);

    entry->blinks = false;
    entry->two_pictures = ring.list[place].two_pictures;
    entry->x = 0;
    entry->y = RING_LINE_HIDDEN;
    entry->look = (u16)(tile | palette << 9 | IN_FRONT);
    entry->angle = (u16)((data.ring_angles[ring.count - 1][place] + spin) & (RING_FULL_TURN - 1));
    RingSetMark(place);
}

/*
 * @routine C0:6F7D RingBuild
 * WHAT IT DOES: Builds the ring that is set: its list, its pictures and all its sprites, ready to open. False if it has no
 * entry.
 * HOW: A ring that opens from the middle begins at radius 0 and turned on by 72, one from outside at 232 and turned back by
 * 360, so that both have spun into place when they settle. For a larger view the second has some steps more of both.
 */
static bool build(void)
{
    bool from_middle = ring.motion == RING_GROWS_OPEN;
    int further = RingFurtherSteps();

    ring.turn_delay = 0;
    ring.turn = 0;
    RingHideSprites();
    RingMakeList();
    place_ring();
    if (is_empty())
        return false;
    RingSendIcons();
    RingColors();

    ring.radius = from_middle ? 0 : 232 + further * RING_STEP_RADIUS;
    ring.blink = 0;
    ring.picture_shift = 0;
    RingHideMarks();
    set_mark_sprites();
    set_frame_sprites();
    for (int place = 0; place < ring.count; place++)
        set_entry(place, from_middle ? 72 : -360 - further * RING_STEP_TURN);
    return true;
}

/*
 * @routine C0:6F72 RingOpenSame
 * WHAT IT DOES: Opens the ring that is set, with its sound, or the next one that has entries.
 */
void RingOpenSame(void)
{
    open_sound();
    while (!build())
        step_kind();
}

/*
 * @routine C0:6F77 RingOpenNext
 * @routine C0:6F7A RingStepAndBuild
 * WHAT IT DOES: Opens the next ring that has entries, with its sound.
 */
void RingOpenNext(void)
{
    open_sound();
    do {
        step_kind();
    } while (!build());
}
