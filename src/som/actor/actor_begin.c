/* Setting up the actors of this bank: at the start, for a map with big enemies, and one new actor. */
#include "som.h"

enum {
    FIRST_BIG_ENEMY = 0x57,     /* numbers in the map's list from here to $7F are big enemies */
    PAST_BIG_ENEMIES = 0x80,
    TABLE_STARTS_AT = 0x54,     /* the tables of setup scripts begin with this number */
    MAP_ENTRY_SIZE = 0x10,
    CLEAR_CHANNEL = 0x80        /* transfer channel 7 */
};

/* Where the entry of a big enemy stands in the two tables of setup scripts. */
static u16 script_entry(u16 enemy)
{
    return (u16)((u16)(enemy - TABLE_STARTS_AT) << 1);
}

/*
 * @routine C2:001B ActorResetAll
 * WHAT IT DOES: Puts this bank's variables in order when a map is started.
 * HOW: Sets the random numbers going, writes the two constants the bank keeps in work RAM, $0000 at $02C5 and
 * $FFFF at $02C7, and lets bank C0 clear the fighting variables.
 * WAITS: no.
 * Entry: seed, what the random numbers start from (its low byte). Exit: nothing.
 */
void ActorResetAll(u16 seed)
{
    ActorRandomStart(LO(seed));
    wr16(word_zero, 0x0000);
    wr16(word_ones, 0xFFFF);
    StatusDoorMapStart(seed);
}

/*
 * @routine C2:0040 ActorSetupBigEnemies
 * WHAT IT DOES: Sets up the big enemies of a map: pictures, colours and actors.
 * HOW: Runs the script that clears everything, clears the requests and the numbers of the turning layer,
 * marks the 16 rows of colours as free, then goes through the map's list, 16 bytes an entry with the
 * number of the enemy at $C80D and 0 at the end. Only numbers $57 to $7F count here. An entry names one of
 * the game's progress counters and a lowest and a highest value; if the counter lies between them the
 * script for the enemy is run. $0352 and $0351 are cleared by word stores that overlap. The clearing word
 * is read from the constant 0 at $02C5.
 * WAITS: as the setup script does.
 * Entry: x, a leftover handed on to the first script. Exit: the registers as the last step leaves them.
 */
struct r_a16_x16_y16 ActorSetupBigEnemies(u8 x)
{
    u16 index = ActorSetupRun(VER(0x61BA, 0x643A), x);
    u16 zero, entry;

    wr16(actor_layer_wanted, 0);
    wr16(picture_copy_wanted, 0);
    wr16(burst_copy_wanted, 0);
    wr16(spell_caster, 0);
    wr16(actor_messages_off, 0);
    wr16(turn_matrix_a, 0);
    wr16(turn_matrix_b, 0);
    wr16(turn_matrix_c, 0);
    wr16(turn_matrix_d, 0);
    wr16(turn_centre_x, 0);
    wr16(turn_centre_y, 0);
    wr16(setup_enemies_before, 0);
    wr16(big_enemy_brought_back, 0);

    entry = rd16(word_zero);
    zero = rd16(word_zero);
    do {
        wr16(colour_row_palettes + entry, zero);
        entry = (u16)(entry + 2);
    } while (entry != 0x0010);

    for (entry = rd16(word_zero);; entry = (u16)(entry + MAP_ENTRY_SIZE)) {
        u8 enemy, counter, lowest, highest;
        u16 number, script;

        wr16(setup_enemy_entry, entry);
        zero = rd16(word_zero);
        enemy = rd8(place_kind + entry);
        if (enemy == 0) {
            break;
        }
        if (enemy < FIRST_BIG_ENEMY || enemy >= PAST_BIG_ENEMIES) {
            continue;
        }
        wr8(setup_enemy_kind, enemy);
        index = W(HI(zero), rd8(place_flag + entry));
        counter = rd8(event_flags + index) & 0x0F;
        wr8(setup_progress, counter);
        lowest = rd8(place_flag_range + entry) >> 4;
        wr8(setup_progress_low, lowest);
        if (counter < lowest) {
            continue;
        }
        highest = rd8(place_flag_range + entry) & 0x0F;
        if (highest < counter) {
            continue;
        }
        number = W(HI(zero), rd8(setup_enemy_kind));
        wr16(setup_enemy, number);
        index = script_entry(number);
        script = rd16(big_enemy_setup_scripts + index);
        index = ActorSetupRun(script, LO(index));
        (void)inc16(setup_enemies_before);
    }
    return (struct r_a16_x16_y16){ W(HI(zero), 0), index, entry };
}

/*
 * @routine C2:019E ActorReloadBigEnemy
 * WHAT IT DOES: Brings back the pictures and colours of the big enemy set up last, after another screen was
 * shown.
 * HOW: Sets $0364 to $FFFF, runs the enemy's script from the second table and loads the rows of colours in
 * use once more. If the actor in record 7 or 8 is the one that only calls bank C0 ($3D34), it is taken out
 * of play. Last a routine of bank DB is called.
 * WAITS: as the setup script does.
 * Entry: nothing; $0FA2 is the enemy's number. Exit: nothing.
 */
