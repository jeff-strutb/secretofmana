/* bosses.c: the tables the bosses pick their moves and attacks from, the pictures of the wall's eyes that have a picture beside them,
   and the places where the second arm of the boss from the ground lands by a mistake of the original. */
#include "convert.h"

#include <stdlib.h>

#define SCRIPT_BANK ((Place)0xC20000)           /* the entries lie here, whichever bank the table is in */

static const char *const script_tables[] = {
    "enemy_holder_turn_scripts", "holder_steps_turned", "holder_steps_same", "enemy_holder_far_scripts",
    "enemy_holder_far_scripts_2", "enemy_holder_near_scripts", "enemy_holder_near_scripts_2",

    "rider_moves", "rider_attacks_a", "rider_attacks_b", "rider_attacks_c", "rider_attacks_d",
    "pouncer_moves", "pouncer_attacks", "pouncer_first_attacks", "pouncer_hit_scripts",
    "faller_near_moves", "faller_far_moves", "faller_usual_attacks", "faller_seldom_attacks", "faller_second_attacks",
    "faller_form2_usual_attacks", "faller_form2_seldom_attacks", "faller_form2_second_attacks",
    "catcher_near_moves", "catcher_middle_moves", "catcher_far_moves", "catcher_catch_scripts", "catcher_hurt_scripts",
    "orbit_attacks_first", "orbit_attacks_second", "orbit_attacks_third", "orbit_special_attacks", "orbit_near_attacks",
    "hover_near_moves", "hover_attacks_first", "hover_attacks_second", "hover_attacks_third", "hover_front_attacks",

    "thrower_moves", "thrower_near_attacks", "thrower_far_attacks", "thrower_middle_attacks",
    "two_part_moves", "two_part_attacks_first", "two_part_attacks_second", "two_part_attacks_third",
    "two_part_angry_first", "two_part_angry_second", "two_part_angry_third",
    "skimmer_moves_near", "skimmer_moves_far", "skimmer_mode_scripts",
    "skimmer_attacks_0", "skimmer_attacks_1", "skimmer_attacks_2", "skimmer_attacks_3", "skimmer_attacks_4",
    "leaper_moves", "leaper_home_moves", "leaper_outer_moves",
    "leaper_attacks", "leaper_attacks_well", "leaper_attacks_second",
    "grabber_moves", "grabber_attacks_near", "grabber_attacks_first", "grabber_attacks_other",
    "phantom_moves_near", "phantom_moves_far", "phantom_spare_moves", "phantom_spare_moves_turned",
    "phantom_attacks", "phantom_attacks_turned",
    "marksman_attacks_first", "marksman_right_second", "marksman_left_second",
    "marksman_off_right_second", "marksman_off_left_second",
    "marksman_right_third", "marksman_left_third", "marksman_off_right_third", "marksman_off_left_third",
};
/* A 0 in these means that the boss has no script for the direction (EnemyPhantomChooseMove). */
static const char *const tables_with_gaps[] = { "phantom_other_moves", "phantom_other_moves_turned" };

/* In a map of 128 squares of 16 dots, or so near that it can be seen or reach there. */
static bool on_a_map(int place) { return place >= -256 && place < 2048 + 256; }

/* The boss reads the second arm's place at 8 times a wrong variant behind the first variant's place for that arm: the
   upper eight buttons of the first player, 32 KB further on when the second player holds R. All but two entries are
   not places. What matters of those that lie outside every map is only whether they are above it, as the arm then turns
   round by chance; they become one of two places far off. */
static void wrong_arm_places(const Source *rom, Part *table)
{
    const Place first = VER(0xC24643, 0xC24666) + 4;

    for (int shoulder_button = 0; shoulder_button <= 0x8000; shoulder_button += 0x8000) {
        for (int buttons = 0; buttons < 256; buttons++) {
            int x = s16_at(rom, first + shoulder_button + buttons * 8), y = s16_at(rom, first + shoulder_button + buttons * 8 + 2);
            Bytes place = { 0 };

            if (!on_a_map(x) || !on_a_map(y)) {
                bool above = y < 0 && -y / 2 >= abs(x);

                x = above ? 0 : -0x4000;
                y = above ? -0x4000 : 0;
            }
            put16(&place, (unsigned)x);
            put16(&place, (unsigned)y);
            table_add(table, place.data, place.count);
        }
    }
}

void walk_bosses(const Source *rom)
{
    /* The original compares the lower 16 bits of a picture's address alone. The banks are those the eyes' animations read these
       pictures from: 0x118, 0x11A and 0x12E for the first two, 0 for the third, the eye that is not there. */
    static const Place banks_us[] = { 0xC70000, 0xC70000, 0xCA0000 }, banks_jp[] = { 0xCA0000, 0xCA0000, 0xCA0000 };
    static const char *const eyes[] = { "enemy_wall_left_pictures", "enemy_wall_right_pictures" };

    for (int i = 0; i < COUNT(script_tables); i++)
        link_table(script_tables[i], SCRIPT_BANK, "ENEMY_SCRIPTS", NO_GAPS);
    for (int i = 0; i < COUNT(tables_with_gaps); i++)
        link_table(tables_with_gaps[i], SCRIPT_BANK, "ENEMY_SCRIPTS", GAPS);
    for (int n = 0; n < COUNT(eyes); n++) {
        Part *table = out_table(eyes[n], 0);

        if (table_count(table) != COUNT(banks_us))
            stop("%s: %d pictures, not %d", eyes[n], table_count(table), COUNT(banks_us));
        for (int i = 0; i < table_count(table); i++) {
            Place at = table_at(table, i);

            link_to(table, at, near_to(VER(banks_us, banks_jp)[i], u16_at(rom, at)), "ACTOR_PICTURES", 2);
        }
    }
    wrong_arm_places(rom, out_table("rooted_wrong_arm_places", 2));
}
