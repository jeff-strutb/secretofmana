/* The title program's sprites: 128 records, 32 groups of four, and the buffer that goes to the screen. */
#include "som.h"

/* A sprite's record, 16 bytes, 128 of them from the address in title_sprites. */
#define SPRITE_FLAGS     title_record_head /* $C0 the flips, $02 the large size */
#define SPRITE_PALETTE   (title_record_head + 1)
#define SPRITE_Y         (title_record_head + 2)
#define SPRITE_X         (title_record_head + 4)
#define SPRITE_X_HIGH    (title_record_head + 5)
#define SPRITE_TILE      (title_record_head + 6)
#define SPRITE_TILE_HIGH (title_record_head + 7)
#define SPRITE_USED      (title_record_head + 8)
#define SPRITE_NUMBER    (title_record_head + 10)
#define SPRITE_KIND      (title_record_head + 11) /* the low two bits are the priority on the screen */
#define SPRITE_GROUP     (title_record_head + 12)
enum { SPRITES = 128, RECORD_BYTES = 16 };

/* A group's record, 16 bytes, 32 of them from the address in title_sprite_groups: the addresses of its sprites, then
   used, number and kind at the same places as a sprite has them. */
#define GROUP_SPRITES      title_record_head
#define GROUP_FIRST_SPRITE (title_record_head + 9)
#define GROUP_FIRST_WORD   (title_record_head + 10) /* the same as a word address in the sprite memory */
enum { GROUPS = 32, GROUP_SIZE = 4 };

/* The buffer, laid out as the sprite memory is: four bytes a sprite, then two bits each. */
#define ENTRY_X    title_record_head
#define ENTRY_Y    (title_record_head + 1)
#define ENTRY_TILE (title_record_head + 2)
#define ENTRY_LOOK (title_record_head + 3)
#define EXTRA_BITS (title_page_owners + 60)
enum { BUFFER_BYTES = 0x0220 };

/* Lines and columns: 16 above and to the left of the screen still show a part. */
enum { MARGIN = 16, LINES = 224, COLUMNS = 256, HIDDEN_LINE = 0xF0, HIDDEN_Y = 0xFFF0 };

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_SPRITES = 4, NO_WAIT = 0xFF };

/*
 * @routine E0:B42B TitleSpriteInit
 * WHAT IT DOES: Makes the tables of the sprites and their groups, and the buffer.
 * HOW: Takes the three blocks of memory. Every sprite is free and hidden, gets its number and a quarter of
 * the kind given, and is drawn once so that its place in the buffer is empty. Then the sprites are shared
 * out in fours to the 32 groups, and each knows its group.
 * WAITS: no.
 * Entry: the kind in the high byte; in the low byte bit 0 for sprites that are taken one by one instead of
 * in groups, bit 1 to leave out the bits for size and the ninth bit of the column. Exit: nothing.
 */
void TitleSpriteInit(u16 a)
{
    u8 kind = HI(a), number;
    u16 sprite, group;
    int i;

    wr8(title_sprites_no_extra, a & 2);
    wr8(title_sprites_single, a & 1);
    wr8(title_sprite_kind_changed, 0);
    wr16(title_sprites, TitleMemoryTakeFilled(0x0000, SPRITES * RECORD_BYTES));
    wr16(title_sprite_buffer, TitleMemoryTakeFilled(0x0000, BUFFER_BYTES));
    wr16(title_sprite_groups, TitleMemoryTakeFilled(0x0000, GROUPS * RECORD_BYTES));

    sprite = rd16(title_sprites);
    for (number = 0; number < SPRITES; number++) {
        wr16(SPRITE_Y + sprite, HIDDEN_Y);
        wr16(SPRITE_X + sprite, 0);
        wr8(SPRITE_NUMBER + sprite, number);
        wr8(SPRITE_KIND + sprite, kind >> 2);
        wr8(SPRITE_USED + sprite, 0);
        (void)TitleSpriteDrawNow(sprite);
        sprite = (u16)(sprite + RECORD_BYTES);
    }

    group = rd16(title_sprite_groups);
    sprite = rd16(title_sprites);
    for (number = 0; number < GROUPS; number++) {
        for (i = 0; i < GROUP_SIZE; i++) {
            wr16(GROUP_SPRITES + 2 * i + group, sprite);
            wr16(SPRITE_GROUP + sprite, group);
            sprite = (u16)(sprite + RECORD_BYTES);
        }
        wr8(GROUP_FIRST_SPRITE + group, (u8)(number * GROUP_SIZE));
        wr8(GROUP_FIRST_WORD + group, (u8)(number * GROUP_SIZE * 2));
        wr8(SPRITE_KIND + group, kind);
        group = (u16)(group + RECORD_BYTES);
    }
}

