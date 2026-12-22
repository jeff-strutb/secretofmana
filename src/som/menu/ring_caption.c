/* The line of text at a ring: the name of the chosen entry, and the text engine that writes it. */
#include "som.h"

enum { RING_ITEMS = 0, RING_MAGIC = 1, RING_SETTINGS = 2, RING_WEAPONS = 3 };
enum { SHOP_BUY = 1, SHOP_SELL = 2 };                           /* $1847 */
enum { GIRL = 1 };
enum { CAPTION_WANTED = 0x04 };                                 /* bit of $1802 */
/* Bits of $1803. */
enum { WINDOW_WAS_OPEN = 0x01, NO_CAPTION = 0x10, PICKING_TARGET = 0x20, INNER_CHOICE = 0x80 };
enum { TEXT_RUNS = 0x01, WINDOW_OPEN = 0x20 };                  /* of $1D04, and of $1D12 */
enum { NOTHING = 0xFF, BIN = 0xFE, THING = 0x3F, ITEM = 0x1F }; /* a byte of the bags */
/* The caption is a little text of its own: codes for a name, each with a number behind it. */
enum { CAPTION = 0x19D0, CODE_ENEMY = 0x54, CODE_THING = 0x55, CODE_SPELL = 0x56, CODE_PERSON = 0x57 };
enum { NAME_BIN = 0x9B, NAME_ALL = 0x9C, FIRST_ELEMENT = 0x2A };
/* Three texts of one code: open the window, close it, write the money. */
enum { TEXT_OPEN = 0xD5D1, TEXT_CLOSE = 0xD5D3, TEXT_MONEY = 0xD5D5 };

/* Both widths of RingCaptionFrame. */
static u16 caption_frame(u16 rest)
{
    if (rd8(ring_flags) & CAPTION_WANTED) {
        clear8(ring_flags, CAPTION_WANTED);
        if (!(rd8(ring_pick_flags) & NO_CAPTION)) {
            wr16(ring_caption, 0x527F);
            wr16(ring_caption + 2, CODE_THING);
            wr16(ring_caption + 4, 0);
            wr8(ring_caption + 3, RingEntryNumber());
            RingCaptionName();
            RingCaptionNumbers();
            RingStartText(0, CAPTION);
            wr8(text_caller, 0);
            return TextDoorMessageFrame(0).a;
        }
    }
    if (!(rd8(text_status) & TEXT_RUNS)) {
        return W(HI(rest), TEXT_RUNS);
    }
    wr8(text_caller, 0);
    return TextDoorMessageFrame(0).a;
}

/*
 * @routine D0:D397 RingCaptionFrame
 * WHAT IT DOES: Every frame: writes the caption of the chosen entry when it is wanted, and lets the text
 * engine go on while it has something to write.
 * HOW: The caption is put together at $19D0: the window cleared, then a name and what belongs to it. With
 * bit 4 of $1803 none is written. The engine keeps Y for itself or hands it back; X and Y are saved here,
 * so a 0 stands for it. The other width does the same.
 * WAITS: no.
 * Entry: only the high byte of the word means anything. Exit: the same.
 */
u16 RingCaptionFrame(u16 rest)
{
    return caption_frame(rest);
}

u16 RingCaptionFrame_x16(u16 rest)
{
    return caption_frame(rest);
}

/* The caption while a target is picked: a hero's or an enemy's name, or that it is for all. */
static void name_target(void)
{
    enum { FIRST_ENEMY = 0xE600, UNNAMED_ENEMY = 0xEA };

    u16 choice = rd16(ring_scratch);
    u16 record = rd16(AT(0x00, choice));
    if (record == 0xFFFF) {
        wr16(ring_caption + 2, NAME_ALL << 8 | CODE_THING);
        return;
    }
    if (record < FIRST_ENEMY) {
        wr16(ring_caption + 2, CODE_PERSON);
        wr16(ring_caption + 3, HI(record) >> 1 & 3);
        return;
    }
    wr16(ring_caption + 2, CODE_ENEMY);
    if ((rd16(actor_kind + record) & 0xFF) == UNNAMED_ENEMY) {
        wr16(ring_caption + 2, 0x56 << 8 | CODE_ENEMY);
        wr16(ring_caption + 4, 0);
        return;
    }
    wr16(ring_caption + 3, rd16(actor_kind + record));
}

/* The number of a shop's thing among the names. */
static void name_goods(void)
{
    u16 at = (u16)((rd16(ring_caption + 3) & 0xFF) + rd16(ring_goods));
    u8 thing = LO(rd16(ring_data_bank + at));
    wr8(ring_caption + 3, thing < 0xBA ? (u8)(thing + 0xCD) : (u8)(thing - 0x32));
}

