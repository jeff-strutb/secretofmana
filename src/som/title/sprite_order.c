/* Putting the title program's groups of four sprites into the order of their priorities. */
#include "som.h"

/* The records of single sprites and of groups of four, 16 bytes each. */
#define GROUP_FIRST_SPRITE title_record_head /* the four sprites' addresses, a word each */
#define GROUP_PLACE        (title_record_head + 9)
#define SPRITE_NUMBER      (title_record_head + 10) /* and the priority in the byte after it */
enum { GROUPS = 32, RECORD = 16 };

/* The copy of the hardware's sprite table: 4 bytes a sprite, then 2 bits a sprite. */
enum { TABLE_BYTES = 0x0220, GROUP_BYTES = 16 };
#define TABLE_HIGH_BITS (title_page_owners + 60)

/*
 * @routine E0:B840 TitleSpriteOrderApply
 * WHAT IT DOES: Was meant to move the entries of the hardware's sprite table so that each group of four
 * sprites lies at its new place.
 * HOW: Copies the table aside and takes from the copy, group by group, the 16 bytes and the byte of high
 * bits. Original bugs: the inner loop counts down the counter of the groups and not its own, so after the
 * first group, which copies 32 words, that counter goes from 0 to $FFFF, every later group copies 65535
 * words over bank 7F, and the routine never ends. The new place is also read as a word, with the next
 * byte's number in its high half. If there is no memory the original returns with A at the wrong width and
 * runs astray; here it just returns. Only TitleSpriteOrderSort calls it, and nothing calls that.
 * WAITS: no, but it never ends once it has its memory.
 * Entry: nothing. Exit: nothing.
 */
void TitleSpriteOrderApply(void)
{
    u16 copy = TitleMemoryTake(TABLE_BYTES);
    u16 group, left;

    if (copy == 0) {
        return;
    }
    (void)TitleMemoryCopyUp(TABLE_BYTES, rd16(title_sprite_buffer), copy);
    group = rd16(title_sprite_groups);
    left = GROUPS;
    do {
        u16 sprite = rd16(GROUP_FIRST_SPRITE + group);
        u16 number = rd16(SPRITE_NUMBER + sprite) & 0x007F;
        u16 from = (u16)(number * GROUP_BYTES + copy);
        u16 place = rd16(GROUP_PLACE + group);
        u16 to = (u16)(place * GROUP_BYTES + rd16(title_sprite_buffer));

        do {
            wr16(title_record_head + to, rd16(title_record_head + from));
            to = (u16)(to + 2);
            from = (u16)(from + 2);
            left = (u16)(left - 1);
        } while (left != 0);

        from = (u16)(place + rd16(title_sprite_buffer));
        to = (u16)(number + copy);
        wr8(TABLE_HIGH_BITS + to, rd8(TABLE_HIGH_BITS + from));
        group = (u16)(group + RECORD);
        left = (u16)(left - 1);
    } while (left != 0);
    TitleMemoryGive(copy);
}

/*
 * @routine E0:B8CF TitleSpriteOrderSort
 * WHAT IT DOES: Was meant to put the groups of four sprites into a new order after one of them got another
 * priority.
 * HOW: Only if the mark of a change is set, which it clears. For 32 sprite records it writes the record's
 * address into a list of 256 bytes, at the sprite's priority times 64 plus a quarter of its number, so that
 * the list is in the order of the priorities. Places are then given out along the list, from $7C down in
 * steps of 4. An original slip: a quarter of the number is not an even step, so neighbours in the list
 * overwrite each other. TitleSpriteOrderApply does the rest, and does not come back from it. Nothing in the
 * program calls this one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSpriteOrderSort(void)
{
    enum { LIST_BYTES = 0x0100, PLACES = 0x80 };
    u16 list, sprite, at;
    u8 place;
    int i;

    if (rd8(title_sprite_kind_changed) == 0) {
        return;
    }
    wr8(title_sprite_kind_changed, 0);
    list = TitleMemoryTakeFilled(0x0000, LIST_BYTES);
    if (list == 0) {
        return;
    }
    sprite = rd16(title_sprites);
    for (i = 0; i < GROUPS; i++) {
        at = (u16)((rd16(SPRITE_NUMBER + sprite) >> 2) + list);
        wr16(title_record_head + at, sprite);
        sprite = (u16)(sprite + RECORD);
    }

    at = (u16)(list - 2);
    place = PLACES;
    do {
        do {
            at = (u16)(at + 2);
            sprite = rd16(title_record_head + at);
        } while (sprite == 0);
        place = (u8)(place - 4);
        wr8(GROUP_PLACE + sprite, place);
    } while (place != 0);
    TitleMemoryGive(list);
    TitleSpriteOrderApply();
}
