/* ring_colors.c: the colours of a ring: those of the icons, how they glow, and the darkened screen behind the menu. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/ring.h"
#include "menu/ring_open.h"
#include "video/video.h"

enum { PALETTE = 16, HALF = 4 * PALETTE, ICON_COLOURS = 5, ICONS_PER_PALETTE = 3 };

static KEEP u16 icon_colours[HALF];     /* the icons' palettes as they were made: the glow changes them */
static KEEP u16 screen_kept[128];       /* the layers' colours before the menu */
static KEEP int glow_frames, picture_frames; /* since the last step of the glow, and since the last change of the pictures */

/*
 * @routine D0:CD18 RingPalettes
 * WHAT IT DOES: Gives the four palettes of the icons.
 */
static u16 *RingPalettes(void)
{
    return &g.sprite_palettes[ring.upper_palettes ? HALF : 0];
}

/* The five colours of one icon. The first colour of a palette is clear: before the icon that begins a palette after the
   first, one place gets a 0. */
static u16 *put_icon(u16 *to, int number, const u16le *from)
{
    if (number != 0 && number % ICONS_PER_PALETTE == 0)
        *to++ = 0;
    for (int i = 0; i < ICON_COLOURS; i++)
        *to++ = from[i];
    return to;
}

/*
 * @routine D0:CBD6 RingKeepColors
 * WHAT IT DOES: Keeps a copy of the icons' colours, from which their glow is made, and starts the glow over.
 */
static void RingKeepColors(const u16 *palettes)
{
    ring.glow_shade = 0;
    for (int i = 0; i < HALF; i++)
        icon_colours[i] = palettes[i];
}

/*
 * @routine D0:CB11 RingColorsOfTwelve
 * WHAT IT DOES: Makes the colours of icons that are on no ring, in the second half of the sprite palettes, and shows them.
 */
void RingColorsOfTwelve(const RingIcon *icons, int count)
{
    u16 *half = &g.sprite_palettes[HALF];
    u16 *to = half + 1;

    for (int i = 0; i < count; i++)
        to = put_icon(to, i, &data.ring_icon_colors[icons[i].colours * ICON_COLOURS]);
    video_colours(128 + HALF, HALF, half);
}

/*
 * @routine D0:CB1F RingColors
 * @routine D0:CB2C RingColorsSecondHalf
 * @routine D0:CB2F RingColorsAt
 * @routine D0:CBA2 RingCopyColor
 * @routine D0:CBBF RingPutColor
 * WHAT IT DOES: Puts the five colours of every icon of the ring into the half of the sprite palettes that is the icons'.
 * HOW: Three icons share a palette. An entry that cannot be chosen gets the greys instead.
 */
void RingColors(void)
{
    u16 *half = RingPalettes();
    u16 *to = half + 1;

    for (int i = 0; i < ring.count; i++) {
        const RingListed *entry = &ring.list[i];
        to = put_icon(to, i, entry->refused ? data.ring_grey_colors
                                            : &data.ring_icon_colors[entry->icon.colours * ICON_COLOURS]);
    }
    g.blank_wanted |= WANT_COLOURS;
    RingKeepColors(half);
}

/* Shows the first `count` of the kept colours. */
static void show_kept_colours(int count)
{
    u16 *to = RingPalettes();

    for (int i = 0; i < count; i++)
        to[i] = icon_colours[i];
    g.blank_wanted |= WANT_COLOURS;
}

/*
 * @routine D0:CC11 RingGlowElements
 * WHAT IT DOES: Makes the first colour of every element's icon go from dark to white and back.
 * HOW: Every third frame the next of ten colours, the same for all, those that cannot be chosen among them.
 */
static void RingGlowElements(void)
{
    enum { FRAMES = 3, SHADES = 10, PALETTES = 3 };

    if (++glow_frames < FRAMES)
        return;
    glow_frames = 0;
    ring.glow_shade = ring.glow_shade + 1 < SHADES ? ring.glow_shade + 1 : 0;

    for (int palette = 0; palette < PALETTES; palette++)
        for (int icon = 0; icon < ICONS_PER_PALETTE; icon++)
            icon_colours[palette * PALETTE + 1 + icon * ICON_COLOURS] = data.element_glow_colors[ring.glow_shade];
    show_kept_colours(HALF);
}

/*
 * @routine D0:CCD6 RingTurnSpellColors
 * WHAT IT DOES: Turns the five colours of a spell's icon round by one: the first goes behind the last.
 */