/* The magic ring: an element, or with one open its spell. */
static void name_magic(void)
{
    wr16(ring_caption + 2, CODE_SPELL);
    if (rd16(ring_pick_flags) & INNER_CHOICE) {
        wr8(ring_caption + 3, RingChosenSpell());
        return;
    }
    struct r_a8_x16 element = (rd16(ring_character) & GIRL) ? RingGirlElement() : RingSpriteElement();
    wr8(ring_caption + 3, (u8)(LO(element.x) + FIRST_ELEMENT));
}

/* The number of the weapon at an entry: empty places are not on the ring, so they are not counted. */
static u8 find_weapon(u8 place, u8 entry)
{
    u8 held;

    do {
        do {
            held = rd8(names_and_pack + place);
            place++;
        } while (held == NOTHING);
        entry--;
    } while (!(entry & 0x80));
    return LO(RingThingNumber(held & THING, (u8)(place - 1)));
}

/* The thing at an entry of the pack or the armor rings. False if the caption is finished with it. */
static bool find_thing(u8 first_place)
{
    u8 place = (u8)(first_place + rd8(ring_caption + 3));
    if (rd8(ring_kind) != RING_ITEMS) {
        place = (u8)(place - rd8(ring_caption + 3));
        place = RingEntryPlace(place);
    }
    u8 held = rd8(names_and_pack + place);
    if (held >= BIN) {
        if (held == NOTHING && rd8(ring_menu_kind) != 0) {
            wr8(ring_caption + 2, 0);
        } else {
            wr8(ring_caption + 3, NAME_BIN);
        }
        return false;
    }
    held &= THING;
    if (rd8(ring_kind) == RING_ITEMS) {
        held &= ITEM;
    }
    wr8(ring_caption + 3, held);
    return true;
}

/*
 * @routine D0:D3F0 RingCaptionName
 * WHAT IT DOES: Puts the name of the chosen entry into the caption: which list it is in, and its number.
 * HOW: The code goes to $19D2, the number to $19D3, where the entry's number stands at the start. While a
 * target is picked it is the target's name. For a ring the two bytes at D0:D564 are the kind's first place
 * in the bags and its first name; $1859 keeps their address. An empty place is the bin's name in the
 * character's own menu and ends the text in a shop. An enemy whose number is $EA goes by the name of
 * number $56.
 * WAITS: no.
 * Entry: the entry's number at $19D3. Exit: nothing.
 */
void RingCaptionName(void)
{
    enum { RING_PLACES_AND_NAMES = 0xD564 };

    if (rd8(ring_pick_flags) & PICKING_TARGET) {
        name_target();
        return;
    }
    if (rd8(ring_menu_kind) == SHOP_BUY) {
        name_goods();
        return;
    }

    u16 kind = (u16)(((rd16(ring_kind) & 0xFF) << 1) + RING_PLACES_AND_NAMES);
    wr16(ring_caption_kind, kind);
    u8 ring = rd8(ring_kind);
    if (ring == RING_MAGIC) {
        name_magic();
        return;
    }
    if (ring == RING_WEAPONS) {
        u8 place = rd8(object_kinds + kind);
        u8 entry = rd8(ring_caption + 3);
        wr8(ring_caption + 3, find_weapon(place, entry));
    } else if (ring != RING_SETTINGS) {
        if (!find_thing(rd8(object_kinds + kind))) {
            return;
        }
    }
    kind = rd16(ring_caption_kind);
    u8 name = rd8(object_kinds + 1 + kind);
    name = (u8)(name + rd8(ring_caption + 3));
    wr8(ring_caption + 3, name);
}

/*
 * @routine D0:D530 RingEntryPlace
 * WHAT IT DOES: Gives the place in the bags of the chosen entry of an armor ring.
 * HOW: The place on the ring and how far it was turned at the start, going round at the number of entries.
 * The last entry is the bin, which was added after the turning: where the sum comes back to the start of
 * the turn, it is the bin. When selling there is no bin.
 * WAITS: no.
 * Entry: the kind's first place. Exit: the entry's place.
 */
u8 RingEntryPlace(u8 first_place)
{
    if (rd8(ring_menu_kind) == SHOP_SELL) {
        return (u8)(RingEntryNumber() + first_place);
    }
    u8 entry = rd8(ring_entry);
    entry = (u8)(entry + rd8(ring_turned));
    u8 next = (u8)(entry + 1);
    if (next >= rd8(ring_count)) {
        entry = (u8)(next - rd8(ring_count));
        if (entry == rd8(ring_turned)) {
            entry = (u8)(rd8(ring_count) - 1);
        }
    }
    return (u8)(entry + first_place);
}

/*
 * @routine D0:D572 RingWaitText
 * WHAT IT DOES: Lets a text that is running go on for a frame before the ring's window opens.
 * HOW: Waits a frame, then looks again.
 * WAITS: for the vertical blank.
 * Entry: only the high byte of the word means anything. Exit: nothing.
 */
