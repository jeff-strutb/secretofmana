/* The ring's colors: those of the icons, how they glow, and the darkened screen behind the menu. */
#include "som.h"

enum { RING_MAGIC = 1 };
enum { OWNER_FIRST = 0x01 };                            /* bit of $1802: player one opened the ring */
enum { SCREEN_DARK = 0x01, INNER_CHOICE = 0x80 };       /* bits of $1803 */
enum { ICON_LIST = 0x1880, NO_ENTRY = 0xFFFF };
enum { LISTED_FLAGS = 0x20, GREY = 0x4000 };            /* an entry's second word lies $20 behind its first */
enum { ICON_COLORS = 5, ICON_COLOR_BYTES = 10 };
enum { HALF_BYTES = 0x80 };                             /* four palettes */
enum { COLORS_CHANGED = 0x04 };

/*
 * @routine D0:CB11 RingColorsOfTwelve
 * WHAT IT DOES: Makes the colors of twelve icons that are shown outside a ring.
 * HOW: Twelve entries without a mark; the colors go to the second half of the sprite palettes.
 * WAITS: no.
 * Entry: the list at $1880. Exit: nothing.
 */
void RingColorsOfTwelve(void)
{
    wr8(ring_count, 12);
    RingClearMarks();
    RingColorsSecondHalf();
}

/*
 * @routine D0:CB1F RingColors
 * WHAT IT DOES: Makes the colors of the ring's icons in the half of the sprite palettes that belongs to
 * them.
 * HOW: The second half when player one opened the ring, else the first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingColors(void)
{
    if ((rd16(ring_flags) & OWNER_FIRST) == 0) {
        RingColorsAt(0x0702);
        return;
    }
    RingColorsSecondHalf();
}

/*
 * @routine D0:CB2C RingColorsSecondHalf
 * WHAT IT DOES: Makes the icons' colors in the second half of the sprite palettes.
 * HOW: Behind the first, clear color.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingColorsSecondHalf(void)
{
    RingColorsAt(0x0782);
}

/*
 * @routine D0:CB2F RingColorsAt
 * WHAT IT DOES: Puts the five colors of every icon of the list into the sprite palettes.
 * HOW: The high byte of an entry is the number of its colors, five words each, at D2:C900. Before the
 * fourth, seventh and tenth icon a palette is full, and the next one's clear color is passed with a 0. An
 * entry with bit 14 in its word at $18A0 gets the greys at D0:CBCC instead. An empty entry takes colors
 * from behind the table by its own address, which nobody sees.
 * WAITS: no.
 * Entry: where the first color goes. Exit: nothing.
 */
void RingColorsAt(u16 to)
{
    wr16(ring_scratch, to);
    u16 number = 0;
    u16 left = rd16(ring_count) & 0xFF;
    do {
        u16 entry = (u16)(ICON_LIST + (number << 1));
        wr16(ring_scratch_word, (u16)(entry + LISTED_FLAGS));
        u16 color = entry;
        u16 icon = rd16(DP(at_pointer, entry));
        if (icon != NO_ENTRY) {
            color = (u16)(HI(icon) * ICON_COLOR_BYTES);
            if (number == 3 || number == 6 || number == 9) {
                RingPutColor(0);
            }
        }
        u16 flags = rd16(ring_scratch_word);
        if (rd16(DP(at_pointer, flags)) & GREY) {
            color = 0;
        }
        for (int i = 0; i < ICON_COLORS; i++) {
            color = RingCopyColor(color);
        }
        number++;
        left--;
    } while (left != 0);
    RingColorsChanged();
    RingKeepColors();
}

/*
 * @routine D0:CBA2 RingCopyColor
 * WHAT IT DOES: Puts one color of an icon into the palettes, or a grey for an entry that cannot be chosen.
 * HOW: From D2:C900, or from D0:CBCC when the entry's word has bit 14 set.
 * WAITS: no.
 * Entry: the color's place in the table; the address of the entry's word in $1820. Exit: the next place.
 */
u16 RingCopyColor(u16 from)
{
    u16 color = rd16(ring_icon_colors + from);
    u16 flags = rd16(ring_scratch_word);
    if (rd16(AT(0x00, flags)) & GREY) {
        color = rd16(ring_grey_colors + from);
    }
    RingPutColor(color);
    return (u16)(from + 2);
}

/*
 * @routine D0:CBBF RingPutColor
 * WHAT IT DOES: Puts a color into the palettes and goes on by one.
 * HOW: The place is kept in $1822.
 * WAITS: no.
 * Entry: the color. Exit: nothing.
 */