void ActorReloadBigEnemy(void)
{
    u16 index, script;

    wr16(big_enemy_brought_back, rd16(word_ones));
    index = script_entry(rd16(setup_enemy));
    script = rd16(big_enemy_reload_scripts + index);
    (void)ActorSetupRun(script, LO(index));
    ActorReloadColours();
    if (rd16(fifth_actor_routine) == at_ActorHelperFarUpdate) {
        wr16(fifth_actor_in_use, 0);
    }
    if (rd16(sixth_actor_routine) == at_ActorHelperFarUpdate) {
        wr16(sixth_actor_in_use, 0);
    }
    SpriteStoreSendAgain();
}

/*
 * @routine C2:01E3 ActorReloadColours
 * WHAT IT DOES: Loads the colours of all rows in use again.
 * HOW: $033F holds the number of the palette in each of the 16 rows, 0 for a row that is free.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorReloadColours(void)
{
    u16 row = rd16(word_zero);

    do {
        u16 palette = rd16(colour_row_palettes + row) & 0x00FF;

        if (palette != 0) {
            (void)EffectColorsLoad(palette, row);
        }
        row++;
    } while (row != 0x0010);
}

/*
 * @routine C2:0396 ActorMarkGone
 * WHAT IT DOES: Marks the big enemies among characters 3 to 5 that have $40 at $60 of their record.
 * HOW: Looks at the three records from $E600 on; if the kind at $180 is a big enemy's, $57 to $7F, the
 * byte at $61 becomes 1.
 * WAITS: no.
 * Entry: nothing. Exit: leftovers: the last record's offset, of which only the high byte counts, and 6.
 */
struct r_a16_y8 ActorMarkGone(void)
{
    u16 number, record = 0;

    for (number = 3; number < 6; number++) {
        record = (u16)(number << 9);
        if (rd8(object_effect + record) == 0x40) {
            u8 kind = rd8(object_body_kind + record);

            if (kind >= FIRST_BIG_ENEMY && kind < PAST_BIG_ENEMIES) {
                wr8(object_missiles_fly + record, 0x01);
            }
        }
    }
    return (struct r_a16_y8){ record, LO(number) };
}

/*
 * @routine C2:0CEA ActorClearMemory
 * WHAT IT DOES: Clears the actors' records and the sprites: $E600 to $F7FF, $0800 to $0A1F, $0E60 to $105F.
 * HOW: Three transfers from one byte of ROM, a 0 inside a routine that follows, to the work RAM port. The
 * source address stays where it is, so only the target and the length are set again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorClearMemory(void)
{
    wr16(WMADDL, 0xE600);
    wr16(A1T7L, VER(0x0D52, 0x0D27));
    wr16(DAS7L, 0x1200);
    wr8(WMADDH, 0x00);
    wr8(DMAP7, 0x08);
    wr8(BBAD7, 0x80);
    wr8(A1B7, 0xC2);
    wr8(MDMAEN, CLEAR_CHANNEL);
    wr16(WMADDL, 0x0800);
    wr16(DAS7L, 0x0220);
    wr8(MDMAEN, CLEAR_CHANNEL);
    wr16(WMADDL, 0x0E60);
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, CLEAR_CHANNEL);
}

/*
 * @routine C2:0D53 ActorMake
 * WHAT IT DOES: Makes a new actor in the first free of the nine records.
 * HOW: $0E60 has a byte for each record, not zero while it is taken. The first three are for enemies: with
 * bit 5 of the flags' high byte set the search starts at the fourth. The record, $E600 on and $200 each, gets
 * the flags and the routine, and its counters and pointers are cleared. The two clears of $18 and $1A have
 * no index: they clear work RAM $0018 to $001B and not the record's list of palettes.
 * WAITS: no.
 * Entry: routine, the address of the actor's state routine; flags, for $98.
 * Exit: the new record and false, or 9 and true if there is no room.
 */
struct r_x16_c ActorMake(u16 routine, u16 flags)
{
    u16 number, record;

    wr16(actor_count_scratch, routine);
    wr16(picture_scratch_1, flags);
    number = (rd8(picture_scratch_1 + 1) & 0x20) != 0 ? 3 : 0;
    while (rd8(actor_taken + number) != 0) {
        number++;
        if (number == 9) {
            return (struct r_x16_c){ number, true };
        }
    }
    wr8(actor_taken + number, 0x01);
    record = (u16)((number << 9) + 0xE600);
    wr16(actor_look + record, rd16(picture_scratch_1));
    routine = rd16(actor_count_scratch);
    wr16(actor_hit_by + record, 0);
    wr16(actor_routine + record, routine);
    wr16(actor_state + record, 0);
    wr16(actor_frames + record, 0);
    wr16(actor_rested + record, 0);
    wr16(actor_move_routine + record, 0);
    wr16(actor_flags + record, 0);
    wr16(actor_burst_offset + record, 0);
    wr16(actor_tile_and_palette + record, 0);
    wr16(actor_picture_shift + record, 0);
    wr16(actor_palettes, 0);
    wr16(actor_palettes + 2, 0);
    return (struct r_x16_c){ record, false };
}
