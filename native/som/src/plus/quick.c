/* quick.c: see quick.h. */
#include "plus/quick.h"

#include "audio/orders.h"
#include "engine/menu_call.h"
#include "engine/objects.h"
#include "engine/players.h"
#include "engine/spell_levels.h"
#include "engine/spells.h"
#include "engine/views.h"
#include "input/told.h"
#include "menu/item_effect.h"
#include "menu/ring_targets.h"
#include "plus/plus.h"
#include "plus/spells.h"

enum { ANY_DIRECTION = BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT };
enum { WAYS = 4, NO_WAY = 0xFF };       /* up, left, right, down; at the simpler patterns' first step also what lies between two */

typedef struct Player {
    Quick quick;
    u16 before;                         /* his buttons of the frame before */
    u16 kept_back;                      /* held when it closed: they do nothing until they are let go */
} Player;
static KEEP Player players[PLAYERS];
KEPT_LINKS(players, quick.targets.who);

static u16 quick_button(void) { return plus(PLUS_REVERSE_L_AND_R_HOTKEYS) ? BUTTON_R : BUTTON_L; }

const Quick *plus_quick(int player) { return players[player].quick.stage == QUICK_CLOSED ? NULL : &players[player].quick; }

/* ---- what the directions lead to ---- */

#define ELEMENT(n) (QUICK_ELEMENTS + (n))
#define PAIR(n) (QUICK_PAIRS + (n))
#define BAG(n) (QUICK_BAGS + (n))
#define ITEM(name) (QUICK_ITEMS + ITEM_##name)
enum { GNOME, UNDINE, SALAMANDO, SYLPHID, LUNA, DRYAD, SHADE, LUMINA, ELEMENTS };
enum { SPELLS_EACH = 3, NO = QUICK_NOTHING };

/* The rows: the first step, one for each pair, one for each element, and for the items one for each bag. In a row up, left, right and
   down; at a step that has been made the same direction stays where it is. */
enum { STEP_PAIRS = 1, STEP_ELEMENTS = 5 };
typedef struct Step4 { u8 to[WAYS]; } Step4;

static const Step4 item_steps[1 + 4] = {
    { { BAG(2), BAG(0), BAG(1), BAG(3) } },
    { { ITEM(FAERIE_WALNUT), BAG(0), ITEM(BARREL), ITEM(UNUSED_NUT) } },
    { { ITEM(CANDY), ITEM(ROYAL_JAM), BAG(1), ITEM(CHOCOLATE) } },
    { { BAG(2), ITEM(MAGIC_ROPE), ITEM(FLAMMIE_DRUM), ITEM(CUP_OF_WISHES) } },
    { { ITEM(MEDICAL_HERB), ITEM(MIDGE_MALLET), ITEM(MOOGLE_BELT), BAG(3) } }
};
static const Step4 simpler_item_steps[1 + 4] = {
    { { BAG(2), BAG(0), BAG(1), BAG(3) } },
    { { BAG(0), ITEM(FAERIE_WALNUT), ITEM(BARREL), ITEM(UNUSED_NUT) } },
    { { BAG(1), ITEM(CANDY), ITEM(ROYAL_JAM), ITEM(CHOCOLATE) } },
    { { BAG(2), ITEM(CUP_OF_WISHES), ITEM(FLAMMIE_DRUM), ITEM(MAGIC_ROPE) } },
    { { BAG(3), ITEM(MEDICAL_HERB), ITEM(MOOGLE_BELT), ITEM(MIDGE_MALLET) } }
};