void RingPutColor(u16 color)
{
    u16 to = rd16(ring_scratch);
    wr16(AT(0x00, to), color);
    wr16(ring_scratch, (u16)(to + 2));
}

/*
 * @routine D0:CBD6 RingKeepColors
 * WHAT IT DOES: Keeps a copy of the icons' colors, from which their glow is made.
 * HOW: The four palettes go to $7E:8100; the counts of the glow start at 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingKeepColors(void)
{
    wr16(ring_entry_word, 0);
    wr16(ring_scratch_word, 0);
    u16 from = RingPalettes();
    for (u16 i = 0; i < HALF_BYTES; i = (u16)(i + 2)) {
        wr16(ring_colors_kept + i, rd16(at_pointer + from));
        from = (u16)(from + 2);
    }
}

/*
 * @routine D0:CBF6 RingGlow
 * WHAT IT DOES: Lets the icons of the magic ring glow; called every frame.
 * HOW: The elements glow one way, the spells of an open element another. No other ring glows.
 * WAITS: no.
 * Entry: two values that are handed back when nothing is done. Exit: the high byte of a word, and what the
 * copying left or those two values.
 */
struct r_a16_x8_y16 RingGlow(u8 x, u16 y)
{
    u16 ring = (u16)((rd16(ring_kind) & 0xFF) - RING_MAGIC);
    if (ring != 0) {
        return (struct r_a16_x8_y16){ ring, x, y };
    }
    u16 inner = rd16(ring_pick_flags) & INNER_CHOICE;
    if (inner != 0) {
        return RingGlowSpells(inner, x, y);
    }
    return RingGlowElements(inner, x, y);
}

/* Copies colors from the kept palettes to those that are shown. Gives the last color. */
static u16 show_kept_colors(u16 to, u16 bytes)
{
    u16 color = 0;

    for (u16 i = 0; i < bytes; i = (u16)(i + 2)) {
        color = rd16(ring_colors_kept + i);
        wr16(at_pointer + to, color);
        to = (u16)(to + 2);
    }
    return color;
}

/*
 * @routine D0:CC11 RingGlowElements
 * WHAT IT DOES: Makes the first color of every element's icon go from dark to white and back.
 * HOW: Every third frame the next of the ten colors at D9:FEF4 is put in as color 1, 6 and 11 of three
 * palettes, and all four are shown.
 * WAITS: no.
 * Entry: only the high byte of the word means anything; two values that are handed back on the frames
 * between. Exit: the same, or what the copying left.
 */
struct r_a16_x8_y16 RingGlowElements(u16 rest, u8 x, u16 y)
{
    enum { FRAMES = 3, SHADES = 10, PALETTES = 3 };

    u8 frame = (u8)(rd8(ring_glow_frames) + 1);
    if (frame < FRAMES) {
        wr8(ring_glow_frames, frame);
        RingGlowReturn();
        return (struct r_a16_x8_y16){ W(HI(rest), frame), x, y };
    }
    wr8(ring_glow_frames, 0);

    u16 shade = (u16)(rd16(ring_scratch_word) + 1);
    if (shade >= SHADES) {
        shade = 0;
    }
    wr16(ring_scratch_word, shade);
    wr16(ring_entry_word, rd16(element_glow_colors + (u16)(shade << 1)));

    u16 palette = PTR(ring_colors_kept);
    for (int i = 0; i < PALETTES; i++) {
        u16 at = (u16)(palette + 2);
        u16 color = rd16(ring_entry_word);
        wr16(at_pointer + at, color);
        wr16(at_pointer + 10 + at, color);
        wr16(at_pointer + 20 + at, color);
        palette = (u16)(palette + 0x20);
    }
    u16 to = RingPalettes();
    u16 last = show_kept_colors(to, HALF_BYTES);
    RingColorsChanged();
    RingGlowReturn();
    return (struct r_a16_x8_y16){ W(HI(last), COLORS_CHANGED), HALF_BYTES, (u16)(to + HALF_BYTES) };
}

/*
 * @routine D0:CC78 RingGlowReturn
 * WHAT IT DOES: Nothing.
 * HOW: The return that the two kinds of glow share.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingGlowReturn(void)
{
}

/*
 * @routine D0:CC79 RingGlowSpells
 * WHAT IT DOES: Moves the three spells of an open element: the colors of each go round, and those with two
 * pictures change between them.
 * HOW: Every twelfth frame $1822, which is added to the tiles, changes between 0 and $20. Every sixth
 * frame the five colors of each icon go round by one, and their palette is shown.
 * WAITS: no.
 * Entry: only the high byte of the word means anything; two values that are handed back on the frames
 * between. Exit: the same, or what the copying left.
 */