/*
 * @routine E0:B51C TitleSpriteFreeAll
 * WHAT IT DOES: Gives back the memory of the sprites, the groups and the buffer.
 * HOW: The three blocks one after the other. Nothing in the program calls it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSpriteFreeAll(void)
{
    TitleMemoryGive(rd16(title_sprites));
    TitleMemoryGive(rd16(title_sprite_groups));
    TitleMemoryGive(rd16(title_sprite_buffer));
}

/* A sprite's four bytes in the buffer. */
static u16 entry_of(u16 sprite)
{
    u16 number = LO(rd16(SPRITE_NUMBER + sprite));

    return (u16)((u16)(number << 2) + rd16(title_sprite_buffer));
}

/* Whether a sprite shows on the screen. `last` is the value the original looked at last. */
static bool on_screen(u16 sprite, u16 *last)
{
    *last = LO(rd16(SPRITE_USED + sprite));
    if (*last == 0) {
        return false;
    }
    *last = (u16)(rd16(SPRITE_Y + sprite) + MARGIN);
    if (*last >= LINES + MARGIN) {
        return false;
    }
    *last = (u16)(rd16(SPRITE_X + sprite) + MARGIN);
    return *last < COLUMNS + MARGIN;
}

/*
 * @routine E0:B53D TitleSpriteDrawNow
 * WHAT IT DOES: Writes a sprite into the buffer, or hides it there.
 * HOW: A sprite that is free, or wholly off the screen, only gets line 240. Else the look is put together
 * from flips, kind, palette and the tile's bit 8, and the four bytes are written from the last to the first.
 * Unless title_sprites_no_extra forbids it, the size and the ninth bit of the column go to their two bits at the
 * buffer's end.
 * WAITS: no.
 * Entry: the sprite's record in bank 7F. Exit: A, of which only the high byte means anything, and the last
 * address used in the buffer (that of the two bits less $0200).
 */
struct r_a16_x16 TitleSpriteDrawNow(u16 sprite)
{
    u8 number = rd8(SPRITE_NUMBER + sprite);
    struct r_a16_x16 done;
    u8 look, extra, mask = 3, kept;
    int i;

    done.x = (u16)((u16)(number << 2) + rd16(title_sprite_buffer));
    if (!on_screen(sprite, &done.a)) {
        done.a = W(HI(done.a), HIDDEN_LINE);
        wr8(ENTRY_Y + done.x, HIDDEN_LINE);
        return done;
    }

    look = (u8)((rd8(SPRITE_KIND + sprite) & 3) << 4);
    look |= (u8)((rd8(SPRITE_PALETTE + sprite) & 7) << 1);
    look |= rd8(SPRITE_TILE_HIGH + sprite) & 1;
    look |= rd8(SPRITE_FLAGS + sprite) & 0xC0;
    wr8(ENTRY_LOOK + done.x, look);
    wr8(ENTRY_TILE + done.x, rd8(SPRITE_TILE + sprite));
    wr8(ENTRY_Y + done.x, rd8(SPRITE_Y + sprite));
    wr8(ENTRY_X + done.x, rd8(SPRITE_X + sprite));
    if (rd8(title_sprites_no_extra) != 0) {
        return done;
    }

    extra = rd8(SPRITE_FLAGS + sprite) & 2;
    extra |= rd8(SPRITE_X_HIGH + sprite) & 1;
    for (i = number & 3; i != 0; i--) {
        extra = (u8)(extra << 2);
        mask = (u8)(mask << 2);
    }
    done.x = (u16)((number >> 2 & 0x1F) + rd16(title_sprite_buffer));
    done.a = done.x;
    kept = rd8(EXTRA_BITS + done.x) & (u8)~mask;
    wr8(EXTRA_BITS + done.x, kept | extra);
    return done;
}