/* The two of each pair, and what is in each bag. */
static const u8 of_pair[4][2] = { { GNOME, SYLPHID }, { UNDINE, SALAMANDO }, { LUNA, DRYAD }, { SHADE, LUMINA } };
static const Step4 first_pairs = { { PAIR(2), PAIR(0), PAIR(1), PAIR(3) } };
static const Step4 pair_steps[4] = {
    { { ELEMENT(GNOME), PAIR(0), PAIR(0), ELEMENT(SYLPHID) } },
    { { ELEMENT(UNDINE), PAIR(1), PAIR(1), ELEMENT(SALAMANDO) } },
    { { PAIR(2), ELEMENT(LUNA), ELEMENT(DRYAD), PAIR(2) } },
    { { PAIR(3), ELEMENT(SHADE), ELEMENT(LUMINA), PAIR(3) } }
};
/* The way back to where one came from takes the place of a spell; the three go to what is left, in this order. */
static const struct { u8 same; u8 spell[WAYS]; } element_steps[ELEMENTS] = {
    [GNOME] = { 0, { 0, 0, 2, 1 } }, [UNDINE] = { 0, { 0, 0, 2, 1 } },
    [SALAMANDO] = { 3, { 1, 0, 2, 0 } }, [SYLPHID] = { 3, { 1, 0, 2, 0 } },
    [LUNA] = { 1, { 0, 0, 1, 2 } }, [DRYAD] = { 2, { 0, 1, 0, 2 } }, [SHADE] = { 1, { 0, 0, 1, 2 } }, [LUMINA] = { 2, { 0, 1, 0, 2 } }
};
/* The simpler ones: eight directions for the elements, and then always the first spell left, the second down, the third right. */
static const u8 eight_ways[2 * WAYS] = { UNDINE, GNOME, SYLPHID, SALAMANDO, LUNA, DRYAD, SHADE, LUMINA };

static int first_spell(int whose, int element)
{
    enum { SPELLS_OF_BOTH = 2 * SPELLS_EACH };
    const int row = element == LUMINA ? SHADE : element;        /* the girl's own spirit has no other place */

    return row * SPELLS_OF_BOTH + (whose == GIRL ? SPELLS_EACH : 0);
}

static bool has_spirit(int whose, int element) { return element != (whose == GIRL ? SHADE : LUMINA); }

static u8 spell_at(int whose, int element, int place)
{
    return has_spirit(whose, element) ? (u8)(first_spell(whose, element) + place) : NO;
}

/* What a direction leads to from a row, for the two who cast. */
static u8 magic_step(int whose, int row, int way)
{
    if (plus(PLUS_SIMPLER_PATTERNS)) {
        static const u8 places[WAYS] = { 0, 0, 2, 1 };

        if (row == 0)
            return ELEMENT(eight_ways[way]);
        return way == 0 ? ELEMENT(row - STEP_ELEMENTS) : spell_at(whose, row - STEP_ELEMENTS, places[way]);
    }
    if (row == 0)
        return first_pairs.to[way];
    if (row < STEP_ELEMENTS)
        return pair_steps[row - STEP_PAIRS].to[way];

    const int element = row - STEP_ELEMENTS;

    return way == element_steps[element].same ? ELEMENT(element) : spell_at(whose, element, element_steps[element].spell[way]);
}

static u8 step_to_way(const Quick *q, int way)
{
    if (q->whose != BOY)
        return magic_step(q->whose, q->row, way);
    return (plus(PLUS_SIMPLER_PATTERNS) ? simpler_item_steps : item_steps)[q->row].to[way];
}

/* The row a choice opens; 0: it is a spell or an item. */
static int row_of(u8 choice)
{
    if (choice >= QUICK_ELEMENTS && choice < QUICK_NOTHING)
        return STEP_ELEMENTS + choice - QUICK_ELEMENTS;
    if (choice >= QUICK_PAIRS && choice < QUICK_BAGS)
        return STEP_PAIRS + choice - QUICK_PAIRS;
    return choice >= QUICK_BAGS && choice < QUICK_ITEMS ? 1 + choice - QUICK_BAGS : 0;
}

static bool is_spell(u8 choice) { return choice < QUICK_ELEMENTS; }
static bool is_item(u8 choice) { return choice >= QUICK_ITEMS && choice != QUICK_NONE; }

/* ---- what there is ---- */

static bool knows(int whose, int element, int place)
{
    const u8 known = g.actors[whose].spells_known[element] >> (whose == GIRL ? SPELLS_EACH : 0);

    return has_spirit(whose, element) && known >> place & 1;
}

/* The element of a spell: that of its row, but for the girl's last three. */
static int element_of(u8 spell)
{
    enum { GIRLS_LAST = 0x27, SPELLS_OF_BOTH = 2 * SPELLS_EACH };

    return spell >= GIRLS_LAST ? LUMINA : spell / SPELLS_OF_BOTH;
}

static int place_of_item(int item)
{
    for (int i = 0; i < PACK_ITEM_PLACES; i++)
        if (g.pack[PACK_ITEMS + i].thing == item)
            return PACK_ITEMS + i;
    return -1;
}