struct r_a16_x8_y16 RingGlowSpells(u16 rest, u8 x, u16 y)
{
    enum { PICTURE_FRAMES = 12, COLOR_FRAMES = 6, SECOND_PICTURE = 0x20, PALETTE_BYTES = 0x20, SPELLS = 3 };

    u8 high = HI(rest);
    u8 frame = (u8)(rd8(ring_picture_frames) + 1);
    if (frame >= PICTURE_FRAMES) {
        u16 picture = rd16(ring_scratch);
        high = HI(picture);
        picture = picture != 0 ? 0 : SECOND_PICTURE;
        wr16(ring_scratch, picture);
        x = LO(picture);
        frame = 0;
    }
    wr8(ring_picture_frames, frame);

    frame = (u8)(rd8(ring_glow_frames) + 1);
    if (frame < COLOR_FRAMES) {
        wr8(ring_glow_frames, frame);
        RingGlowReturn();
        return (struct r_a16_x8_y16){ W(high, frame), x, y };
    }
    wr8(ring_glow_frames, 0);

    struct r_a16_x16 spell = { 0, (u16)(PTR(ring_colors_kept) + 2) };
    for (int i = 0; i < SPELLS; i++) {
        spell = RingTurnSpellColors(spell.a, spell.x);
    }
    u16 to = RingPalettes();
    u16 last = show_kept_colors(to, PALETTE_BYTES);
    RingColorsChanged();
    return (struct r_a16_x8_y16){ W(HI(last), COLORS_CHANGED), PALETTE_BYTES, (u16)(to + PALETTE_BYTES) };
}

/*
 * @routine D0:CCD6 RingTurnSpellColors
 * WHAT IT DOES: Turns the five colors of a spell's icon round by one.
 * HOW: The first goes behind the last. A spell that blinks (bit 15 of its word at $18A0) keeps its colors.
 * WAITS: no.
 * Entry: twice the spell's number, the address of its colors. Exit: both for the next spell.
 */
struct r_a16_x16 RingTurnSpellColors(u16 spell, u16 colors)
{
    if ((rd16(ring_entry_marks + 1 + spell) & 0x80) == 0) {
        u16 first = rd16(at_pointer + colors);
        wr16(at_pointer + colors, rd16(at_pointer + 2 + colors));
        wr16(at_pointer + 2 + colors, rd16(at_pointer + 4 + colors));
        wr16(at_pointer + 4 + colors, rd16(at_pointer + 6 + colors));
        wr16(at_pointer + 6 + colors, rd16(at_pointer + 8 + colors));
        wr16(at_pointer + 8 + colors, first);
    }
    return (struct r_a16_x16){ (u16)(spell + 2), (u16)(colors + ICON_COLOR_BYTES) };
}

/*
 * @routine D0:CD18 RingPalettes
 * WHAT IT DOES: Tells where the four palettes of the icons are.
 * HOW: The second half of the sprite palettes when player one opened the ring, else the first.
 * WAITS: no.
 * Entry: nothing. Exit: $0700 or $0780.
 */
u16 RingPalettes(void)
{
    return (rd16(ring_flags) & OWNER_FIRST) ? 0x0780 : 0x0700;
}

/*
 * @routine D0:CD27 RingShopkeeperAndDarken
 * WHAT IT DOES: Gets the colors ready for a ring menu: the sprite palettes, then the darkened screen.
 * HOW: The first routine hands on a register that nobody uses afterwards; a 0 stands for it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: only the high byte means anything.
 */
u16 RingShopkeeperAndDarken(void)
{
    (void)RingSpriteColors(0);
    return RingDarkenScreen();
}

/*
 * @routine D0:CD2A RingDarkenScreen
 * WHAT IT DOES: Darkens the screen, keeping its colors, and waits a frame.
 * HOW: The colors are asked to be sent; the next vertical blank does it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: only the high byte means anything.
 */
u16 RingDarkenScreen(void)
{
    u16 last = RingKeepAndDarken();
    RingColorsChanged();
    return RingWaitFrameFar_a16x16(last);
}

/*
 * @routine D0:CD35 RingKeepAndDarken
 * WHAT IT DOES: Saves the colors of the background and halves them.
 * HOW: All eight palettes when bit 0 of $1803 is set. Else the first palette, which the text's window
 * uses, stays as it is but for its first color, and is only saved.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte means anything: the last color, darkened.
 */