void RingWaitText(u16 rest)
{
    RingOpenWindow(RingWaitFrameFar_x16(rest));
}

/*
 * @routine D0:D576 RingOpenWindow
 * WHAT IT DOES: Opens the text window for a ring menu.
 * HOW: A character's menu waits until a text that is running has ended. If the window is open already, bit
 * 0 of $1803 notes that it is to stay so; else the text that opens it runs. The value of Y that the text
 * engine takes is only handed through and used by nobody here, so a 0 stands for it.
 * WAITS: until the texts have ended.
 * Entry: only the high byte of the word means anything. Exit: nothing.
 */
void RingOpenWindow(u16 rest)
{
    if (rd8(ring_menu_kind) == 0) {
        if (rd8(text_status) & TEXT_RUNS) {
            RingWaitText(rest);
            return;
        }
        if (rd8(text_send_wanted) & WINDOW_OPEN) {
            set8(ring_pick_flags, WINDOW_WAS_OPEN);
            RingTextReturn();
            return;
        }
    }
    (void)RingRunText(TEXT_OPEN, 0);
}

/*
 * @routine D0:D599 ShopRingWriteMoney
 * WHAT IT DOES: Writes the party's money anew in the money window.
 * HOW: Runs the text of that one code.
 * WAITS: until the text has ended.
 * Entry: a value that may be handed through. Exit: as RingWaitTextEnd.
 */
struct r_a16_y16 ShopRingWriteMoney(u16 kept)
{
    return RingRunText(TEXT_MONEY, kept);
}

/*
 * @routine D0:D5A0 RingCloseWindow
 * WHAT IT DOES: Closes the text window when a ring menu ends, unless it was open before.
 * HOW: Waits a frame and runs the text that closes it.
 * WAITS: until the text has ended.
 * Entry: only the high byte of the word means anything; a value that is handed back when nothing is done.
 * Exit: that, or what the text left.
 */
u8 RingCloseWindow(u16 rest, u8 kept)
{
    if (rd8(ring_pick_flags) & WINDOW_WAS_OPEN) {
        RingTextReturn();
        return kept;
    }
    (void)RingWaitFrameFar_a16x16(rest);
    return LO(RingRunText(TEXT_CLOSE, kept).y);
}

/*
 * @routine D0:D5B2 RingRunText
 * WHAT IT DOES: Runs a text that lies in this bank.
 * HOW: Adds the bank, $D0.
 * WAITS: until the text has ended.
 * Entry: the text's address, a value that may be handed through. Exit: as RingWaitTextEnd.
 */
struct r_a16_y16 RingRunText(u16 text, u16 kept)
{
    return RingRunTextOf(0xD0, text, kept);
}

/*
 * @routine D0:D5B5 RingRunTextOf
 * WHAT IT DOES: Runs a text of any bank to its end.
 * HOW: Starts it, does its first frame at once, and waits for the end. Waiting keeps Y as the first frame
 * left it.
 * WAITS: until the text has ended.
 * Entry: the text's bank and address, a value that may be handed through. Exit: only the high byte of the
 * word means anything; what the first frame left.
 */
struct r_a16_y16 RingRunTextOf(u8 bank, u16 text, u16 kept)
{
    RingStartText(bank, text);
    wr8(text_caller, 0);
    struct r_a16_y16 first = TextDoorMessageFrame(LO(kept));
    return (struct r_a16_y16){ RingWaitTextEnd(first.a), first.y };
}

/*
 * @routine D0:D5C1 RingWaitTextEnd
 * WHAT IT DOES: Waits until the text that is running has ended.
 * HOW: A frame at a time; the frame's end lets the text go on.
 * WAITS: until the text has ended, one frame at least.
 * Entry: only the high byte of the word means anything. Exit: the same. Y is left as it was.
 */
u16 RingWaitTextEnd(u16 rest)
{
    do {
        rest = RingWaitFrameFar_x16(rest);
    } while (rd8(text_status) & TEXT_RUNS);
    RingTextReturn();
    return W(HI(rest), TEXT_RUNS);
}

/*
 * @routine D0:D5CE RingTextReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that the routines for texts share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingTextReturn(void)
{
}

/*
 * @routine D0:D5D7 RingStartText
 * WHAT IT DOES: Gives the text engine a new text.
 * HOW: One that is still running is broken off first.
 * WAITS: no.
 * Entry: the text's bank and address. Exit: nothing.
 */
void RingStartText(u8 bank, u16 text)
{
    if (rd8(text_status) & TEXT_RUNS) {
        (void)TextDoorReset();
    }
    wr8(text_bank, bank);
    wr16(text_pointer, text);
}