static bool has_element(int whose, int element)
{
    return knows(whose, element, 0) || knows(whose, element, 1) || knows(whose, element, 2);
}

bool plus_quick_has(int whose, u8 choice)
{
    if (choice == QUICK_NONE || choice == QUICK_NOTHING)
        return false;
    if (is_item(choice))
        return place_of_item(choice - QUICK_ITEMS) >= 0;
    if (is_spell(choice))
        return knows(whose, element_of(choice), choice % SPELLS_EACH);
    if (choice < QUICK_NOTHING)
        return has_element(whose, choice - QUICK_ELEMENTS);
    if (choice < QUICK_BAGS)
        return has_element(whose, of_pair[choice - QUICK_PAIRS][0]) || has_element(whose, of_pair[choice - QUICK_PAIRS][1]);

    u8 inside[4];

    for (int i = plus_quick_stands_for(choice, inside); i-- > 0;)
        if (plus_quick_has(whose, inside[i]))
            return true;
    return false;
}

int plus_quick_stands_for(u8 choice, u8 to[4])
{
    int count = 0;

    if (choice == QUICK_NONE || choice == QUICK_NOTHING)
        return 0;
    if (choice >= QUICK_PAIRS && choice < QUICK_BAGS) {
        for (; count < 2; count++)
            to[count] = ELEMENT(of_pair[choice - QUICK_PAIRS][count]);
    } else if (choice >= QUICK_BAGS && choice < QUICK_ITEMS) {
        for (int way = 0; way < WAYS; way++)
            if (is_item(item_steps[1 + choice - QUICK_BAGS].to[way]))
                to[count++] = item_steps[1 + choice - QUICK_BAGS].to[way];
    } else {
        to[count++] = choice;
    }
    return count;
}

/* The rope and the drum only work in some places. */
static bool works_here(int item)
{
    enum { DRUM_WORKS = 0x80, ROPE_WORKS = 0x40 };          /* bits of g.place_now */

    if (item == ITEM_FLAMMIE_DRUM)
        return g.place_now & DRUM_WORKS;
    return item != ITEM_MAGIC_ROPE || g.place_now & ROPE_WORKS;
}

static bool is_free(const Actor *who, u16 ailments)
{
    return actor_in_play(who) && (who->effect == EFFECT_NONE || who->effect == EFFECT_NUMBER) && !(who->condition & ailments);
}

bool plus_quick_ready(const Actor *hero, int whose, u8 choice)
{
    enum { NO_MAGIC = 0xDDFB, NO_ITEMS = 0xC570 };      /* ailments */
    const Actor *caster = &g.actors[whose];

    if (!plus_quick_has(whose, choice))
        return false;
    if (is_item(choice))
        return is_free(hero, NO_ITEMS) && works_here(choice - QUICK_ITEMS);
    if (!is_free(caster, NO_MAGIC) || plus_spell_waits(caster))
        return false;
    return !is_spell(choice) || caster->magic_points >= data.spells[choice].cost;
}

static bool casts(int whose)
{
    if (whose == BOY || !actor_in_play(&g.actors[whose]))
        return false;
    for (int element = 0; element < ELEMENTS; element++)
        if (has_element(whose, element))
            return true;
    return false;
}

static bool has_items(void) { return plus(PLUS_QUICKITEMS) && g.pack[PACK_ITEMS].thing != PACK_FREE; }

bool plus_quick_opens(int whose) { return whose == BOY ? has_items() : casts(whose); }

bool plus_quick_offered(const Actor *hero)
{
    enum { AILMENTS_PREVENT = 0x8013 };

    return plus(PLUS_QUICKSPELL_HOTKEYS) && is_free(hero, AILMENTS_PREVENT) && hero->deed == DEED_NONE
        && (casts(GIRL) || casts(SPRITE_CHILD) || has_items());
}

int plus_quick_icon(u8 choice)
{
    if (is_spell(choice))
        return ICONS_SPELLS + choice;
    return is_item(choice) ? ICONS_ITEMS + choice - QUICK_ITEMS : ICONS_ELEMENTS + choice - QUICK_ELEMENTS;
}

bool plus_quick_row_open(const Quick *q, u8 choice) { return q->row != 0 && row_of(choice) == q->row; }

/* ---- opening and closing ---- */

static void begin_anew(Quick *q)
{
    q->shown = QUICK_NONE;
    q->row = 0;
    q->way = NO_WAY;
}

