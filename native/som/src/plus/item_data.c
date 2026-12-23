/* item_data.c: "New Game +": the looks of the items that are others there, in the copies of the data. */
#include "plus/data_work.h"

#include <string.h>

#include "menu/ring.h"

void plus_put_items(void)
{
    /* as the spell that takes magic off, in the blue of the herb */
    static const u8 herb[] = { 0xB0, 0x88, 0xF1, 0x2D, 0x07, 0x27, 0xFF };
    /* the nut's own: a light that grows, and stars out of it */
    static const u8 coconut[] = {
        0xB9, 0x03, 0xC5, 0xAD, 0xF1, 0xCA, 0x00, 0x27, 0xB0, 0x85, 0xB4, 0x2F, 0xF9, 0x06, 0x0F, 0xF1, 0xB0, 0x01, 0x27, 0xF1, 0xC5, 0x01,
        0x27, 0x00, 0x16, 0x00, 0x17, 0x00, 0x18, 0x00, 0x19, 0x00, 0x1A, 0x80, 0xFF
    };
    ItemEffect *effects = PLUS_TABLE(ItemEffect, false, item_effects);

    if (plus(PLUS_MAGICAL_HERB))
        effects[ITEM_MEDICAL_HERB].script = plus_add_spell_script(herb, sizeof herb);
    if (plus(PLUS_FAERIE_COCONUT))
        effects[ITEM_UNUSED_NUT].script = plus_add_spell_script(coconut, sizeof coconut);
}
