/* How many of the eight Mana Seeds have been sealed, now and in a saved file. */
#include "som.h"

/*
 * @routine C0:29FC StatusCountMana
 * WHAT IT DOES: Counts what the status screen shows as Mana power.
 * HOW: Of the eight places at $7E:CF90 it counts those that hold exactly 1.
 * WAITS: no.
 * Entry: nothing. Exit: the number, 0 to 8.
 */
u8 StatusCountMana(void)
{
    u8 count = 0;
    for (u16 i = 0; i != 8; i++) {
        if (rd8(mana_seeds + i) == 1) {
            count++;
        }
    }
    return count;
}

/*
 * @routine C0:2A14 SaveCountMana
 * WHAT IT DOES: The same count for a saved file, for its line on the file screen.
 * HOW: A file keeps the eight in four bytes, one in each half; a half that is
 * exactly 1 counts.
 * WAITS: no.
 * Entry: the file's offset in cartridge RAM. Exit: the number, 0 to 8.
 */
u8 SaveCountMana(u16 file)
{
    u8 count = 0;
    for (u8 n = 4; n != 0; n--) {
        u8 two = rd8(saved_mana_seeds + file);
        if ((two & 0x0F) == 0x01) {
            count++;
        }
        if ((two & 0xF0) == 0x10) {
            count++;
        }
        file++;
    }
    return count;
}
