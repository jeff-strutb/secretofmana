/* rom.h: the ROM's tables and data.
   Written by tools/som/gen.py; do not edit. */
#ifndef SOM_ROM_H
#define SOM_ROM_H
#define rules_data_bank                  0xC00000u  /* u8[4]: start of the bank with the fixed texts of messages, the things a character brings along and the order of the ring's motions, to which a 16-bit address in it is added */
#define flight_strip_vram                0xC01102u  /* u16[8]: flight: where each strip of the window goes in video memory */
#define flight_clear_vram                0xC01112u  /* u16[4]: flight: the same when only the inside is cleared */
#define text_sprite_vram                 VER(0xC01A36u, 0xC01D78u)  /* u16[4]: where the four blocks of a sprite text's line go in the video RAM */
#define text_sprite_bytes                VER(0xC01A3Eu, 0xC01D80u)  /* u16[4]: size of the four blocks of a sprite text's line, for one row of tiles */
#define kana_column_tiles                VER(0xC01BC9u, 0xC01F0Bu)  /* u8[17]: for each column of characters in a Japanese line the column of tiles it starts in, as four characters take seven */
#define menu_sound_orders                VER(0xC02A34u, 0xC02DD0u)  /* u8[36]: orders for the menu's nine sounds, four bytes each */
#define cursor_sprites                   VER(0xC02A58u, 0xC02DF4u)  /* u8[8]: offset in the sprite list and number of sprites of the action grid's four cursors */
#define menu_first_screens               VER(0xC02A60u, 0xC02DFCu)  /* u8[8]: the screen each way into the menus opens first */
#define help_text_pointers               VER(0xC033B5u, 0xC77808u)  /* u24[9]: the menu's help texts; the Japanese version has 16-bit pointers into bank C7 */
#define ailment_name_pointers            VER(0xC033D0u, 0xC7781Au)  /* u16[16]: names of the ailments in bank C7, highest bit first */
#define name_letters_packed              VER(0xC034F9u, 0xC77943u)  /* u8[219]: the Japanese table of letters for names, packed: runs of letters with a page byte and single letters, up to $F3 */
#define chest_trap_table                 VER(0xC0430Du, 0xC04271u)  /* u8[8]: what a chest does when opened, worse and worse */
#define skill_points_needed              VER(0xC043ACu, 0xC04310u)  /* u8[11]: points a weapon skill takes at each level, all 99 */
#define action_grid_abilities            VER(0xC0473Fu, 0xC046A3u)  /* u8[16]: for each square of the action grid, two bits each for strength, agility and constitution: 1 or 2 more, 3 one less */
#define weapon_bonus_values              VER(0xC04B79u, 0xC04ADDu)  /* s8[4]: what a weapon can add to an ability: 0, 1, 5, -5 */
#define hero_brings_table                VER(0xC04E2Bu, 0xC04D8Fu)  /* u16[3]: for each character the address of the four things he joins with: three pieces of armour and a weapon */
#define riot_gas_ailments                VER(0xC0547Fu, 0xC05626u)  /* u16[3]: the three ailments the riot gas of a chest can give, one of them by chance */
#define new_game_money                   VER(0xC057B3u, 0xC0595Au)  /* u16: the party's money in a new game, low word */
#define new_game_extra_force             VER(0xC057B5u, 0xC0595Cu)  /* u8[2]: hero_extra_force in a new game, and the byte behind it */
#define new_game_fighting_ways           VER(0xC057B7u, 0xC0595Eu)  /* u8[3]: member_fighting_ways in a new game */
#define new_game_grid_squares            VER(0xC057BAu, 0xC05961u)  /* u8[3]: for each character the square of the action grid he is set to in a new game */
#define trap_texts                       VER(0xC05DEBu, 0xC05FB1u)  /* u16[8]: addresses of the names of the chests' traps */
#define weapon_kind_texts                VER(0xC05DFBu, 0xC05FC1u)  /* u16[8]: addresses of the names of the kinds of weapon */
#define enemy_attack_texts               VER(0xC05E0Bu, 0xC05FD1u)  /* u16[31]: addresses of the names of the enemies' special attacks */
#define strength_texts                   VER(0xC05E49u, 0xC0600Fu)  /* u16[8]: addresses of the texts for attack, hit, evade and defense going up or down */
#define random_effect_texts              VER(0xC05E59u, 0xC0601Fu)  /* u16[9]: addresses of the texts for the outcomes of the spell with a random effect */
#define icon_list_address                0xC0640Cu  /* u16: address of the list of icons that are to be loaded */
#define ring_other_bits                  0xC06B46u  /* u8[6]: which character is tried next when the ring is for another one */
#define flight_interrupt_jumps           0xC0835Eu  /* u8[8]: far jumps to the flight's two interrupt routines */
#define unpacker_blank_source            0xC08400u  /* u8: address in the two loads of world_unpacker_source; the copy in work RAM gets others, so nothing is read here */
#define flight_window_channel            0xC08AF8u  /* u8[8]: registers of the channel that shapes the shadow's window */
#define angle_of_ratio                   0xC0907Au  /* u8[17]: angle for a ratio of 0 to 16 sixteenths, $80 an eighth of the circle */
#define shadow_channel                   0xC09594u  /* u8[8]: transfer channel 7 for the shadow's window */
#define shadow_half_widths               0xC096E2u  /* u8[64]: half widths of the shadow, 16 lines for each of 4 shapes */
#define shadow_lines                     0xC09722u  /* u8[24]: line of the screen the shadow lies on, by the height */
#define world_unpacker_source            0xC09A60u  /* u8[64]: the loop that unpacks a row of the world, 49 bytes, and what follows it, copied to world_unpacker */
#define creature_last_part_frames        0xC09C1Bu  /* u8[16]: which of its three pictures the creature's last part shows, by its swing */
#define creature_part_heights            0xC09CD9u  /* s8[16]: how far a part moves up and down with its swing */
#define creature_first_swings            0xC09CE9u  /* u8[6]: swings of the parts at the start of a flight */
#define creature_part_goals              0xC09DC5u  /* u8[36]: places of the 6 parts: straight on and two turns, along the flight and from above */
#define creature_last_frames_above       0xC0A062u  /* u8[16]: the same as creature_last_part_frames, seen from above */
#define creature_part_shifts             0xC0A072u  /* s8[16]: how far a part moves across with its swing, seen from above */
#define creature_first_part_views        0xC0A082u  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's first part */
#define creature_second_part_views       0xC0A08Au  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the list of the two pictures of the creature's second part */
#define creature_third_part_views        0xC0A092u  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the list of the two pictures of the creature's third part */
#define creature_fourth_part_views       0xC0A09Au  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's fourth part */
#define creature_fifth_part_views        0xC0A0A2u  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's fifth part */
#define creature_last_part_views         0xC0A0AAu  /* u16[4]: for straight on, the two turns and from the front the address in bank 0 of the list of the three pictures of the creature's last part */
#define creature_first_part_above        0xC0A2BEu  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's first part */
#define creature_second_part_above       0xC0A2C6u  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the list of the two pictures of the creature's second part */
#define creature_third_part_above        0xC0A2CEu  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the list of the two pictures of the creature's third part */
#define creature_fourth_part_above       0xC0A2D6u  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's fourth part */
#define creature_fifth_part_above        0xC0A2DEu  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the picture of the creature's fifth part */
#define creature_last_part_above         0xC0A2E6u  /* u16[4]: seen from above: for straight on, the two turns and from the front the address in bank 0 of the list of the three pictures of the creature's last part */
#define globe_blank_jump                 0xC0A646u  /* u8[4]: jump to the globe's vertical blank handler */
#define globe_curve                      0xC0A798u  /* u8[64]: how far round the world, in fields, a dot lies that is so many 64ths of the radius from the middle */
#define globe_line_channel               0xC0A92Au  /* u8[8]: set up of the channel for the fixed colour by the line */
#define globe_line_lights                0xC0A932u  /* u8[13]: list of lines for the fixed colour */
#define globe_line_shades                0xC0A93Fu  /* u8[34]: values of the fixed colour */
#define globe_line_sizes                 0xC0A961u  /* u16[64]: a size for each line, eighths */
#define globe_row_angles                 0xC0AB73u  /* u8[64]: angle north or south of each row from the middle outwards */
#define flat_map_blank_jump              0xC0AC22u  /* u8[4]: jump to the flat map's vertical blank handler */
#define map_interrupt_jumps              0xC0BC93u  /* u8[8]: the two far jumps to the map's interrupt routines */
#define quarter_sine                     0xC0FD22u  /* u16[257]: sine of a quarter turn in 256 steps, 256 for 1 */
#define reset_vector                     0xC0FFFCu  /* u16: where the game starts when it is switched on */
#define unpack_masks                     0xC14C00u  /* u8[6]: for each way of packing, the bits of a code that belong to the distance */
#define slope_angles                     0xC19006u  /* u8[17]: angle of a slope given in sixteenths, 256 steps a circle */
#define flight_creature_dma              0xC1F8DEu  /* u8[7]: values for the registers of the DMA channel that loads the creature */
#define flight_horizon_strips            0xC1F9F2u  /* u8[30]: six strips of the horizon's maps, five bytes each: high byte of the map words, place, count */
#define compass_marks                    0xC1FEE2u  /* u16[8]: for the eight marks of the compass, the address of its list: place on the circle, then tiles */
#define compass_mark_lists               0xC1FEF2u  /* u16[36]: the lists of compass_marks */
#define hover_pictures_bank              0xC20000u  /* u8[4]: start of bank C2, which the addresses in flight_hover_pictures count from; a piece there has a shift down, a shift across and a tile word */
#define big_enemy_setup_scripts          0xC200EEu  /* u16[44]: address in bank C1 of the setup script of each big enemy, from number $54 */
#define big_enemy_reload_scripts         0xC20146u  /* u16[44]: address in bank C1 of the script that brings back each big enemy, from number $54 */
#define bit_of_number                    0xC205F0u  /* u8[8]: 1, 2, 4 and so on up to $80 */
#define sprite_sizes                     VER(0xC21EE9u, 0xC21EBEu)  /* u8[2]: dots a sprite is wide, by its size bit */
#define sprite_high_keep                 VER(0xC221B3u, 0xC22188u)  /* u8[4]: masks that clear one sprite's two bits in a byte of the high table */
#define random_first_bytes               VER(0xC2308Bu, 0xC23068u)  /* u8[55]: the 55 bytes the random numbers start from */
#define shadow_animations                VER(0xC23172u, 0xC2314Fu)  /* u16[8]: animation for each size of shadow */
#define dot_bits                         VER(0xC23C70u, 0xC23C4Du)  /* u8[8]: the bit of each of the 8 dots of a tile's row */
#define rooted_arm_places                VER(0xC24643u, 0xC24666u)  /* u16[8]: places of the rooted boss's two arms for each variant: across, down */
#define rooted_spells                    VER(0xC2485Fu, 0xC24882u)  /* u16[3]: the three spells of the rooted boss */
#define rooted_places                    VER(0xC249F3u, 0xC24A16u)  /* u16[56]: places where the rooted boss comes up, 16 for each variant: across, down */
#define arm_puff_pictures                VER(0xC24DABu, 0xC24DCFu)  /* u16[7]: picture of a beaten arm's pieces in each of seven frames, with attributes */
#define faller_chase_speeds              VER(0xC256A3u, 0xC256BEu)  /* u16[16]: speed for each of 8 directions, across and down */
#define arms_body_looks                  VER(0xC2580Du, 0xC25825u)  /* u16[8]: for each of 8 directions: low digit added to the animation, high byte the turning bits */
#define arm_order_routines               VER(0xC259E9u, 0xC25A01u)  /* u16[7]: routine of a chain arm for each order from 1 to 6; the first entry belongs to the jump table before it and is not used for an order */
#define arm_rest_places                  VER(0xC25A39u, 0xC25A51u)  /* u16[4]: where the tip of each arm rests, across and down from its shoulder, in 256ths of a dot */
#define arm_tip_tiles                    VER(0xC25DDFu, 0xC25DF7u)  /* u16[8]: tile word of the arm's tip for each of 8 directions */
#define leaper_side_pictures             VER(0xC26A8Au, 0xC26A9Au)  /* u8[4]: the boss's pictures the parts at its sides have an animation for */
#define leaper_side_animations           VER(0xC26A8Eu, 0xC26A9Eu)  /* u16[5]: animation for each of those pictures, and 0 for any other */
#define leaper_side_offsets              VER(0xC26B13u, 0xC26B23u)  /* s16[4]: place of the two parts beside the leaping boss, across and down */
#define phantom_colours_line_6           VER(0xC270A3u, 0xC270B3u)  /* u8[4]: colour set of palette line 6 in each step of the colour run */
#define phantom_colours_line_7           VER(0xC270A7u, 0xC270B7u)  /* u8[4]: colour set of palette line 7 in each step */
#define phantom_colours_line_13          VER(0xC270ABu, 0xC270BBu)  /* u8[4]: colour set of palette line 13 in each step */
#define phantom_colours_boss             VER(0xC270AFu, 0xC270BFu)  /* u8[4]: colour set of palette line 13 in the run that changes only this line */
#define enemy_holder_turn_scripts        VER(0xC276DBu, 0xC276E9u)  /* u16[4]: script for each direction the character may be in */
#define enemy_wall_eye_values            VER(0xC28136u, 0xC28137u)  /* u8[2]: for each form of the wall the number of the values its eyes fight with */
#define enemy_zoom_boss_natures          VER(0xC28575u, 0xC2856Au)  /* u16[4]: word for $192 of the record, for each of the four natures */
#define enemy_zoom_boss_steps            VER(0xC285CBu, 0xC285C0u)  /* s16[16]: step across and step down for each of eight directions */
#define enemy_zoom_boss_known_spells     VER(0xC286A5u, 0xC2869Au)  /* u8[10]: spells the second form casts back */
#define enemy_zoom_boss_other_spells     VER(0xC286AFu, 0xC286A4u)  /* u8[4]: spells the second form casts by itself */
#define enemy_zoom_boss_spells           VER(0xC286DDu, 0xC286D2u)  /* u8[7]: spells of the first form, one by chance */
#define enemy_zoom_boss_attacks          VER(0xC28746u, 0xC2873Bu)  /* u8[4]: number of the attack for each nature */
#define glow_palettes                    VER(0xC28AF6u, 0xC28AECu)  /* u8[6]: palette numbers the glow goes through */
#define hover_body_animations            VER(0xC28EB0u, 0xC28EA6u)  /* u16[28]: animation of the body's part for each frame number of the boss */
#define hover_shadow_animations          VER(0xC28EE8u, 0xC28EDEu)  /* u16[28]: animation of the part on the ground for each frame number of the boss */
#define bolt_animations                  VER(0xC29B60u, 0xC29B55u)  /* u16[16]: animation of a flying spell for each of 16 directions */
#define bolt_mirrors                     VER(0xC29B80u, 0xC29B75u)  /* u16[16]: mirror bits of a flying spell for each of 16 directions */
#define bolt_speeds                      VER(0xC29BA0u, 0xC29B95u)  /* u16[64]: speed of a flying spell for each of 16 directions: across part and whole, down part and whole */
#define ground_line_table_heads          0xC2AD52u  /* u8[40]: copied to work RAM: where the ground's four numbers for each line lie */
#define flight_channels                  0xC2AD7Au  /* u8[48]: eight bytes for each of the six channels that change the screen line by line in a flight */
#define world_mark_tiles                 0xC2AECCu  /* u8[40]: five tiles of the marks on the map of the world, a byte a row */
#define haze_table_start                 0xC2AF75u  /* u8[8]: head of the haze table */
#define flight_hover_pictures            0xC2B7A4u  /* u16[8]: addresses in bank C2 of the pictures of the hovering thing, far to near: a count, then its pieces */
#define flight_hover_blinks              0xC2B7B4u  /* u16[4]: addresses in bank C2 of the two pieces drawn over it while it is entered, taken in turn */
#define flight_hover_colours             0xC2B7BCu  /* u16[16]: colours of the hovering thing */
#define flight_hover_tiles               0xC2B8D6u  /* u8[512]: 16 tiles of the hovering thing */
#define spark_starts                     0xC2CE21u  /* u8[160]: first records of the twenty sparks */
#define pouncer_moves                    VER(0xC2DAD2u, 0xC2DAF6u)  /* u16[4]: move script for each direction of the character */
#define pouncer_attacks                  VER(0xC2DADAu, 0xC2DAFEu)  /* u16[2]: two attack scripts of the first mode */
#define pouncer_first_attacks            VER(0xC2DADEu, 0xC2DB02u)  /* u16[4]: four attack scripts for the second mode's first attack */
#define pouncer_hit_scripts              VER(0xC2DAE6u, 0xC2DB0Au)  /* u16[2]: script after a hit for each mode */
#define enemy_wall_left_pictures         VER(0xC2EFF4u, 0xC2F018u)  /* u16[3]: pictures of the left eye that have an animation beside them */
#define enemy_wall_left_animations       VER(0xC2EFFAu, 0xC2F01Eu)  /* u16[3]: animation for each of those pictures */
#define enemy_wall_right_pictures        VER(0xC2F000u, 0xC2F024u)  /* u16[3]: pictures of the right eye that have an animation beside them */
#define enemy_wall_right_animations      VER(0xC2F006u, 0xC2F02Au)  /* u16[3]: animation for each of those pictures */
#define sound_block_sources              0xC30008u  /* u16[6]: offsets in bank C3 of the six blocks loaded at the start, each with its length before it */
#define sound_block_targets              0xC30014u  /* u16[6]: where the six blocks go in the sound processor's memory */
#define sound_ready_orders               0xC306C8u  /* u8[64]: the orders behind $70 to $7F, four bytes each */
#define echo_settings                    0xC30708u  /* u8[64]: sixteen echoes: delay, volume, feedback, filter */
#define fixed_samples_length             0xC31AE2u  /* u16: length of the samples that are always loaded, which follow it */
#define effects_length                   0xC32137u  /* u16: length of the effects' data */
#define effects_data                     0xC32139u  /* u8[7168]: the effects, for $2C00 in the sound processor's memory */
#define song_sources                     0xC33D39u  /* u24[64]: address of each song, which begins with its length */
#define sample_sources                   0xC33DF9u  /* u24[33]: address of each sample, which begins with its length */
#define sample_loops                     0xC33E5Cu  /* u16[33]: where each sample loops, from its start */
#define sample_tunings                   0xC33E9Eu  /* u16[33]: tuning of each sample */
#define sample_envelopes                 0xC33EE0u  /* u16[33]: envelope of each sample, attack and decay, then sustain */
#define song_sample_lists                0xC33F22u  /* u16[1024]: sixteen samples for each song, by number from 1, 0 for none */
#define flight_ground_tiles              0xC60000u  /* u8[8192]: 256 tiles of the ground of a flight, 32 bytes each, two dots a byte; as the start of bank C6 also the base for reading the colours of a flight */
#define flammie_sines                    0xC646EAu  /* s16[72]: sine for every 5 degrees, $0100 is 1 */
#define field_colours                    0xC64780u  /* u8[192]: one colour byte for each kind of field of the world: three bits red, three green, two blue */
#define flammie_sky_tiles                0xC66700u  /* u8[768]: tiles of the sun and the clouds, 16 colors */
#define flammie_picture                  0xC66A00u  /* u8[512]: Flammie from the front, 16 Mode 7 tiles, two dots a byte, the low half first */
#define logo_tiles                       0xC67400u  /* u8[288]: tiles of the logo, 24 across and 12 down, $FF is empty */
#define logo_looks                       0xC67520u  /* u8[144]: half a byte for each tile of the logo: colours and turning over */
#define logo_colours                     0xC675B0u  /* u16[16]: colours of the logo; the first is not used */
#define flammie_colors                   0xC675D0u  /* u16[16]: colors of Flammie's picture; the first is the sky */
#define flammie_sky_sprite_colors        0xC675F0u  /* u16[8]: colors of the sun and the clouds */
#define landing_forbidden                0xC67600u  /* u8[384]: for each sixteenth of the world 24 bytes: a bit for each tile, set where no landing is possible */
#define world_maps                       0xC67780u  /* u8[768]: for each square of 256 dots of the world 3 bytes: map (9 bits), column (7 bits), row */
#define flight_places                    0xC67A80u  /* u16[256]: places across and down, in steps of 16 dots, for the numbers from $C00 of the start routine */
#define map_change_places                0xC67C80u  /* u16[256]: two words for each number from $D00: a place in steps of 16 dots, and a word for $0110 */
#define flight_tile_rows                 0xC67D80u  /* u8[128]: row of colours of each ground tile, half a byte each */
#define flight_colours                   0xC67E00u  /* u16[225]: 15 rows of 15 colours for a flight */
#define world_row_banks                  0xC67FC0u  /* u8[64]: a bit for each row of the world: 1 if it is in bank C7 */
#define world_row_starts                 0xC68000u  /* u16[512]: where each packed row of the world starts */
#define window_data_bank                 0xC70000u  /* u8[4]: start of the bank with the menus' lists, windows, fixed pictures and texts and the clouds of Flammie's coming, to which a 16-bit address in it is added */
#define save_list_vram                   VER(0xC75F87u, 0xC76030u)  /* u16[4]: where in video memory each slot's text goes */
#define save_side_text_vram              VER(0xC75F97u, 0xC76040u)  /* u16[4]: where each side text goes: place, money, save number, Mana power */
#define save_side_text_bytes             VER(0xC75F9Fu, 0xC76048u)  /* u16[4]: bytes sent for each side text */
#define menu_figure_place                VER(0xC75FE7u, 0xC76090u)  /* u8[22]: column and line of each figure on the menu screens, two bytes each */
#define action_grid_ways                 VER(0xC76D8Bu, 0xC76E20u)  /* u8[16]: for each square of the action grid, what goes into the low bits of the way to fight */
#define action_grid_numbers              VER(0xC76D9Bu, 0xC76E30u)  /* u8[16]: for each square of the action grid, the number stored with the character */
#define button_exchanges                 VER(0xC76FD5u, 0xC7706Au)  /* u8[12]: six pairs of buttons, one for each bit of a setup */
#define button_order_tiles               VER(0xC76FE1u, 0xC77076u)  /* u16[4]: first tile of each of the four orders' names */
#define button_settings                  VER(0xC76FE9u, 0xC7707Eu)  /* u8[24]: the setup bits for the 24 ways to give four buttons four orders */
#define window_open_place                VER(0xC77135u, 0xC771CAu)  /* u8[6]: row and column where each window's frame opens */
#define window_close_place               VER(0xC7713Bu, 0xC771D0u)  /* u8[6]: row and column of each window's frame as it closes */
#define window_text_place                VER(0xC77141u, 0xC771D6u)  /* u8[6]: row and column where each window's text begins */
#define window_size                      VER(0xC77147u, 0xC771DCu)  /* u8[6]: rows and columns inside each window */
#define window_text_size                 VER(0xC7714Du, 0xC771E2u)  /* u8[6]: lines of text, and characters in a line, for each of the three windows */
#define window_map_sizes                 VER(0xC77153u, 0xC771E8u)  /* u16[3]: how many bytes of the window's map are sent, for each of the three windows */
#define skin_background_palette          VER(0xC77159u, 0xC771EEu)  /* u8[8]: palette of each skin's background */
#define skin_frame_palette               VER(0xC77161u, 0xC771F6u)  /* u8[8]: palette of each skin's frame */
#define skin_frame_row                   VER(0xC77169u, 0xC771FEu)  /* u16[120]: tiles of the left half of the frame's top row, 15 words a skin */
#define skin_frame_side                  VER(0xC77259u, 0xC772EEu)  /* u16[32]: tiles of the frame's side, 4 words a skin */
#define letter_pairs                     VER(0xC77299u, 0xC7732Eu)  /* u16[61]: the two characters each pair code of the US text stands for */
#define name_letter_table                VER(0xC774B2u, 0xC77547u)  /* u8[54]: letter codes of the name screen, two bytes a letter: the code and a blank */
#define background_block                 VER(0xC777E5u, 0xC77724u)  /* u8[32]: tile map entries of the menu background's block of four by four */
#define save_empty_word                  VER(0xC77805u, 0xC77744u)  /* u8[5]: the word shown for an empty save slot */
#define money_word                       VER(0xC77B6Au, 0xC777C2u)  /* u8[3]: the word behind an amount of money, with its end byte */
#define weapon_kind_names                VER(0xC77BB7u, 0xC777F8u)  /* u16[8]: names of the eight kinds of weapon in bank C7 */
#define leftover_call_target             0xC7D000u  /* u8: where a call that never happens would go; there is data here, no code */
#define flammie_wide_clouds              0xC7FBA0u  /* u8[24]: eight wide clouds, three bytes each: column, line of the sky in 16 bits */
#define flammie_round_clouds             0xC7FBB8u  /* u8[24]: eight round clouds, three bytes each: column, line of the sky in 16 bits */
#define background_colors                0xC7FBE0u  /* u16[16]: colors of the menu's background */
#define layer_movements                  0xC80000u  /* u8[256]: four bytes each: how the layers of a map follow each other, the drift of the first and of the second, the waves; as the start of bank C8 also the base for lists of events, moving tiles and colours */
#define map_screen_settings              0xC80100u  /* u8[576]: nine bytes each: mosaic, main screen, sub screen, colour adding, three more, the backdrop colour */
#define band_rows                        0xC80340u  /* u8[64]: row of the band across the screen, then the window's edges for its lines */
#define map_picture_sets                 0xC80400u  /* u8[65]: for each set of turning pictures its first pair in map_picture_list; the next entry is its end */
#define map_picture_list                 0xC80441u  /* u8[118]: turning pictures of the sets: bits 6 and 7 the order of the frames, bits 0 to 5 the number of the picture */
#define moving_tile_sets                 0xC80600u  /* u16[65]: for each set of moving tiles the offset of its first word in the bank; the next entry is its end */
#define colour_motion_first_set          0xC80800u  /* u16: address in bank C8 of the first set of colours */
#define colour_motion_lists              0xC80802u  /* u8[121]: where each map's list of motions starts in colour_motion_orders; the next one's start is its end */
#define colour_motion_orders             0xC8087Bu  /* u8: motions of the maps: kind, speed and row in a byte, for kinds from 4 on a second byte with the number of the set */
#define object_colour_sets               0xC81000u  /* u16[3840]: 256 sets of 15 colours: one for each kind of object, from 231 on others for the heroes */
#define ring_sprite_colors               0xC81E6Au  /* u16[15]: colors of the ring menu's own sprites */
#define object_palette_sets              0xC82E00u  /* u8[512]: four palette numbers for each set of objects */
#define doors                            0xC83000u  /* u8[4096]: four bytes for each door between maps: map (9 bits), place across and down, way of arriving */
#define map_event_lists                  0xC84000u  /* u16[512]: for each map where its list of events starts in bank C8 */
#define map_piece_lists                  0xC85000u  /* u16[512]: address in C8 of each map's list of pieces, up to the next one's */
#define map_headers                      0xC87000u  /* u16[513]: for each map the address of its header in bank C8; the next entry is where its list of objects ends */
#define trap_gas_ailments                VER(0xC8E296u, 0xCA6FF5u)  /* u16[3]: ailments of which the gas trap of a chest gives one */
#define changed_enemy_shapes             VER(0xC8E5F3u, 0xCA7352u)  /* u8[8]: shapes of which an enemy changed by ailment bit 11 gets one */
#define event_starts_low                 0xC90000u  /* u16[1024]: where the events 0 to $3FF start in bank C9 */
#define event_starts_high                0xCA0000u  /* u16[1024]: where the events $400 to $7FF start in bank CA */
#define weapon_description_pointers      0xCA0A9Eu  /* u16[72]: descriptions of the weapons in bank CA */
#define spell_description_pointers       0xCA0B2Eu  /* u16[42]: descriptions of the spells in bank CA */
#define place_name_pointers              0xCA0B82u  /* u16[64]: where each place name starts in the bank; the last two are for the texts that the rope or the drum cannot be used here */
#define text_shown_count_misread         VER(0xCAA1D0u, 0xCA63D0u)  /* u8: never used: the clearing of text_shown_count looks like this in a listing that takes bank CA for the data bank */
#define enemy_color_lists                VER(0xCABE00u, 0xCA8000u)  /* u16[44]: address in bank C1 of the color sets each enemy from number $54 on needs */
#define tile_kinds                       0xCB0000u  /* u8[1024]: four bytes for each kind of map tile, how it can be walked on */
#define tile_kind_lists                  0xCB0400u  /* u8[15360]: for each set of map tiles two halves of 192: the kind of each tile */
#define tile_word_sets                   0xCB4000u  /* u24[64]: for each set of map tiles where the packed tile words lie, bank less $C0 */
#define staff_roll_colors                VER(0xCC0B5Bu, 0xC9FFDBu)  /* u8[6]: the staff roll's three colors, two white and a grey */
#define map_colour_sets                  0xCC8000u  /* u16[105]: colours of the maps, 7 rows of 15 for each set */
#define tile_kind_starts                 0xCCE270u  /* u8[12]: where the four kinds of tiles start in ROM, three bytes each */
#define tile_sets                        0xCCE27Eu  /* u16[65]: where the list of runs of each set of tiles starts in bank CC */
#define status_sprite_colours            VER(0xCCFD80u, 0xC14D80u)  /* u16[64]: colours of the sprites that only the status screen has, eight palettes of eight */
#define map_piece_bank_starts            0xCD0000u  /* u16[2]: first number of the pieces in banks CE and CF; the word behind them the same for CC */
#define map_piece_places                 0xCD0004u  /* u16[1024]: address of each packed piece in its bank */
#define object_kinds                     0xD00000u  /* u8[4096]: 16 bytes for each kind of object, copied into its record from $070 on */
#define kind_script                      0xD00009u  /* u16: offset of the actor's script, in the 16-byte records of the kinds */
#define kind_look_table                  0xD01000u  /* u8[12]: 12 bytes a kind of object: shape, two others, second shape, colours; the first row */
#define weapon_colours                   0xD01004u  /* u8: set of colours, in a weapon's 12-byte record */
#define enemy_level                      0xD01C00u  /* u8: first field of an enemy's record of 29 bytes: its level */
#define enemy_hit_points                 0xD01C01u  /* u16: enemy's record: hit points */
#define enemy_magic_points               0xD01C03u  /* u8: enemy's record: magic points */
#define enemy_strength                   0xD01C04u  /* u8: enemy's record: strength; its agility is in the byte behind it */
#define enemy_intelligence               0xD01C06u  /* u8: enemy's record: intelligence; its wisdom is in the byte behind it */
#define enemy_evade_percent              0xD01C08u  /* u8: enemy's record: evade percentage */
#define enemy_defence                    0xD01C09u  /* u16: enemy's record: defence against blows */
#define enemy_magic_evade_percent        0xD01C0Bu  /* u8: enemy's record: evade percentage against magic */
#define enemy_magic_defence              0xD01C0Cu  /* u16: enemy's record: defence against magic */
#define enemy_family                     0xD01C0Eu  /* u8: enemy's record: what kind of being it is; its own elements are in the byte behind it */
#define enemy_experience                 0xD01C10u  /* u16: enemy's record: experience it gives */
#define enemy_magic_forces               0xD01C12u  /* u8[2]: enemy's record: strength of its spells, first those by intelligence, then those by wisdom */
#define enemy_guarded_ailments           0xD01C14u  /* u16: enemy's record: ailments that cannot take hold */
#define enemy_weapons                    0xD01C17u  /* u8[2]: enemy's record: numbers of its first and its second weapon */
#define enemy_flags                      0xD01C19u  /* u8: enemy's record: bits 1 to 4 which kind of chest it leaves; bits 0, 6 and 7 are copied into actor_shields */
#define enemy_skill_levels               0xD01C1Au  /* u8: enemy's record: skill level with its weapon in the high half, with magic in the low half */
#define enemy_money                      0xD01C1Bu  /* u16: enemy's record: money it gives */
#define casting_looks                    0xD02A80u  /* u16[16]: for each of the eight spirits two words: rows of colours and number of the casting picture, then the address of its list of frames */
#define spell_cast_script                0xD02AA0u  /* u16: spell record of 64 bytes: address in bank D1 of the script of the casting picture */
#define spell_look_flight_kind           0xD02AA1u  /* u8: look of 8 bytes in a spell's record: how the spell flies to its target, 0 not at all */
#define spell_look_frames                0xD02AA2u  /* u16: look of 8 bytes in a spell's record: address of its list of pictures */
#define spell_look_flight_script         0xD02AA4u  /* u16: look of 8 bytes in a spell's record: address in bank D1 of the script of its shots */
#define spell_look_target_script         0xD02AA6u  /* u16: look of 8 bytes in a spell's record: address in bank D1 of the script on the target */
#define spell_targets                    0xD02AD8u  /* u8: spell record of 64 bytes: at whom it can go */
#define spell_power                      0xD02ADAu  /* u8: spell record: its strength in a character's hands */
#define spell_hit_percent                0xD02ADBu  /* u8: spell record: hit percentage */
#define spell_element                    0xD02ADCu  /* u8: spell record: its element, one bit */
#define spell_ailments                   0xD02ADDu  /* u16: spell record: ailments it gives */
#define spell_record_cost                0xD02ADFu  /* u8: magic points a spell takes, in the spells' 64-byte records */
#define drop_chest_chance                0xD03A50u  /* u8: first field of a drop record of 5 bytes: chance in 64 that the enemy leaves a chest; bit 6 always */
#define drop_lock_and_trap               0xD03A51u  /* u8: drop record of 5 bytes: difficulty of the lock in the high half, level at which a spell notices the trap in the low half */
#define drop_rule                        0xD03A52u  /* u8: drop record of 5 bytes: chance of the first thing in bits 3 to 5, kind in bits 6 and 7 */
#define drop_first                       0xD03A53u  /* u8: drop record: the first thing */
#define drop_second                      0xD03A54u  /* u8: drop record: the second thing */
#define armour_data                      0xD03ED0u  /* u8[630]: 10 bytes for each piece of armour */
#define item_points                      0xD04152u  /* u8: points an item gives back, in records of 16 bytes */
#define item_effect_colours              0xD04157u  /* u8: record of 16 bytes for each item: row of colours of its effect */
#define item_effect_picture              0xD04158u  /* u16: record of 16 bytes for each item: number of its effect's picture */
#define item_effect_frames               0xD0415Au  /* u16: record of 16 bytes for each item: address of its effect's list of pictures */
#define item_effect_script               0xD0415Cu  /* u16: record of 16 bytes for each item: address in bank D1 of its effect's script */
#define hero_level_table                 0xD04210u  /* u8[2376]: 8 bytes a level, 99 levels a character: hit points (2), magic points, strength, agility, constitution, intelligence, wisdom */
#define level_experience                 0xD04B58u  /* u24[99]: experience each level takes */
#define wall_target_orders               0xD04D7Eu  /* u16[16]: four orders to look at the three records of a side, 8 bytes each: offsets of the records */
#define common_scripts                   0xD04ED3u  /* u16[33]: offsets of the scripts that break in on any other; $FFFF for none */
#define actor_scripts                    0xD04F15u  /* u8: the orders of all actor scripts; script offsets count from here */
#define actor_script_byte_1              0xD04F16u  /* u8: the scripts of the actors, seen from one byte after the command */
#define actor_script_byte_2              0xD04F17u  /* u8: the same from two bytes after the command */
#define actor_script_byte_3              0xD04F18u  /* u8: the same from three bytes after the command */
#define effect_piece_lists               0xD0BAC0u  /* u8[31]: which list of picture pieces each effect uses */
#define picture_piece_lists              0xD0BADFu  /* u8[45]: lists of up to four piece numbers, $FF for none */
#define picture_pieces                   0xD0BB0Cu  /* u16[12]: address in bank DB of each packed piece of picture */
#define color_lists                      0xD0BB24u  /* u16[136]: address in bank C2 of each list of 16 colors */
#define enemy_descriptions               0xD0BC34u  /* u16: address in bank C2 of the description of each kind of great enemy */
#define packed_picture_bank              0xD0BC52u  /* u8: entry of 8 bytes for each packed picture: bank of the packed data */
#define packed_picture_to_bank           0xD0BC53u  /* u8: packed picture's entry: bank of work RAM it is unpacked to, 0 when it goes to video RAM */
#define packed_picture_from              0xD0BC54u  /* u16: packed picture's entry: address of the packed data */
#define packed_picture_to                0xD0BC56u  /* u16: packed picture's entry: address in work RAM or video RAM it is unpacked to */
#define packed_picture_size              0xD0BC58u  /* u16: packed picture's entry: its length when unpacked */
#define boss_weapon_elements             0xD0BDC1u  /* u16: first field of a boss's weapon, 7 bytes each: what it is made against, then its elements */
#define boss_weapon_hit                  0xD0BDC3u  /* u8: boss's weapon: hit percentage */
#define boss_weapon_attack               0xD0BDC4u  /* u8: boss's weapon: attack, to which the strength is added */
#define boss_weapon_ailments             0xD0BDC5u  /* u16: boss's weapon: ailments it can give */
#define boss_weapon_ailment_chance       0xD0BDC7u  /* u8: boss's weapon: chance in 100 of those ailments */
#define ring_grey_colors                 0xD0CBCCu  /* u16[5]: the five greys of an entry that cannot be chosen */
#define ring_frame_tiles                 0xD0CE53u  /* u8[10]: sprite tiles the pictures of frame and marks go to, less 256 */
#define shape_frame_lists                0xD0FFD0u  /* u16[24]: address in bank D1 of the frame list of each shape; people begin with the one of shape 16 */
#define hero_attack_columns              0xD10000u  /* u8[576]: column in hero_attacks for a row made of distance, charge, ailment and chance */
#define enemy_attack_columns             0xD10240u  /* u8[576]: the same for enemies, a column in enemy_attacks */
#define hero_attacks                     0xD10480u  /* u8[320]: animations of attacks, 40 for each shape */
#define enemy_attacks                    0xD105C0u  /* u8[32]: animations of attacks, 32 for each kind of enemy */
#define shadow_tiles                     0xD1F5B0u  /* u8[80]: upper halves of the shadows, ten tiles of eight bytes */
#define effect_colours                   0xD1F600u  /* u16[5]: rows of five colours for held things, numbers and spells; the first row */
#define font_data_bank                   0xD20000u  /* u8: start of the bank with the font, to which the address of a Japanese character's dots is added */
#define recharge_colours                 0xD27E00u  /* u16[24]: twelve pairs of colours of the recharge figures: while it recharges, then for each level of the charge; the eleventh pair for when the charge is at its end */
#define status_frame_tiles               0xD27E30u  /* u16[30]: tiles of a hero's frame in the status line, three lines of ten */
#define status_shapes                    0xD27E70u  /* u8[128]: eight tiles with a shape that gets wider */
#define ring_icon_pictures               0xD28400u  /* u8[96]: the icons: four tiles of three planes each, 24 bytes a tile */
#define status_icon_tiles                0xD2C600u  /* u16[24]: four tile words for each icon of the status line */
#define ring_icon_colors                 0xD2C900u  /* u16[5]: colors of the icons, five each */
#define skin_frame_tiles                 0xD2D080u  /* u8[1024]: eight frame tiles of 16 bytes for each skin */
#define window_background_tiles          0xD2D480u  /* u8[1024]: tiles of the eight window backgrounds, 128 bytes each */
#define window_frame_tiles               0xD2D880u  /* u8[448]: 28 tiles of the window frame, 16 bytes each */
#define small_cursor_tiles               0xD2DA30u  /* u16[16]: two tiles for sprites, two bit planes */
#define window_palettes                  0xD2DB80u  /* u8[48]: palettes of three colours for frames and backgrounds */
#define menu_colors                      0xD2DBC0u  /* u16[30]: ten palettes of three colors for the menu */
#define font_letters                     0xD2DC00u  /* u8[996]: the font, 12 bytes for each character from $80 to $D2; in the Japanese version more of them, 18 bytes each in pages of 128 */
#define held_picture_tiles               0xD40000u  /* u8: start of the tiles of held pictures and effects, three planes and 24 bytes each, which lie up to shape_held_table; the start of bank D4 is also the base for the shapes of shots at its end */
#define shape_held_table                 0xD4C000u  /* u16[2]: 4 bytes a shape: place of its colours or tiles, and its list of held pictures; the first row */
#define ring_data_bank                   VER(0xD80000u, 0xCA0000u)  /* u8[6]: start of the bank with the rings' icons and angles and the shops' lists and prices, to which a 16-bit address in it is added */
#define ring_tables_bank                 0xD80000u  /* u8: the start of bank D8, where the Japanese version too has the icons of the spells and the angles of the ring, to which a 16-bit address in it is added */
#define shop_lists_pointer               VER(0xD8FB80u, 0xCA7E00u)  /* u16: address in this bank of the shops' lists */
#define forge_prices_pointer             VER(0xD8FB82u, 0xCA7E02u)  /* u16: address in this bank of the smith's prices */
#define shop_kind_code                   VER(0xD8FB84u, 0xCA7E04u)  /* u16: record of 6 bytes for each kind of thing, items first: the first of the shops' codes for it */
#define shop_kind_number                 VER(0xD8FB86u, 0xCA7E06u)  /* u16: record of a kind of thing: the number its first thing has in the pack */
#define shop_kind_prices                 VER(0xD8FB88u, 0xCA7E08u)  /* u16: record of a kind of thing: address of its prices in this bank */
#define ring_icon_tables                 0xD8FD60u  /* u16[7]: for each ring where its icons are, counted from here */
#define spell_icon_tables                0xD8FD70u  /* u16[7]: for each element where the icons of its six spells are */
#define thing_icons                      0xD8FD7Eu  /* u16: icons of the things shops sell, by number less one */
#define ring_bin_picture                 0xD8FF16u  /* u16: picture of the bin on the armour rings */
#define ring_angle_lists                 0xD8FF18u  /* u16[12]: for each number of entries, the address of their angles */
#define sine_table                       0xD97DE0u  /* u8[246]: sine of the first quarter turn in 1/256, 256 steps to the quarter; the last ten are one */
#define barred_side_keep                 0xD97EE0u  /* u8[5]: which bits of the last barred side stay when a new one is noted, by half the new side's bit */
#define wall_half_sizes                  0xD97EE5u  /* u8[36]: half width and half height with which an actor meets walls, for each size number */
#define actor_half_sizes                 0xD97F09u  /* u8[24]: half width and half height of an actor's body, for each size number */
#define sprite_x_bits                    VER(0xD97F2Du, 0xC2218Cu)  /* u8[4]: the ninth x bit of each of the four sprites in a byte of the high table */
#define sprite_size_bits                 VER(0xD97F31u, 0xC22190u)  /* u8[4]: the size bit of each of the four sprites in a byte of the high table */
#define tile_slot_tiles                  VER(0xD97F35u, 0xD97F2Du)  /* u16[77]: number of the first tile of each slot of the shared store */
#define ring_refusal_ailments            0xD9FD12u  /* u16[13]: every other word: for each ring the ailments that forbid it; between them the routines' addresses */
#define setting_refusal_ailments         0xD9FE12u  /* u16[7]: for each entry of the settings ring the ailments that forbid it */
#define element_glow_colors              VER(0xD9FEF4u, 0xD9FEACu)  /* u16[10]: the ten colors of the glow: dark to white and back */
#define place_digit_pictures             VER(0xD9FF08u, 0xD9FEC0u)  /* u8[128]: the hexadecimal digits for the place on the map, eight rows each */
#define animation_scripts                0xDBF9A8u  /* u16[380]: address in bank C1 of the script of each animation */
#define thrower_moves                    0xDCE000u  /* u16[8]: script of the throwing enemy's move for each of 8 directions */
#define thrower_near_attacks             0xDCE010u  /* u16[8]: script of the throwing enemy's attack near by for each of 8 directions */
#define thrower_far_attacks              0xDCE020u  /* u16[2]: attack scripts of the second form far away */
#define thrower_middle_attacks           0xDCE024u  /* u16[2]: attack scripts of the second form at middle distance */
#define thrown_first_speeds              0xDCE028u  /* u16[16]: first speed of the missile for each of 8 directions, across and down */
#define two_part_moves                   0xDCE068u  /* u16[8]: move scripts by 4 directions, calm and then angry */
#define two_part_attacks_first           0xDCE078u  /* u16[4]: calm attack scripts by direction, first list */
#define two_part_attacks_second          0xDCE080u  /* u16[4]: calm attack scripts by direction, second list */
#define two_part_attacks_third           0xDCE088u  /* u16[4]: calm attack scripts by direction, third list */
#define two_part_angry_first             0xDCE090u  /* u16[4]: angry attack scripts by direction, first list */
#define two_part_angry_second            0xDCE098u  /* u16[4]: angry attack scripts by direction, second list */
#define two_part_angry_third             0xDCE0A0u  /* u16[4]: angry attack scripts by direction, third list */
#define second_part_animations           0xDCE0A8u  /* u8[40]: animation of the second part for each step, first form; $FF hides it */
#define second_part_animations_other     0xDCE0D0u  /* u8[51]: the same for the other form */
#define second_part_mirrors              0xDCE103u  /* u8: bits $C0: how the second part is mirrored in each step */
#define rider_moves                      0xDCE136u  /* u16[8]: move script by mode and direction */
#define rider_attacks_a                  0xDCE146u  /* u16[4]: attack scripts of the first mode by direction */
#define rider_attacks_b                  0xDCE14Eu  /* u16[4]: more attack scripts of the first mode by direction */
#define rider_attacks_c                  0xDCE156u  /* u16[4]: attack scripts of the second mode by direction */
#define rider_attacks_d                  0xDCE15Eu  /* u16[4]: more attack scripts of the second mode by direction */
#define recolour_moves_near              0xDCE166u  /* u16[4]: move script for a near character by direction */
#define recolour_moves_near_rare         0xDCE16Eu  /* u16[4]: the same, one time in three */
#define recolour_moves_far               0xDCE176u  /* u16[4]: move script for a far character by direction */
#define recolour_mode_scripts            0xDCE17Eu  /* u16[2]: script of the change to the second mode for each variant */
#define recolour_attacks_close           0xDCE182u  /* u16[4]: two attack scripts for each variant right at a character */
#define recolour_attacks_near_a          0xDCE18Au  /* u16[16]: attack scripts by variant, mode and direction */
#define recolour_attacks_near_b          0xDCE1AAu  /* u16[16]: more attack scripts by variant, mode and direction */
#define recolour_attacks_in_line         0xDCE1CAu  /* u16[16]: attack scripts for a character in line, 0 for none */
#define side_part_animations_first       0xDCE1EAu  /* u16[25]: animation of the first side part for each picture of its boss */
#define side_part_animations_second      0xDCE21Cu  /* u16[25]: animation of the second side part for each picture of its boss */
#define faller_near_moves                0xDCE24Eu  /* u16[4]: script of the move for each direction of a near character */
#define faller_far_moves                 0xDCE256u  /* u16[4]: script of the move for each direction of a character farther off */
#define faller_usual_attacks             0xDCE25Eu  /* u16[2]: attack scripts of the first form */
#define faller_seldom_attacks            0xDCE262u  /* u16[2]: attack scripts of the first form, one time in four */
#define faller_second_attacks            0xDCE266u  /* u16[3]: attack scripts of the first form while field $7E is set */
#define faller_form2_usual_attacks       0xDCE26Cu  /* u16[2]: attack scripts of the second form */
#define faller_form2_seldom_attacks      0xDCE270u  /* u16[2]: attack scripts of the second form, one time in four */
#define faller_form2_second_attacks      0xDCE274u  /* u16[3]: attack scripts of the second form while field $7E is set */
#define catcher_near_moves               0xDCE27Au  /* u16[4]: script for each direction of a character close by */
#define catcher_middle_moves             0xDCE282u  /* u16[4]: script for each direction of a character at middle distance */
#define catcher_far_moves                0xDCE28Au  /* u16[4]: script for each direction of a character far off */
#define catcher_unused_moves             0xDCE292u  /* u16[4]: four times the same script, for a routine nothing calls */
#define catcher_catch_scripts            0xDCE29Au  /* u16[4]: script of the catch for each direction of the character */
#define catcher_hurt_scripts             0xDCE2A2u  /* u16[3]: script after a hit: at rest, hunting, holding */
#define orbit_attacks_first              0xDCE2A9u  /* u16[2]: attack scripts of the first form */
#define orbit_attacks_second             0xDCE2ADu  /* u16[2]: attack scripts of the second form */
#define orbit_attacks_third              0xDCE2B1u  /* u16[3]: attack scripts of the third form */
#define orbit_special_attacks            0xDCE2B7u  /* u16[3]: attack script of each form that comes one time in three */
#define orbit_near_attacks               0xDCE2BDu  /* u16[3]: attack script of each form for a near character in direction 1 */
#define orbit_part_middles               0xDCE2C3u  /* u16[12]: middle of each part's circle seen from the boss, across and down */
#define orbit_part_angles_x              0xDCE2DBu  /* u16[6]: angle each part starts with, for its place across */
#define orbit_part_angles_y              0xDCE2E7u  /* u16[6]: angle each part starts with, for its place down */
#define orbit_speed_gains                0xDCE2F3u  /* u16[16]: what is added to the speed for each of 8 directions, across and down */
#define skimmer_moves_near               0xDCE314u  /* u16[4]: low floating boss: move script for each direction, character near */
#define skimmer_moves_far                0xDCE31Cu  /* u16[4]: low floating boss: move script for each direction, character far */
#define skimmer_mode_scripts             0xDCE324u  /* u16[5]: low floating boss: script that goes to each mode */
#define skimmer_attacks_0                0xDCE32Eu  /* u16[2]: low floating boss: attack scripts in mode 0 */
#define skimmer_attacks_1                0xDCE332u  /* u16[3]: low floating boss: attack scripts in mode 1 */
#define skimmer_attacks_2                0xDCE338u  /* u16[3]: low floating boss: attack scripts in mode 2 */
#define skimmer_attacks_3                0xDCE33Eu  /* u16[3]: low floating boss: attack scripts in mode 3 */
#define skimmer_attacks_4                0xDCE344u  /* u16[3]: low floating boss: attack scripts in mode 4 */
#define skimmer_ground_pictures          0xDCE34Au  /* u8[4]: low floating boss: the pictures that have one on the ground */
#define skimmer_ground_animations        0xDCE34Eu  /* u16[4]: low floating boss: animation on the ground for each of those pictures */
#define leaper_moves                     0xDCE356u  /* u16[8]: leaping boss: move script for each direction of the character */
#define leaper_home_moves                0xDCE366u  /* u16[6]: leaping boss: scripts by chance from the home place */
#define leaper_outer_moves               0xDCE372u  /* u16[6]: leaping boss: script for each outer place */
#define leaper_attacks                   0xDCE37Eu  /* u16[4]: leaping boss, first variant: attack scripts by chance */
#define leaper_attacks_well              0xDCE386u  /* u16[2]: leaping boss, first variant: scripts against a character without any condition */
#define leaper_attacks_second            0xDCE38Au  /* u16[7]: leaping boss, second variant: attack scripts by chance */
#define leaper_home_first                0xDCE398u  /* u16[2]: leaping boss, first variant: home place, across and down */
#define leaper_home_second               0xDCE39Cu  /* u16[2]: leaping boss, second variant: home place */
#define leaper_outer_first               0xDCE3A0u  /* u16[12]: leaping boss, first variant: six outer places, across and down */
#define leaper_outer_second              0xDCE3B8u  /* u16[12]: leaping boss, second variant: six outer places */
#define leaper_front_first               0xDCE3D0u  /* u16[4]: leaping boss, first variant: two places in front */
#define leaper_front_second              0xDCE3D8u  /* u16[4]: leaping boss, second variant: two places in front */
#define grabber_moves                    0xDCE3E0u  /* u16[4]: lifting boss: move script for each direction of the character */
#define grabber_attacks_near             0xDCE3E8u  /* u16[3]: lifting boss: attack script for directions 0 to 2, character near */
#define grabber_attacks_first            0xDCE3EEu  /* u16[3]: lifting boss, first variant: scripts by chance */
#define grabber_attacks_other            0xDCE3F4u  /* u16[6]: lifting boss, other variants: scripts by chance */
#define grabber_pulls                    0xDCE400u  /* u16[16]: lifting boss: speed added for each of four directions, across then down, fraction and whole */
#define grabber_speeds                   0xDCE420u  /* s16[16]: lifting boss: speed across and down for each of eight directions */
#define grabber_shot_steering            0xDCE440u  /* s16[16]: lifting boss's shot: speed across and down for each of eight directions */
#define phantom_moves_near               0xDCE461u  /* u16[4]: see-through boss: move script for each direction, character near */
#define phantom_moves_far                0xDCE469u  /* u16[4]: see-through boss: move script for each direction, character far */
#define phantom_spare_moves              0xDCE471u  /* u16[2]: see-through boss, other shape: scripts by chance where the table has none */
#define phantom_spare_moves_turned       0xDCE475u  /* u16[2]: the same with the top bit of the boss's mode set */
#define phantom_other_moves              0xDCE479u  /* u16[4]: see-through boss, other shape: move script for each direction, 0 for none */
#define phantom_other_moves_turned       0xDCE481u  /* u16[4]: the same with the top bit of the boss's mode set */
#define phantom_attacks                  0xDCE489u  /* u16[7]: see-through boss: attack scripts by chance */
#define phantom_attacks_turned           0xDCE497u  /* u16[9]: the same with the top bit of the boss's mode set */
#define phantom_part_animations          0xDCE4A9u  /* u16[40]: animation of the see-through boss's part for each pose */
#define marksman_attacks_first           0xDCE4F9u  /* u16[4]: shooting boss, first variant: on the row right and left, off the row right and left */
#define marksman_right_second            0xDCE501u  /* u16[3]: shooting boss, second variant: scripts on the row, character right */
#define marksman_left_second             0xDCE507u  /* u16[3]: shooting boss, second variant: scripts on the row, character left */
#define marksman_off_right_second        0xDCE50Du  /* u16[2]: shooting boss, second variant: scripts off the row, character right */
#define marksman_off_left_second         0xDCE511u  /* u16[2]: shooting boss, second variant: scripts off the row, character left */
#define marksman_right_third             0xDCE515u  /* u16[2]: shooting boss, third variant: scripts on the row, character right */
#define marksman_left_third              0xDCE519u  /* u16[2]: shooting boss, third variant: scripts on the row, character left */
#define marksman_off_right_third         0xDCE51Du  /* u16[2]: shooting boss, third variant: off the row, right: healthy, worn down */
#define marksman_off_left_third          0xDCE521u  /* u16[2]: shooting boss, third variant: off the row, left: healthy, worn down */
#define marksman_shot_animations         0xDCE525u  /* u16[8]: shooting boss's shot: animation for each direction of flight */
#define marksman_shot_mirrors            0xDCE535u  /* u16[8]: shooting boss's shot: mirror bits for each direction of flight */
#define holder_steps_turned              0xDCE567u  /* u16[4]: catching boss: step script for each direction, after a turn */
#define holder_steps_same                0xDCE56Fu  /* u16[4]: catching boss: step script for each direction, going on as before */
#define enemy_holder_far_scripts         0xDCE577u  /* u16[4]: first form, character far: script for each direction */
#define enemy_holder_far_scripts_2       0xDCE57Fu  /* u16[3]: second form, character far: three scripts, one by chance */
#define enemy_holder_near_scripts        0xDCE585u  /* u16[4]: first form, character near: script for each direction */
#define enemy_holder_near_scripts_2      0xDCE58Du  /* u16[4]: second form, character near: script for each direction */
#define enemy_trail_turned               0xDCE595u  /* u16[4]: turned bit of a trailing part for each direction to its owner */
#define enemy_trail_turned_2             0xDCE59Du  /* u16[4]: the same for the second kind of part */
#define enemy_trail_animations           0xDCE5A5u  /* u16[4]: second kind, form 0: animation for each direction to its owner */
#define enemy_trail_animations_2         0xDCE5ADu  /* u16[4]: second kind, other form: animation for each direction to its owner */
#define hover_near_moves                 0xDCE5B5u  /* u16[8]: script of the hovering boss's move for each direction of its character */
#define hover_attacks_first              0xDCE5C5u  /* u16[3]: attack scripts of the first variant beside its front */
#define hover_attacks_second             0xDCE5CBu  /* u16[3]: attack scripts of the second variant beside its front */
#define hover_attacks_third              0xDCE5D1u  /* u16[3]: attack scripts of the third variant beside its front */
#define hover_front_attacks              0xDCE5D7u  /* u16[2]: attack scripts for a character in directions 1 to 3 */
#define rooted_mirrors                   0xDCE5FBu  /* u16[8]: mirror bit of the rooted boss for each direction of its character */
#define arm_tip_tile_numbers             0xDCE62Bu  /* u8[8]: tile of an arm's tip for each direction */
#define arm_joint_tiles                  0xDCE633u  /* u8[4]: tile of a joint for each picture of a tip */
#define arm_shrunk_tiles                 0xDCE637u  /* u8[4]: tile of a tip for each picture of a joint */
#define arm_tip_mirrors                  0xDCE63Bu  /* u8[8]: mirror bits of an arm's tip for each direction */
#define arm_steps                        0xDCE643u  /* u16[8]: step from a piece's middle to the next for each picture: across, down */
#define arm_corners                      0xDCE653u  /* u16[8]: corner of a piece from its middle for each picture: across, down */
#define spell_actor_routines             0xDCE683u  /* u16[31]: routine of the actor that shows each of the enemies' spells */
#define spell_actor_animations           0xDCE6C1u  /* u16[31]: word kept in the record of that actor for each spell, also the number of its colours */
#define magic_sign_animations            0xDCE6FFu  /* u16[31]: animation at the caster for each of the enemies' spells */
#define magic_hit_animations             0xDCE73Du  /* u16[31]: animation on the target for each of the enemies' spells */
#define magic_cast_sounds                0xDCE77Bu  /* u16[31]: sound at the caster for each of the enemies' spells, 0 for none */
#define magic_hit_sounds                 0xDCE7B9u  /* u16[31]: sound on the target for each of the enemies' spells, 0 for none */
#define effect_look_tiles                0xDCF800u  /* u8: in the table of an effect's pictures: how many tiles to make room for; offsets of shapes and of lists of tile blocks are counted from here too */
#define effect_look_packed               0xDCF801u  /* u16: in the table of an effect's pictures: which packed pictures it uses; in a list of tile blocks: the tile a block comes from and how many tiles it has */
#define effect_look_blocks               0xDCF803u  /* u8: in the table of an effect's pictures: how many blocks of tiles are sent */
#define effect_look_block_list           0xDCF804u  /* u16: in the same table: address of the list of the blocks */
#define effect_look_motion               0xDCF806u  /* u8: in the same table: how the colours move, low half the effect's own, high half the blending */
#define effect_look_colour_pause         0xDCF807u  /* u8: in the same table: frames between two steps of the effect's own colours */
#define effect_look_colours              0xDCF808u  /* u16: in the same table: address in bank D1 of the effect's own colours */
#define effect_look_blend_pause          0xDCF80Au  /* u8: in the same table: frames between two steps of the blending */
#define effect_look_blend                0xDCF80Bu  /* u8: in the same table: how the screen is blended, 0 not at all */
#define effect_look_target_colours       0xDCF80Cu  /* u16: in the same table: address in bank C8 of the colours for the targets, 0 for none */
#define effect_look_sound                0xDCF80Eu  /* u16: in the same table: the sound, and in the high byte where it is heard from */
#define transfer_modes                   0xDCF838u  /* u8[5]: DMA mode for each kind of transfer */
#define transfer_steps                   0xDCF83Du  /* u8[5]: step of video memory for each kind of transfer */
#define transfer_registers               0xDCF842u  /* u8[5]: register, counted from $2100, for each kind of transfer */
#define chaser_piece_sizes               0xDCF88Fu  /* u8[10]: size, 0 to 2, of a chaser's ten pieces, the last piece first */
#define chaser_piece_waits               0xDCF899u  /* u8[10]: how far each piece follows behind on the trail, below 0; the last piece first */
#define register_high_places             0xDCFC8Eu  /* u8[52]: for each picture register: 0 one byte, 1 a pair, else its 16-bit value's place in the shadow */
#define spark_run_shapes                 0xDCFD5Au  /* u8[192]: 16 rows of six pictures of the spark's trail, two bytes each, by the last direction times 4 and the new one */
#define spark_past_shapes                0xDCFE1Au  /* u8[32]: the spark's last piece when it has passed the target: four pictures for each direction */
#define spark_ahead_shapes               0xDCFE3Au  /* u8[32]: the spark's last piece when the target is still ahead: four pictures for each direction */
#define gust_shapes                      0xDCFE82u  /* u8[8]: the four pictures of a piece that flies past, two bytes each */
#define wanderer_intervals               0xDCFE8Au  /* u16[15]: time between two new wandering sprites, for 1 to 15 at $CFF7 */
#define sine_quarter                     0xDCFEA8u  /* u16[65]: sine of a quarter turn in 64 steps, 256 for 1 */
#define dot_tiles                        0xDCFF80u  /* u8[128]: eight small tiles of two planes, sent when the text engine has started */
#endif