/* Finds a free record in a table: from its end back the first one of the kind asked for, else the first of
   any kind. The table is not there if its address is 0. */
static struct r_a16_x16 find_free(u16 table, u16 count, u16 a)
{
    struct r_a16_x16 found = { a, 0 };
    u8 kind = LO(a);
    u16 end = (u16)(table + count * RECORD_BYTES), left;

    if (table == 0) {
        return found;
    }
    found.x = end;
    for (left = count; left != 0; left--) {
        found.x = (u16)(found.x - RECORD_BYTES);
        found.a = found.x;
        if (rd8(SPRITE_USED + found.x) == 0 && rd8(SPRITE_KIND + found.x) == kind) {
            return found;
        }
    }
    found.x = end;
    for (left = count; left != 0; left--) {
        found.x = (u16)(found.x - RECORD_BYTES);
        found.a = found.x;
        if (rd8(SPRITE_USED + found.x) == 0) {
            return found;
        }
    }
    found.x = 0;
    return found;
}

/*
 * @routine E0:B612 TitleSpriteFindFree
 * WHAT IT DOES: Finds a free sprite.
 * HOW: Looks back from the last record for a free one that had the same kind before, and if there is none
 * for any free one.
 * WAITS: no.
 * Entry: the kind in the low byte. Exit: A, of which only the high byte means anything, and the sprite's
 * record in bank 7F, or 0 if all are in use or the tables have not been made.
 */
struct r_a16_x16 TitleSpriteFindFree(u16 a)
{
    return find_free(rd16(title_sprites), SPRITES, a);
}

/*
 * @routine E0:B671 TitleSpriteFindFreeGroup
 * WHAT IT DOES: Finds a free group of four sprites.
 * HOW: As TitleSpriteFindFree, in the table of the groups.
 * WAITS: no.
 * Entry: the kind in the low byte. Exit: A, of which only the high byte means anything, and the group's
 * record in bank 7F, or 0 if all are in use or the tables have not been made.
 */
struct r_a16_x16 TitleSpriteFindFreeGroup(u16 a)
{
    return find_free(rd16(title_sprite_groups), GROUPS, a);
}

/*
 * @routine E0:B6D0 TitleSpriteTake
 * WHAT IT DOES: Takes a sprite, or a group of four, and gives it a kind.
 * HOW: title_sprites_single says which of the two. For a group its four sprites are marked too. That path has a bug in
 * the original: at its end it pulls two bytes more than it pushed, so the registers come back mixed up and
 * it returns past its caller into whatever lies on the stack. The program always works with single sprites,
 * so it never goes there. The C reports the bad return as drop.
 * WAITS: no.
 * Entry: the kind in the low byte; X is not used. Exit: A, of which only the high byte means anything, and
 * the record's address in bank 7F, or 0 if none is free; drop is true after a group was taken.
 */
struct r_a16_x16_drop TitleSpriteTake(u16 a, u16 x)
{
    enum { MIXED_UP = 0x007F };     /* the data bank and a counter that is 0, pulled as X */
    u8 kind = LO(a);
    bool single = rd8(title_sprites_single) != 0;
    struct r_a16_x16 found = single ? TitleSpriteFindFree(a) : TitleSpriteFindFreeGroup(a);
    struct r_a16_x16_drop taken = { found.a, found.x, false };
    int i;

    (void)x;
    if (taken.x == 0) {
        return taken;
    }
    wr8(SPRITE_USED + taken.x, 1);
    wr8(SPRITE_KIND + taken.x, kind);
    if (single) {
        return taken;
    }
    for (i = 0; i < GROUP_SIZE; i++) {
        u16 sprite = rd16(GROUP_SPRITES + (u16)(taken.x + 2 * i));

        wr8(SPRITE_USED + sprite, 1);
        wr8(SPRITE_KIND + sprite, kind);
    }
    taken.x = MIXED_UP;
    taken.drop = true;
    return taken;
}

/*
 * @routine E0:B731 TitleSpriteHide
 * WHAT IT DOES: Takes a sprite off the screen without giving it back.
 * HOW: Moves it to line -16 and column 0, and its place in the buffer to line 240. Nothing in the program
 * calls it.
 * WAITS: no.
 * Entry: the sprite's record in bank 7F. Exit: nothing.
 */