/* With what it was left at, if that is still there. */
static void open_menu(Quick *q)
{
    if (!plus_quick_opens(q->whose))
        q->whose = casts(GIRL) ? GIRL : casts(SPRITE_CHILD) ? SPRITE_CHILD : BOY;
    begin_anew(q);
    q->stage = QUICK_CHOOSES;
}

static void close_menu(Player *p, u16 held)
{
    p->quick.stage = QUICK_CLOSED;
    p->kept_back = held;
}

/* ---- choosing ---- */

static void choose_whose(Quick *q, int whose)
{
    if (!plus_quick_opens(whose))
        return;
    if (whose != q->whose || q->shown == QUICK_NONE)
        RingSoundAccept();
    else
        RingSoundRefuse();
    q->whose = whose;
    begin_anew(q);
}

static int way_of(u16 directions)
{
    static const u16 ways[2 * WAYS] = {
        BUTTON_UP, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_DOWN,
        BUTTON_UP | BUTTON_LEFT, BUTTON_UP | BUTTON_RIGHT, BUTTON_DOWN | BUTTON_LEFT, BUTTON_DOWN | BUTTON_RIGHT
    };

    for (int way = 0; way < COUNT(ways); way++)
        if (directions == ways[way])
            return way;
    return NO_WAY;
}

/* A direction shows what lies there. Between two there is only something for the simpler patterns, at the first step. */
static void go_way(Quick *q, u16 held, u16 pressed)
{
    const bool simpler = plus(PLUS_SIMPLER_PATTERNS);
    const int way = way_of((simpler ? held : pressed) & ANY_DIRECTION);
    u8 there;

    if (way == NO_WAY || (way >= WAYS && !(simpler && q->row == 0 && q->whose != BOY)))
        return;
    q->way = (u8)way;
    there = step_to_way(q, way);
    if (!plus_quick_has(q->whose, there))
        there = QUICK_NOTHING;
    if (there != q->shown) {
        q->shown = there;
        RingSoundTurn();
    }
}

/* The chosen element, pair or bag opens: with a pattern while the button of the menu is held, else by the one that chooses. */
static bool open_row(Quick *q)
{
    const int row = row_of(q->shown);

    if (row == 0 || row == q->row)
        return false;
    q->row = (u8)row;
    if (plus(PLUS_SIMPLER_PATTERNS))
        RingSoundAccept();
    return true;
}

/* ---- aiming ---- */

static bool list_targets(Quick *q)
{
    const int before = q->targets.chosen;
    const bool there = is_item(q->shown) ? TargetsList(&q->targets, 0, TargetUseOfItem(q->shown - QUICK_ITEMS))
                                         : TargetsList(&q->targets, data.spells[q->shown].targets, TargetUseOfSpell(q->shown));

    q->targets.chosen = before;
    return there;
}

static bool can_aim(const Quick *q, int at) { return at == RING_ALL_TARGETS ? q->targets.all_allowed : q->targets.who[at] != NULL; }

static void next_target(Quick *q, int step)
{
    do {
        q->targets.chosen = (q->targets.chosen + step) % RING_ALL_TARGETS;
    } while (!can_aim(q, q->targets.chosen));
}

/* One alone: among the heroes the one it comes from. */
static void aim_at_first(Quick *q, const Actor *hero)
{
    const int own = is_item(q->shown) ? actor_number(hero) : q->whose;

    q->targets.chosen = q->targets.at_enemies ? 0 : own;
    if (!can_aim(q, q->targets.chosen))
        next_target(q, 1);
}

/* What is chosen can be done, and there is somebody it can go to. */
static bool begin_to_aim(Quick *q, const Actor *hero)
{
    if (!plus_quick_ready(hero, q->whose, q->shown) || !(is_spell(q->shown) || is_item(q->shown)) || !list_targets(q))
        return false;
    if (q->targets.all_allowed && plus(PLUS_MULTI_TARGET_DEFAULT))
        q->targets.chosen = RING_ALL_TARGETS;
    else
        aim_at_first(q, hero);
    q->stage = QUICK_AIMS;
    return true;
}