u16 RingKeepAndDarken(void)
{
    enum { PALETTE_BYTES = 0x20, SCREEN_BYTES = 0x0100 };

    u16 at = 0;
    if ((rd16(ring_pick_flags) & SCREEN_DARK) == 0) {
        at = RingDarkenColor(at).x;
        for (; at < PALETTE_BYTES; at = (u16)(at + 2)) {
            wr16(screen_colors_kept + at, rd16(screen_palettes + at));
        }
    }
    struct r_a16_x16 color;
    do {
        color = RingDarkenColor(at);
        at = color.x;
    } while (at < SCREEN_BYTES);
    return color.a;
}

/*
 * @routine D0:CD5C RingDarkenColor
 * WHAT IT DOES: Saves a color of the background and halves it.
 * HOW: Shifted right by one, with the bits that fall into the next of the three parts cleared. Saved at
 * $7E:8000.
 * WAITS: no.
 * Entry: the color's place. Exit: the dark color, the next place.
 */
struct r_a16_x16 RingDarkenColor(u16 at)
{
    u16 color = rd16(screen_palettes + at);
    wr16(screen_colors_kept + at, color);
    color = (u16)(color >> 1 & 0x3DEF);
    wr16(screen_palettes + at, color);
    return (struct r_a16_x16){ color, (u16)(at + 2) };
}

/*
 * @routine D0:CD6D RingLightenScreen
 * WHAT IT DOES: Gives the background its saved colors back.
 * HOW: The first color and palettes 1 to 7. The rest of palette 0 is left as it is.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte means anything: the last color's.
 */
u16 RingLightenScreen(void)
{
    u16 color = rd16(screen_colors_kept);
    wr16(screen_palettes, color);
    for (u16 at = 0x20; at < 0x0100; at = (u16)(at + 2)) {
        color = rd16(screen_colors_kept + at);
        wr16(screen_palettes + at, color);
    }
    RingColorsChanged();
    return W(HI(color), COLORS_CHANGED);
}

/*
 * @routine D0:CD8E RingSpriteColors
 * WHAT IT DOES: Puts the colors for the ring's own sprites into the first sprite palette; in a shop the
 * shopkeeper's.
 * HOW: Fifteen colors from C8:1E6A to the palette's second color on.
 * WAITS: no.
 * Entry: a value that is handed back outside a shop. Exit: that, or what the shopkeeper's colors left.
 */
u8 RingSpriteColors(u8 kept)
{
    enum { COLOR_BYTES = 0x1E };

    if ((rd16(ring_menu_kind) & 0xFF) != 0) {
        return ShopRingKeeperColors();
    }
    for (u16 i = 0; i < COLOR_BYTES; i = (u16)(i + 2)) {
        wr16(sprite_palettes + 2 + i, rd16(ring_sprite_colors + i));
    }
    RingColorsChanged();
    return kept;
}

/*
 * @routine D0:CDA9 RingColorsChanged
 * WHAT IT DOES: Asks for the colors to be sent to the screen.
 * HOW: Bit 2 of $EC tells the vertical blank to do it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingColorsChanged(void)
{
    set8(blank_wanted, COLORS_CHANGED);
}

/*
 * @routine D0:CDB2 ShopRingKeeperColors
 * WHAT IT DOES: Puts the shopkeeper's colors into the sprite palettes.
 * HOW: The first byte of the second part of the keeper's record is his kind; it is kept in $185B. The
 * screen chip multiplies it by 30, the size of his colors at C8:1000. Sixteen words are copied, one more
 * than there are colors.
 * Original bug: the palette's number is multiplied by 512, not by 32. For palette 0 that is no matter; for
 * palette 4, when another than player one asked, the colors go to $0F02 and are never seen.
 * WAITS: no.
 * Entry: the keeper's record in $183E. Exit: $20, the low byte of where the copying ended.
 */
u8 ShopRingKeeperColors(void)
{
    enum { COLOR_BYTES = 30, WORDS = 16 };

    u16 keeper = rd16(ring_owner_record);
    u8 kind = rd8(member_kind + keeper);
    wr8(shop_price_code, kind);
    wr8(M7A, kind);
    wr8(M7A, 0);
    wr8(M7B, COLOR_BYTES);
    u16 from = rd16(MPYL);
    wr8(M7B, COLOR_BYTES);
    u16 to = (u16)(RingPaletteFar(0) << 9);
    for (int i = 0; i < WORDS; i++) {
        wr16(sprite_palettes + 2 + to, rd16(object_colour_sets + from));
        from = (u16)(from + 2);
        to = (u16)(to + 2);
    }
    return LO(to);
}