void TitleSpriteHide(u16 sprite)
{
    u16 entry;

    wr16(SPRITE_Y + sprite, HIDDEN_Y);
    wr16(SPRITE_X + sprite, 0);
    entry = entry_of(sprite);
    wr8(ENTRY_Y + entry, HIDDEN_LINE);
}

/*
 * @routine E0:B75F TitleSpriteGiveOne
 * WHAT IT DOES: Gives back one sprite.
 * HOW: Hides it as TitleSpriteHide does, and marks it free.
 * WAITS: no.
 * Entry: the sprite's record in bank 7F. Exit: A, of which only the high byte means anything: that of its
 * address in the buffer.
 */
u16 TitleSpriteGiveOne(u16 sprite)
{
    u16 entry;

    wr16(SPRITE_Y + sprite, HIDDEN_Y);
    wr16(SPRITE_X + sprite, 0);
    wr16(SPRITE_USED + sprite, 0);
    entry = entry_of(sprite);
    wr8(ENTRY_Y + entry, HIDDEN_LINE);
    return W(HI(entry), HIDDEN_LINE);
}

/*
 * @routine E0:B786 TitleSpriteGive
 * WHAT IT DOES: Gives back what TitleSpriteTake has handed out: a sprite, or a group with its four.
 * HOW: title_sprites_single says which of the two.
 * WAITS: no.
 * Entry: the record's address in bank 7F. Exit: A, of which only the high byte means anything.
 */
u16 TitleSpriteGive(u16 taken)
{
    u16 a = 0;
    int i;

    if (rd8(title_sprites_single) != 0) {
        return TitleSpriteGiveOne(taken);
    }
    wr8(SPRITE_USED + taken, 0);
    for (i = 0; i < GROUP_SIZE; i++) {
        a = TitleSpriteGiveOne(rd16(GROUP_SPRITES + (u16)(taken + 2 * i)));
    }
    return a;
}

/*
 * @routine E0:B7B9 TitleSpriteDraw
 * WHAT IT DOES: Writes a sprite into the buffer.
 * HOW: TitleSpriteDrawNow does it; this is the door for the other parts of the program.
 * WAITS: no.
 * Entry: the sprite's record in bank 7F. Exit: as TitleSpriteDrawNow.
 */
struct r_a16_x16 TitleSpriteDraw(u16 sprite)
{
    return TitleSpriteDrawNow(sprite);
}

/*
 * @routine E0:B7CB TitleSpriteSetGroupKind
 * WHAT IT DOES: Gives a group another kind.
 * HOW: If it is not the one it has, the group gets it, its four sprites a quarter of it, and title_sprite_kind_changed is
 * set. Nothing in the program calls it.
 * WAITS: no.
 * Entry: the kind in the low byte, the group's record in bank 7F. Exit: nothing.
 */
void TitleSpriteSetGroupKind(u16 a, u16 group)
{
    u8 kind = LO(a);
    int i;

    if (rd8(SPRITE_KIND + group) == kind) {
        return;
    }
    wr8(SPRITE_KIND + group, kind);
    for (i = 0; i < GROUP_SIZE; i++) {
        u16 sprite = rd16(GROUP_SPRITES + (u16)(group + 2 * i));

        wr8(SPRITE_KIND + sprite, kind >> 2);
    }
    wr8(title_sprite_kind_changed, 1);
}

/*
 * @routine E0:B804 TitleSpriteSend
 * WHAT IT DOES: Has the buffer copied to the sprite memory in the next vertical blank. The interrupt calls it
 * every frame.
 * HOW: Takes a transfer record of kind 4, for no owner's count and without waiting for a free one, and queues
 * it. Before the buffer is made, or without a free record, nothing happens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleSpriteSend(void)
{
    u16 transfer;

    if (rd16(title_sprite_buffer) == 0) {
        return;
    }
    transfer = TitleTransferTake(W(NO_WAIT, TRANSFER_SPRITES));
    if (transfer == 0) {
        return;
    }
    wr8(TRANSFER_BANK + transfer, 0x7F);
    wr16(TRANSFER_FROM + transfer, rd16(title_sprite_buffer));
    wr16(TRANSFER_BYTES + transfer, BUFFER_BYTES);
    wr16(TRANSFER_TO + transfer, 0);
    (void)TitleTransferAsk(transfer);
}