static void aim_by_directions(Quick *q, const Actor *hero, u16 pressed)
{
    switch (way_of(pressed & ANY_DIRECTION)) {
    case 0:                             /* up */
        if (!q->targets.all_allowed) {
            RingSoundRefuse();
            return;
        }
        q->targets.chosen = RING_ALL_TARGETS;
        break;
    case 1: case 2:
        if (q->targets.chosen == RING_ALL_TARGETS)
            aim_at_first(q, hero);
        next_target(q, way_of(pressed & ANY_DIRECTION) == 1 ? RING_ALL_TARGETS - 1 : 1);
        break;
    case 3:
        aim_at_first(q, hero);
        break;
    default:
        return;
    }
    RingSoundTarget();
}

/* ---- and doing it ---- */

static void cast(const Quick *q)
{
    Actor *caster = &g.actors[q->whose];

    SpellOrderWrite(caster, q->shown, element_of(q->shown), &q->targets);
    caster->spell_quick = true;
    MagicSpellCast(caster);
    MagicSpellGather(caster);
}

static void use(const Quick *q)
{
    Actor *target = q->targets.who[q->targets.chosen];
    const int item = q->shown - QUICK_ITEMS;

    if (item == ITEM_FLAMMIE_DRUM) {
        MenuActionBeatDrum(target);
        return;
    }
    if (item != ITEM_MAGIC_ROPE) {
        StatusItemUse(item, target);
        if (item != ITEM_MOOGLE_BELT && item != ITEM_MIDGE_MALLET)
            PackTakeOne(place_of_item(item) - PACK_ITEMS);
    }
    MenuActionGiveItem(target, target, item);
}

static void do_it(Player *p, const Actor *hero, u16 held)
{
    const Quick *q = &p->quick;

    if (!plus_quick_ready(hero, q->whose, q->shown)) {
        RingSoundRefuse();
        return;
    }
    if (is_item(q->shown))
        use(q);
    else
        cast(q);
    close_menu(p, held);
}

/* ---- by touch ---- */

void plus_quick_panel(int player, u8 cells[QUICK_CELLS])
{
    const Quick *q = &players[player].quick;
    const int open = q->row >= STEP_ELEMENTS ? q->row - STEP_ELEMENTS : ELEMENTS;

    for (int i = 0; i < QUICK_CELLS; i++) {
        const u8 thing = q->whose == BOY ? g.pack[PACK_ITEMS + i].thing : PACK_FREE;

        cells[i] = thing == PACK_FREE ? QUICK_NONE : (u8)(QUICK_ITEMS + thing);
    }
    if (q->whose == BOY)
        return;
    for (int element = 0; element < ELEMENTS; element++)
        if (has_element(q->whose, element))
            cells[element] = ELEMENT(element);
    for (int place = 0; place < SPELLS_EACH && open < ELEMENTS; place++)
        if (knows(q->whose, open, place))
            cells[ELEMENTS + place] = spell_at(q->whose, open, place);
}

/* A cell was tapped: an element shows its spells, all else is taken. */
static void take_cell(int player, const Actor *hero, float x, float y)
{
    Quick *q = &players[player].quick;
    const int column = (int)(x * QUICK_ACROSS), row = (int)(y * QUICK_DOWN);
    u8 cells[QUICK_CELLS];

    plus_quick_panel(player, cells);
    if (column < 0 || column >= QUICK_ACROSS || row < 0 || row >= QUICK_DOWN || cells[row * QUICK_ACROSS + column] == QUICK_NONE)
        return;
    q->shown = cells[row * QUICK_ACROSS + column];
    q->way = NO_WAY;
    if (open_row(q) || row_of(q->shown) != 0) {
        RingSoundTurn();
    } else if (begin_to_aim(q, hero)) {
        RingSoundAccept();
    } else {
        RingSoundRefuse();
    }
}

/* The one who stands nearest to where the finger was. */
static int target_at(const Quick *q, int x, int y)
{
    enum { FAR = 28 };
    int least = FAR * FAR, nearest = -1;

    for (int i = 0; i < COUNT(q->targets.who); i++) {
        const Actor *who = q->targets.who[i];
        const int across = who == NULL ? 0 : x - who->screen_x;
        const int down = who == NULL ? 0 : y - (who->screen_y - who->lift - who->height / 2);

        if (who != NULL && across * across + down * down < least) {
            least = across * across + down * down;
            nearest = i;
        }
    }
    return nearest;
}