static void RingTurnSpellColors(u16 *colours)
{
    u16 first = colours[0];

    for (int i = 1; i < ICON_COLOURS; i++)
        colours[i - 1] = colours[i];
    colours[ICON_COLOURS - 1] = first;
}

/*
 * @routine D0:CC79 RingGlowSpells
 * WHAT IT DOES: Moves the three spells of an open element: the colours of each go round, but those with two pictures keep
 * theirs and change between the pictures.
 */
static void RingGlowSpells(void)
{
    enum { PICTURE_FRAMES = 12, COLOUR_FRAMES = 6, SECOND_PICTURE = 0x20, SPELLS = 3 };

    if (++picture_frames >= PICTURE_FRAMES) {
        picture_frames = 0;
        ring.picture_shift = ring.picture_shift != 0 ? 0 : SECOND_PICTURE;
    }
    if (++glow_frames < COLOUR_FRAMES)
        return;
    glow_frames = 0;
    for (int i = 0; i < SPELLS; i++)
        if (!ring.list[i].two_pictures)
            RingTurnSpellColors(&icon_colours[1 + i * ICON_COLOURS]);
    show_kept_colours(PALETTE);
}

/*
 * @routine D0:CBF6 RingGlow
 * WHAT IT DOES: Lets the icons of the magic ring glow: the elements one way, the spells of an open element another.
 */
void RingGlow(void)
{
    if (ring.kind != RING_MAGIC)
        return;
    if (ring.spells_open)
        RingGlowSpells();
    else
        RingGlowElements();
}

/*
 * @routine D0:CD5C RingDarkenColor
 * WHAT IT DOES: Halves a colour of the layers.
 */
static void RingDarkenColor(u16 *colour)
{
    *colour = *colour >> 1 & 0x3DEF;    /* without the bits that fall into the next of the three parts */
}

/*
 * @routine D0:CD2A RingDarkenScreen
 * @routine D0:CD35 RingKeepAndDarken
 * WHAT IT DOES: Keeps the colours of the layers and halves them; the first palette, which the text's window uses, only
 * in its first colour. (The original could darken all of it too, for a routine that nothing calls.)
 */
void RingDarkenScreen(void)
{
    for (int i = 0; i < COUNT(screen_kept); i++) {
        screen_kept[i] = g.screen_palettes[i];
        if (i == 0 || i >= PALETTE)
            RingDarkenColor(&g.screen_palettes[i]);
    }
    g.blank_wanted |= WANT_COLOURS;
}

/*
 * @routine D0:CD6D RingLightenScreen
 * WHAT IT DOES: Gives the layers their kept colours back, the first and palettes 1 to 7. The rest of palette 0 is left as
 * it is.
 */
void RingLightenScreen(void)
{
    g.screen_palettes[0] = screen_kept[0];
    for (int i = PALETTE; i < COUNT(screen_kept); i++)
        g.screen_palettes[i] = screen_kept[i];
    g.blank_wanted |= WANT_COLOURS;
}

/*
 * @routine D0:CDB2 ShopRingKeeperColors
 * WHAT IT DOES: Puts the shopkeeper's colours into the sprite palette of the ring's own sprites.
 * HOW: Sixteen are copied, one more than there are, so the next palette's clear colour changes too.
 * Original bug: that palette was found only when it is the first. When another player than the first opened the menu it is
 * the fifth, the colours went astray, and the frame and the marks have whatever colours are there.
 */
static void ShopRingKeeperColors(void)
{
    enum { SET = 15 };
    const u16le *from = &data.object_colour_sets[ring.keeper->kind * SET];

    if (RingPalette(0) != 0)
        return;
    for (int i = 0; i <= SET; i++)
        g.sprite_palettes[1 + i] = from[i];
}

/*
 * @routine D0:CD8E RingSpriteColors
 * WHAT IT DOES: Puts the colours for the ring's own sprites into the first sprite palette; in a shop the shopkeeper's.
 */
static void RingSpriteColors(void)
{
    if (ring.menu != RING_MENU_CHARACTER) {
        ShopRingKeeperColors();
        return;
    }
    for (int i = 0; i < PALETTE - 1; i++)
        g.sprite_palettes[1 + i] = data.ring_sprite_colors[i];
    g.blank_wanted |= WANT_COLOURS;
}

/*
 * @routine D0:CD27 RingShopkeeperAndDarken
 * WHAT IT DOES: Gets the colours ready for a ring menu: the sprites' first palette, then the darkened screen.
 */
void RingShopkeeperAndDarken(void)
{
    RingSpriteColors();
    RingDarkenScreen();
}