static void obey_touch(int player, const Actor *hero)
{
    Player *p = &players[player];
    Quick *q = &p->quick;
    float at_x, at_y;
    int x, y, target;

    if (told_piece(player, TOUCH_ALLY))
        choose_whose(q, GIRL);
    if (told_piece(player, TOUCH_OTHER_ALLY))
        choose_whose(q, SPRITE_CHILD);
    if (told_piece(player, TOUCH_BAG))
        choose_whose(q, BOY);
    if (q->stage == QUICK_CHOOSES) {
        if (told_piece_on(player, TOUCH_PANEL, &at_x, &at_y))
            take_cell(player, hero, at_x, at_y);
        else if (told_piece(player, TOUCH_BACK))
            close_menu(p, 0);
        return;
    }
    if (told_piece(player, TOUCH_BACK)) {
        q->stage = QUICK_CHOOSES;
    } else if (told_piece(player, TOUCH_ALL) && q->targets.all_allowed) {
        q->targets.chosen = RING_ALL_TARGETS;
        do_it(p, hero, 0);
    } else if (told_tap(player, &x, &y) && (target = target_at(q, x, y)) >= 0) {
        q->targets.chosen = target;
        do_it(p, hero, 0);
    }
}

/* ---- a frame ---- */

/* Other buttons call it off; the button of the menu let go does it at once, unless the patterns are the simpler ones. */
static void aim(Player *p, const Actor *hero, u16 held, u16 pressed)
{
    const bool lets_go = p->before & quick_button() && !(held & quick_button()) && !plus(PLUS_SIMPLER_PATTERNS);
    Quick *q = &p->quick;

    if (!list_targets(q) || pressed & (BUTTON_A | BUTTON_X | BUTTON_Y)) {
        q->stage = QUICK_CHOOSES;
        begin_anew(q);
        return;
    }
    if (!can_aim(q, q->targets.chosen))
        aim_at_first(q, hero);
    aim_by_directions(q, hero, pressed);
    if (pressed & BUTTON_B || lets_go)
        do_it(p, hero, held);
}

/* While the button of the menu is held a direction opens or takes what it shows by itself. */
static void choose(Quick *q, const Actor *hero, u16 held, u16 pressed)
{
    const bool by_itself = held & quick_button() && !plus(PLUS_SIMPLER_PATTERNS);
    bool wants = pressed & BUTTON_B;

    if (pressed & (BUTTON_A | BUTTON_X | BUTTON_Y)) {
        choose_whose(q, pressed & BUTTON_Y ? GIRL : pressed & BUTTON_X ? SPRITE_CHILD : BOY);
        return;
    }
    go_way(q, held, pressed);
    if ((wants || by_itself) && open_row(q))
        return;
    if (by_itself && pressed & ANY_DIRECTION && (is_spell(q->shown) || is_item(q->shown)))
        wants = true;
    if (!wants)
        return;
    if (begin_to_aim(q, hero))
        RingSoundAccept();
    else
        RingSoundRefuse();
}

static void step_for_player(int player, Actor *hero, bool may)
{
    Player *p = &players[player];
    const u16 held = g.pads_held[player], pressed = held & (u16)~p->before;

    p->kept_back &= held;
    if (!may || hero == NULL || !plus_quick_offered(hero)) {
        if (p->quick.stage != QUICK_CLOSED)
            close_menu(p, held);
    } else if ((pressed & quick_button() && !(held & BUTTON_B)) || told_piece(player, TOUCH_QUICK)) {
        RingSoundOpen();
        if (p->quick.stage == QUICK_CLOSED)
            open_menu(&p->quick);
        else
            close_menu(p, held);
    } else if (p->quick.stage == QUICK_AIMS) {
        aim(p, hero, held, pressed);
    } else if (p->quick.stage == QUICK_CHOOSES) {
        choose(&p->quick, hero, held, pressed);
    }
    if (p->quick.stage != QUICK_CLOSED)
        obey_touch(player, hero);
    p->before = held;
    g.pads_held[player] &= (u16)~p->kept_back;
    g.pads_pressed[player] &= (u16)~p->kept_back;
    if (p->quick.stage != QUICK_CLOSED)
        g.pads_held[player] = g.pads_pressed[player] = 0;
}

void plus_quick_step(bool may)
{
    for (int player = 0; player < PLAYERS; player++) {
        Actor *hero = PlayerHero(player);

        if (hero != NULL)
            ViewsTurnTo(hero);          /* he aims at whom he sees */
        step_for_player(player, hero, may);
    }
    ViewsTurnToMain();
}
