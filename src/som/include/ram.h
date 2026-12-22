/* ram.h: work RAM and cartridge RAM.
   Written by tools/som/gen.py; do not edit. */
#ifndef SOM_RAM_H
#define SOM_RAM_H
#define save_memory                      0x306000u  /* u8[8192]: four save slots of $400 bytes, then their second copies from $307000 on */
#define saved_mana_seeds                 0x3060CBu  /* u8[4]: the first file's Mana Seeds, two to a byte */
#define saved_last_file                  0x307FFFu  /* u8: number of the file last saved, where the cursor starts */
#define layer_movements_mirror           0x480000u  /* u8[256]: the table layer_movements once more, as bank $48 shows the same ROM; only the words of its waves are read through here */
#define wild_read_place                  0x56851Au  /* u8: outside all memory the game uses; read by mistake, with an index added, in a signed multiplication nothing calls */
#define actor_in_use                     0x7E0000u  /* u16: in an actor's record: 1 while the actor is in play and drawn */
#define at_pointer                       0x7E0000u  /* u8[34]: no place of its own in the menus: start of work RAM, to which the address of a record, a sprite, a tile or a color is added */
#define flammie_pointed_bytes            0x7E0000u  /* u8[10]: Flammie's coming: the first bytes at the address a pointer holds, in a line table, in the list of sprites or in the sprite table */
#define record_head                      0x7E0000u  /* u8[16]: the first 16 bytes of whatever record or stretch of bank 7E is worked on: a target's part of an effect, a piece, a sprite, a transfer, a register change, a palette, an actor; the header of each file lists its own fields */
#define scratch_a                        0x7E0000u  /* u8: scratch of whatever routine runs: a byte, the low half of a word, or the start of a pointer; also the base to which the address of a list is added */
#define title_pointed_bytes              0x7E0000u  /* u8[5]: the first bytes at an address in bank 0 that a routine is given: a block of numbers, a color as red, green and blue, or the plan of a thread */
#define scratch_b                        0x7E0001u  /* u8: scratch of whatever routine runs: a byte of its own, or the high half of what lies in scratch_a */
#define hero_x                           0x7E0002u  /* u16: character's record: place across */
#define scratch_c                        0x7E0002u  /* u8: scratch of whatever routine runs: a byte or a word, or the bank of a pointer in scratch_a */
#define scratch_d                        0x7E0003u  /* u8: scratch of whatever routine runs: a byte of its own, the start of a word or a pointer, or the high half of scratch_c */
#define hero_y                           0x7E0004u  /* u16: character's record: place down */
#define scratch_e                        0x7E0004u  /* u8: scratch of whatever routine runs: a byte or a word; in an event's order the order itself */
#define scratch_f                        0x7E0005u  /* u8: scratch of whatever routine runs, a byte or the start of a word; in an event's order the byte behind the order */
#define hero_speed_x                     0x7E0006u  /* u8: character's record: his speed across, bit 7 set for left */
#define scratch_g                        0x7E0006u  /* u8: scratch of whatever routine runs: a byte, a word or the start of a pointer */
#define hero_speed_y                     0x7E0007u  /* u8: character's record: his speed down, bit 7 set for up */
#define scratch_h                        0x7E0007u  /* u8: scratch of whatever routine runs: a byte, the start of a word or a pointer, or the high half of scratch_g */
#define scratch_i                        0x7E0008u  /* u16: globe and flat map: field of the world across, in the middle or under the marker */
#define hero_stun                        0x7E000Au  /* u8: character's record: frames until he can act again; in the zooming boss's record the spell last cast on it, $FF for none */
#define scratch_k                        0x7E000Au  /* u16: globe and flat map: field of the world down, in the middle or under the marker */
#define actor_plane                      0x7E000Bu  /* u8: in the two low bits the level of the ground the actor stands on */
#define scratch_m                        0x7E000Cu  /* u8: globe: count of the fade; flat map: brightness */
#define scratch_n                        0x7E000Du  /* u8: globe: 1 once a picture is shown; flat map: brightness that is wanted */
#define actor_look_marks                 0x7E000Eu  /* u8: character's record: bit 7 set while he is not drawn, the other bits while he flickers or trembles */
#define scratch_o                        0x7E000Eu  /* u8: globe: which third of the picture is to be sent, 1 to 3; flat map: set to ask the vertical blank, which empties it */
#define scratch_p                        0x7E000Fu  /* u8: flat map: $FF once the screen may be lit */
#define actor_facing                     0x7E0010u  /* u8: in an actor's record (add its offset, $E000 and up): 0 up, 1 down, 2 right, 3 left */
#define work_a                           0x7E0010u  /* u8: scratch of a longer piece of work: a word or the start of a pointer, often the frame data being read or the record of the object that walks */
#define hero_animation_now               0x7E0011u  /* u8: in a hero's record: number of his animation; while a player's hero has number 2 the others only follow */
#define work_b                           0x7E0011u  /* u8: scratch of a longer piece of work: a byte of its own, or the high half of what lies in work_a */
#define effect_colours_wait              0x7E0012u  /* u16: in the record of an effect's colours: frames to the next step of its own colours; in the effect's record: record of the third target's part */
#define work_c                           0x7E0012u  /* u8: scratch of a longer piece of work: a byte or a word, or the bank of a pointer in work_a; for one who walks his place across */
#define work_d                           0x7E0013u  /* u8: scratch of a longer piece of work: a byte of its own, or the high half of what lies in work_c */
#define actor_step_time                  0x7E0014u  /* u16: enemy's record: how many frames a step lasts at most, 0 for no limit */
#define effect_colours_pause             0x7E0014u  /* u16: in the record of an effect's colours: frames between two such steps; in the effect's record: the third part's routine for each frame; in a star's record: its line */
#define object_now                       0x7E0014u  /* u16: offset of the record of the object being worked on */
#define unused_sum                       0x7E0015u  /* u16: word changed by a leftover routine that nothing calls */
#define work_f                           0x7E0015u  /* u8: flat map: 1 while the lower piece shows, 0 for the upper */
#define effect_colours_set               0x7E0016u  /* u16: in the record of an effect's colours: which set of colours is shown; in the effect's record: the routine that ends the third part; in a star's record: its place across */
#define title_pad_ports                  0x7E0016u  /* u8[2]: the two controller ports at $4016, read and written while the direct page lies at $4000; not work RAM */
#define work_g                           0x7E0016u  /* u8: scratch of a longer piece of work: a byte or a word; for one who walks the scroll of his layer, across */
#define work_h                           0x7E0017u  /* u8: scratch of a longer piece of work: a byte of its own, or the high half of what lies in work_g */
#define actor_palettes                   0x7E0018u  /* u8[4]: in the record of an actor of bank C2: the sprite palettes it uses; 0 ends the list */
#define effect_colours_place             0x7E0018u  /* u8: in the record of an effect's colours: number that says where the changing colours lie and, in bits 4 to 6, the sprites' palette; in a star's record its frame, in a wheel's pair the frames to its next picture, in an actor's record the first of the palettes it uses */
#define work_i                           0x7E0018u  /* u8: size of the round of light now, 0 to 255 */
#define work_j                           0x7E0019u  /* u8: 0 while the round of light grows, $FF while it shrinks */
#define effect_pictures                  0x7E001Au  /* u16: in an effect's record: the record of its pictures and colours; in that record: address of the colours in bank D1; in a wheel's pair: number of its picture */
#define work_k                           0x7E001Au  /* u8: scratch of a longer piece of work: a byte or a word; for one who walks the width of his body */
#define work_l                           0x7E001Bu  /* u8: scratch of a longer piece of work: for one who walks the plane he is in, while a map is loaded the number of its colours */
#define effect_pictures_step             0x7E001Cu  /* u16: in an effect's record: the routine that moves its colours on each frame; in a hero's record the low byte tells what he is doing, 0 for nothing */
#define work_m                           0x7E001Cu  /* u8: scratch of a longer piece of work: a byte or a word; while a map is loaded the byte of its header that is being dealt with */
#define work_n                           0x7E001Du  /* u24: address of the header of the map being set up */
#define actor_body_size                  0x7E001Eu  /* u16: in the record of an actor of bank C2: number of its body's size, an index into the tables of half sizes; 0 stands in no character's way */
#define effect_pictures_end              0x7E001Eu  /* u16: in an effect's record: the routine that ends its pictures and colours; in the record of the colours: frames to the next step of the blending */
#define work_o                           0x7E001Eu  /* u8: scratch of a longer piece of work: a byte or a word; for one who walks the step across, bit 7 to the left */
#define work_p                           0x7E001Fu  /* u8: scratch of a longer piece of work: a byte or the bank of a pointer; for one who walks the step down, bit 7 upwards */
#define actor_screen_x                   0x7E0020u  /* u16: where the actor is on the screen, across */
#define actor_x                          0x7E0020u  /* u16: in an actor's record: place on the screen from the left, in dots */
#define flammie_sprite_column            0x7E0020u  /* u8: Flammie's coming: column of the sprite that goes on the list next; before that the number of the picture's next tile */
#define map_mosaic                       0x7E0020u  /* u8: copy of the mosaic register for the map */
#define flammie_sprite_size              0x7E0021u  /* u8: Flammie's coming: size and ninth column bit of that sprite, 2 for a large one; before that the 0 the map is filled with */
#define map_main_screens                 0x7E0021u  /* u8: layers of the map shown on the main screen */
#define actor_screen_y                   0x7E0022u  /* u16: actor record: place on the screen from the top, on the ground */
#define actor_y                          0x7E0022u  /* u16: in an actor's record: place on the screen from the top, in dots, on the ground */
#define flammie_sprite_line              0x7E0022u  /* u8: Flammie's coming: line of that sprite */
#define map_sub_screens                  0x7E0022u  /* u8: copy of the register that names the layers of the sub screen */
#define map_colour_sums                  0x7E0023u  /* u8: copy of the register that says which layers take part in colour sums */
#define effect_heading                   0x7E0024u  /* u8: in an effect's record: the direction it starts in, $00 right, $40 down, $80 left, $C0 up; in the record of its colours: how the screen is blended, 0 not at all; in the record of the large picture: which of its two frames is shown */
#define flammie_sprite_tile              0x7E0024u  /* u8: Flammie's coming: tile of that sprite */
#define map_pieces_end                   0x7E0024u  /* u16: where the list of the map's pieces ends; later two bytes of the map's screen setting, which nothing reads */
#define effect_number                    0x7E0025u  /* u8: in an effect's record: which of the seven effects it is, 0 to 6 */
#define flammie_sprite_attributes        0x7E0025u  /* u8: Flammie's coming: attributes of that sprite */
#define effect_palette_flag              0x7E0026u  /* u8: in an effect's record: bit 3 as the map has it for the objects' palettes; in the record of the colours a word: frames until the targets' colours turn again */
#define flammie_view_top                 0x7E0026u  /* u16: Flammie's coming: line of the sky at the upper edge of the view */
#define map_piece_note                   0x7E0026u  /* u8: which note of a piece's parts is being worked on, as an offset; later a byte of the map's screen setting, which nothing reads */
#define effect_target_count              0x7E0027u  /* u8: in an effect's record: how many targets it has, 1 to 3 */
#define map_back_colour                  0x7E0027u  /* u16: colour behind all layers of the map */
#define effect_caster                    0x7E0028u  /* u16: in an effect's record: record of the actor who casts the spell; the effects' vertical blank reads the map's screen mode from the second byte of this place in the direct page */
#define flammie_clouds_left              0x7E0028u  /* u16: Flammie's coming: how many clouds of a list are still to be drawn */
#define actor_x_part                     0x7E0029u  /* u16: actor record: fraction of the place across */
#define map_screen_mode                  0x7E0029u  /* u8: screen mode of the map or the flight; the text code reads from its low three bits which kind of text to make */
#define colour_shift_mode                0x7E002Au  /* u8: 0 no movement of all colours, else the moved ones are shown; bit 6 the sprites' colours move too, bit 7 it goes back to nothing */
#define effect_frames_most               0x7E002Au  /* u16: in an effect's record: how many frames it may last, 0 for 65536 */
#define actor_map_x                      0x7E002Bu  /* u16: enemy's record: its place on the map across */
#define flight_text_actor_x              0x7E002Bu  /* u16: actor record: place across of the actor that holds the place of the text in the flight */
#define secret_presses                   0x7E002Bu  /* u8: counts R pressed while A and L are held; $27 of them open something hidden */
#define effect_once_more                 0x7E002Cu  /* u16: in an effect's record: not 0 if it is to be shown a second time */
#define flammie_climb_frames             0x7E002Cu  /* u8: Flammie's coming: frames until the climb gets slower by a line */
#define line_effect_channels             0x7E002Cu  /* u8: line effect channels to be switched on after the vertical blank; bits 0 and 1 shade the text window, bit 7 is the window of the flight's shadow */
#define ordered_target                   0x7E002Cu  /* u8: behind address $E180 of a character's record: the actor he is to turn to, from the choice of a target in the menu */
#define actor_pause                      0x7E002Du  /* u16: enemy's record: frames it rests before its next attack */
#define flight_window_state              0x7E002Du  /* u8: flight: 1 a new table for the shadow's window is ready, 2 it is being shown, 0 none */
#define flammie_climb_speed              0x7E002Eu  /* u16: Flammie's coming: lines the view climbs in a frame */
#define map_rows_wanted                  0x7E002Eu  /* u8: new rows of the map or of the world below a flight: 1 lower edge, 2 upper, the map's second layer two bits higher; from bit 7 down the marks that they are ready to send */
#define map_columns_wanted               0x7E002Fu  /* u8: new columns of the map or of the world below a flight: 1 right edge, 2 left, the map's second layer two bits higher; from bit 7 down the marks that they are ready to send */
#define actor_y_part                     0x7E0030u  /* u16: enemy's record: fraction of its place down the map */
#define flammie_scratch_number           0x7E0030u  /* u16: Flammie's coming: scratch: the number that is multiplied or divided, or a count of sprites */
#define flight_sine                      0x7E0030u  /* u16: sine of the heading without its sign, $0100 is 1 */
#define icon_upper_planes                0x7E0030u  /* u8[2]: no place of its own: with the address of a row of dots, the third and fourth plane of the icon's tile being made */
#define shadow_blend_select              0x7E0030u  /* u8: in the effects' copy of the picture registers: the value of $2130 */
#define actor_map_y                      0x7E0032u  /* u16: enemy's record: its place on the map down */
#define flammie_scratch_factor           0x7E0032u  /* u16: Flammie's coming: scratch: what is divided by; for a product its third byte and the factor; for sprites the address of the byte of upper bits */
#define flight_cosine                    0x7E0032u  /* u16: cosine of the heading without its sign, $0100 is 1 */
#define flight_text_actor_y              0x7E0032u  /* u16: actor record: place down of the actor that holds the place of the text in the flight */
#define shadow_blend_colour              0x7E0032u  /* u8: in the effects' copy of the picture registers: the value of $2132, the colour blended in; in the record of the stars: the second star's frame */
#define actor_struck_marks               0x7E0034u  /* u8: actor record: bit 0 it was struck since its routine last looked */
#define flammie_scratch_quotient         0x7E0034u  /* u16: Flammie's coming: scratch: the quotient of a division; for sprites the place in the byte of upper bits */
#define flight_flat_sine                 0x7E0034u  /* u8: five eighths of the sine, for the ground laid flat */
#define actor_second_mark                0x7E0035u  /* u8: a mark a step of an enemy's script can wait for, cleared when it is found; nothing in the code sets it by itself */
#define flight_flat_cosine               0x7E0035u  /* u8: five eighths of the cosine, for the ground laid flat */
#define flammie_scratch_dividend         0x7E0036u  /* u16: Flammie's coming: scratch: what is left of the number being divided */
#define flight_matrix_cosine             0x7E0036u  /* s16: matrix for the ground seen from above: numbers A and D */
#define flammie_scratch_rest             0x7E0038u  /* u16: Flammie's coming: scratch: the rest of a division */
#define flight_matrix_sine               0x7E0038u  /* s16: matrix for the ground seen from above: number B, and C with the other sign */
#define stars_turn                       0x7E0038u  /* u8: in the record of the two stars at a target: 0 or $FF, which of them is moved in this frame */
#define stars_flashes_left               0x7E0039u  /* u8: in the record of the two stars at a target: counts down how often they still flash up, 0 when it is over */
#define actor_speed_x_part               0x7E003Au  /* u16: actor record: fraction of the speed across */
#define event_object                     0x7E003Au  /* u16: record of the object whose event was started last, which is not pushed; in a flight the ground's scroll across one frame ago */
#define actor_speed_x                    0x7E003Cu  /* u16: in the record of an actor of bank C2: speed across */
#define flight_turn_last                 0x7E003Cu  /* u8: last turn, right 1 or left 2, and above it the count of its running out */
#define flight_turn_wait                 0x7E003Du  /* u8: bit of the count that must be set for the turn to go on; 0: it is over */
#define actor_speed_y_part               0x7E003Eu  /* u16: enemy's record: fraction of its speed down */
#define text_layer_x                     0x7E003Eu  /* u16: scroll of the third layer, across */
#define text_or_ground_scroll_x          0x7E003Eu  /* u16: scroll across of the layer with the text and the logo; in a flight that of the ground */
#define actor_speed_y                    0x7E0040u  /* u16: in the record of an actor of bank C2: speed down */
#define flammie_size_across              0x7E0040u  /* u16: Flammie's coming: size of the picture across in this frame */
#define text_layer_y                     0x7E0040u  /* u16: scroll of the third layer, down; a routine of the fighting values reads it too, most likely by mistake for the number $40 */
#define text_or_ground_scroll_y          0x7E0040u  /* u16: scroll down of the layer with the text and the logo; in a flight that of the ground */
#define actor_variant                    0x7E0042u  /* u16: enemy's record: which variant of its kind it is */
#define flammie_size_down                0x7E0042u  /* u16: Flammie's coming: size of the picture down in this frame */
#define pads_held                        0x7E0042u  /* u16[3]: buttons held on each of the three pads: first A X L R, then B Y Select Start and the directions */
#define flammie_angle                    0x7E0044u  /* u8: Flammie's coming: angle of the picture, 72 steps of 5 degrees */
#define actor_height                     0x7E0045u  /* u8: in an actor's record: taken from the vertical place to give the line where it is seen */
#define flammie_size_step                0x7E0045u  /* u8: Flammie's coming: quarters between one doubling of the size and the next */
#define flammie_size_doubled             0x7E0046u  /* u16: Flammie's coming: size at the last doubling */
#define actor_colour_pace                0x7E0047u  /* u8: speed of the actor's moving colours; only cleared here, when the actor is set up */
#define actor_step_routine               0x7E0048u  /* u16: enemy's record: address of a routine run in each frame of a step, 0 for none */
#define event_text_runs                  0x7E0048u  /* u8: not zero while the text reader works for an event */
#define flammie_sky_color                0x7E0048u  /* u16: Flammie's coming: color of the sky */
#define screen_shake                     0x7E0049u  /* u8: shaking of the screen: bit 7 down instead of across, $40 by two dots, $20 by four, the low five bits the frames left */
#define actor_step_condition             0x7E004Au  /* u16: enemy's record: address of the routine that says when a step is over, 0 for none */
#define flammie_sky_climbed              0x7E004Au  /* u16: Flammie's coming: lines the view has climbed */
#define unread_before_flight_signs       0x7E004Bu  /* u8: the byte in front of flight_signs, read along with it as a word and not looked at */
#define actor_end_routines               0x7E004Cu  /* u16: enemy's record: address of its own list of routines for its end, 0 for none */
#define flight_signs                     0x7E004Cu  /* u8: bit 7 the cosine is negative, bit 6 the sine is positive */
#define event_field_first                0x7E004Du  /* u8: a field of the map with this number or a higher one has an event; a flight writes a pair of signs here that nothing reads */
#define flammie_scroll_down              0x7E004Du  /* u8: Flammie's coming: low byte of the picture's scroll down */
#define actor_barred_side                0x7E004Eu  /* u16: in the record of an actor of bank C2: sides on which it was last barred; 1 right, 2 below, 4 left, 8 above */
#define flammie_sprite_count             0x7E004Eu  /* u16: Flammie's coming: sprites in the list */
#define party_gathering                  0x7E004Eu  /* u8: not zero while the two followers walk onto the leader's spot */
#define event_wait_frames                0x7E004Fu  /* u8: frames an event still waits */
#define actor_hero_distances             0x7E0050u  /* u8[9]: actor record: three bytes a character: distance across, down, both $80 at most, and side: bit 7 right, bit 6 below */
#define enemy_strike_bit                 0x7E0050u  /* u8: while a hero is compared with the enemies: the enemy's bit, 1, 2 or 4, in both halves */
#define lights_target_line               0x7E0050u  /* u16: in the record of the lights that close in: the target's line; in a chaser's record: line of the first place of its trail */
#define strike_bit_or_brightness         0x7E0051u  /* u8: while the heroes are compared with the enemies the hero's bit, 1, 2 or 4, in both halves; in a flight the brightness while one view fades to the other */
#define lights_target_across             0x7E0052u  /* u16: in the record of the lights that close in: the target's place across; in a chaser's record: place across of the first place of its trail */
#define logo_stage                       0x7E0052u  /* u8: what the game's logo does, 0 when there is none */
#define lights_flights_left              0x7E0054u  /* u16: in the record of the lights that close in: how many flights are still to begin */
#define frame_turn                       0x7E0056u  /* u16: counts the frames 0 to 4 on a map, each doing a part of the work that is not done in every frame; the high byte stays 0 */
#define lights_targets_left              0x7E0056u  /* u8: in the record of the lights that close in: how many targets were left when this one got its lights, itself counted */
#define actor_hit_by                     0x7E0059u  /* u8: actor record: a bit for each actor that has hit this one */
#define sprite_high_bit                  0x7E0059u  /* u8: the bit of the next sprite in its byte of the table of ninth x bits */
#define actor_has_hit                    0x7E005Au  /* u8: actor record: a bit for each actor this one has hit */
#define sprite_high_byte                 0x7E005Au  /* u8: which byte of the table of ninth x bits the next sprite uses */
#define actor_touches                    0x7E005Bu  /* u16: in the record of an actor of bank C2: bits 0 to 3 the sides that touched a wall, above them the number of a character it met */
#define boss_flags                       0x7E005Cu  /* u8: bit 7: a boss is in play and bank C2 draws the records behind the heroes; in a flight the smallest divisor of the speed forwards */
#define flight_best_backwards            0x7E005Du  /* u8: smallest divisor of the speed backwards */
#define flight_slowness_or_shake_x       0x7E005Eu  /* u8: in a flight the divisor of the speed, $FF when it stands; on a map the shaking across in this frame, bit 1 the first layer, bit 2 the second */
#define flight_facing_or_shake_y         0x7E005Fu  /* u8: in a flight 8 seen from behind, 4 seen from the front; on a map the shaking down in this frame, bit 1 the first layer, bit 2 the second */
#define actor_effect                     0x7E0060u  /* u8: actor record: effect the actor is under, 0 none, $20 gathers power, $40 a number over the head, $80 and up a spell; at $E0 scripts do not let it cast */
#define flight_ground_ready              0x7E0060u  /* u8: bit 7 new tables of the ground are ready, bit 2 they are the second set */
#define actor_burst_offset               0x7E0062u  /* u16: enemy's record: how far below its place its burst starts */
#define flight_step_rest_x               0x7E0062u  /* u16: what the division left over, across */
#define actor_altitude_part              0x7E0064u  /* u16: enemy's record: fraction of its height over the ground */
#define flight_step_rest_y               0x7E0064u  /* u16: what the division left over, down */
#define actor_altitude                   0x7E0066u  /* u16: enemy's record: its height over the ground */
#define flight_step_x                    0x7E0066u  /* u16: dots the flight goes in this frame, across */
#define flight_step_y                    0x7E0068u  /* u16: dots the flight goes in this frame, down */
#define flight_climb_last                0x7E006Au  /* u8: last change of height, up 1 or down 2, and above it the count of its running out */
#define flight_climb_wait                0x7E006Bu  /* u8: bit of the count that must be set for the change of height to go on */
#define map_row_first_part               0x7E006Cu  /* u8: bytes of the first layer's new row up to the right edge of its tile maps */
#define map_row_rest                     0x7E006Du  /* u8: bytes of the first layer's new row beyond that edge */
#define map_second_row_first_part        0x7E006Eu  /* u8: bytes of the second layer's new row up to the right edge of its tile maps */
#define map_second_row_rest              0x7E006Fu  /* u8: bytes of the second layer's new row beyond that edge */
#define actor_flags                      0x7E0070u  /* u16: enemy's record: bits for how it is drawn and what may touch it */
#define flight_tile_x                    0x7E0070u  /* u16: place across the last time, in whole tiles of 8 dots */
#define actor_end_event                  0x7E0072u  /* u16: in the record of an actor of bank C2: the event that follows its end, 0 for none */
#define flight_tile_y                    0x7E0072u  /* u16: place down the last time, in whole tiles of 8 dots */
#define actor_object_height              0x7E0074u  /* u8: height and shadow bit of an object; only cleared here, when the actor is set up */
#define row_from_or_logo_column_to       0x7E0074u  /* u16: in a flight the address in bank $7F of the row of the world to send; on a map the place in video memory of the logo's next column */
#define actor_step_table                 0x7E0076u  /* u16: enemy's record: address of the table of its steps */
#define map_row_to                       0x7E0076u  /* u16: place in video memory of the new row of the map's first layer or of the world below a flight */
#define actor_vanish_routine             0x7E0078u  /* u16: actor record: address of a routine run when a beaten enemy vanishes, 0 for none */
#define map_column_to                    0x7E0078u  /* u16: place in video memory of the new column of the map's first layer or of the world below a flight */
#define actor_step                       0x7E007Au  /* u16: enemy's record: number of the step being played */
#define flight_turn                      0x7E007Au  /* u8: turn in this frame: $80 left, 1 right, 0 none */
#define flight_turn_before               0x7E007Bu  /* u8: the turn the creature's parts were last aimed for */
#define actor_step_flags                 0x7E007Cu  /* u16: enemy's record: bit 0 set, the step is not broken off for an attack */
#define sprite_next                      0x7E007Cu  /* u16: offset of the next free sprite in the sprite table */
#define actor_mode                       0x7E007Eu  /* u16: enemy's record: a word of its own, mostly the mode it is in, for some an angle, a side or a place */
#define title_block_last_light           0x7E007Eu  /* u16: last of the 64 numbers of a block of light, which are read from the end back to the start */
#define actor_spell_waits                0x7E0080u  /* u16: enemy's record: 1 while a spell is ready to be let go */
#define layer_movement                   0x7E0080u  /* u8: how the layers of the map move: the number of the movement, then the first byte of its entry in layer_movements */
#define actor_mood                       0x7E0082u  /* u16: enemy's record: 0 attacking, 1 moving, 2 struck */
#define changed_field_layer              0x7E0082u  /* u8: not zero after a door or a weapon changed fields of the map that are to be drawn again: bit 7 the second layer, bit 6 the row above too */
#define changed_field_line               0x7E0083u  /* u8: line on the screen of the row that is drawn again after such a change, in dots */
#define scroll_step_x                    0x7E0084u  /* u8: dots the picture scrolls across, bit 7 to the left */
#define scroll_step_y                    0x7E0086u  /* u8: dots the picture scrolls down, bit 7 upwards */
#define pulse_actor_now                  0x7E0087u  /* u16: record of the running actor as pulse_actor looks for it, with the direct page at 0; actor_now is where it is kept */
#define actor_picture_shift              0x7E0088u  /* u16: in the record of an actor of bank C2: added to each sprite's place, across in the low byte and down in the high one */
#define map_x_tile_or_show_way_y         0x7E0088u  /* u16: the first layer's scroll across, rounded down to 16 dots; in a flight that goes by itself its way down for a frame, or the middle of its circle, down */
#define map_y_tile_or_show_part_y        0x7E008Au  /* u16: the first layer's scroll down, rounded down to 16 dots; in a flight that goes by itself the part of a dot gathered down, or the place of the byte that comes out of the mist */
#define actor_every_other_frame          0x7E008Cu  /* u16: in the record of an actor of bank C2: not 0 for one that is moved and drawn every second frame; bit 1 whose turn it is */
#define second_x_tile_or_flight_show     0x7E008Cu  /* u16: the second layer's scroll across, rounded down to 16 dots; in a flight the low byte is not 0 while it goes by itself */
#define flight_goal_back                 0x7E008Du  /* u8: bit 7: the goal is towards smaller numbers across, bit 6: down */
#define actor_routine                    0x7E008Eu  /* u16: actor record: address of the routine that runs its states */
#define second_y_tile_or_show_frames     0x7E008Eu  /* u16: the second layer's scroll down, rounded down to 16 dots; in a flight that goes by itself the frames left of it */
#define actor_move_routine               0x7E0090u  /* u16: in the record of an actor of bank C2: address of the routine that moves it each frame */
#define map_pictures_state_or_scale      0x7E0090u  /* u8: bit 6 the map has turning pictures, bit 7 the frame at picture_part_from is to be sent; in a flight without the creature the scale of the ground */
#define map_sprite_setup                 0x7E0091u  /* u8: copy of the register for the sizes of the sprites and the place of their tiles */
#define actor_first_piece_look           0x7E0092u  /* u16: enemy's record: tile word of its first sprite piece, whose priority bits numbers and shots over it take */
#define picture_part_from                0x7E0092u  /* u16: address of a small part of the picture that is to be sent: on a map a turning picture's frame in bank $DC, 0 for none; in a flight a part of the ground in the mist, in bank $7E */
#define actor_state                      0x7E0094u  /* u16: in the record of an actor of bank C2: number of its state, an index into its table of routines */
#define flight_mist_to                   0x7E0094u  /* u16: its place in video memory */
#define title_pad_second_lost            0x7E0094u  /* u16: word of an adapter's second or fourth pad, written in bank 0 by mistake: it is looked for in bank 7F */
#define object_sound                     0x7E0095u  /* u8: number of the sound an object asked for; bit 7 it still waits to be played and is not replaced */
#define actor_frames                     0x7E0096u  /* u16: enemy's record: frames counted in its present state */
#define picture_part_to_or_heading       0x7E0096u  /* u16: place in video memory of the turning picture's frame; in a flight to a goal the heading it swings round; for pulse_actor, added to its record, the frames in its state */
#define actor_look                       0x7E0098u  /* u16: enemy's record: bits of how its picture is shown, among them turned across and turned down */
#define object_tiles_flip                0x7E0098u  /* u16: turned over in the objects' first tiles; not 0 takes the other half of their palettes */
#define actor_animation                  0x7E009Au  /* u16: actor record: number of its animation */
#define moving_tiles                     0x7E009Au  /* u8: how many tiles of the map move (low four bits); bit 7 asks the vertical blank to send the new frames */
#define colour_motion_count              0x7E009Bu  /* u8: number of rows of the palette that move by themselves */
#define actor_animation_at               0x7E009Cu  /* u16: actor record: offset in its animation's script */
#define layer_1_tiles_x                  0x7E009Cu  /* u8: width of the map's first layer in fields of 16 dots; in a flight without the creature the word here is the address of the heroes' set of pictures */
#define layer_1_tiles_y                  0x7E009Du  /* u8: height of the map's first layer in fields of 16 dots; in a flight without the creature the high byte of the address of the heroes' set of pictures */
#define actor_animation_runs             0x7E009Eu  /* u16: actor record: 0 when the animation is over */
#define layer_1_corner_x                 0x7E009Eu  /* u8: column in the store of fields where the map's first layer begins */
#define layer_1_corner_y                 0x7E009Fu  /* u8: row in the store of fields where the map's first layer begins */
#define actor_picture                    0x7E00A0u  /* u24: actor record: address of the picture's data; the menus set only its bank */
#define layer_2_tiles_x                  0x7E00A0u  /* u8: width of the map's second layer in tiles */
#define layer_2_tiles_y                  0x7E00A1u  /* u8: height of the map's second layer in tiles */
#define film_from_or_corner_x            0x7E00A2u  /* u16: in a flight the address in bank $7E of the next part of the ground's moving pictures; on a map the low byte is the column in the store of fields where the second layer begins */
#define actor_tile_and_palette           0x7E00A3u  /* u16: in the record of an actor of bank C2: added to each sprite's look, bytes changed over and then doubled */
#define layer_2_corner_y                 0x7E00A3u  /* u8: row in the store of fields where the map's second layer begins */
#define second_row_or_film_to            0x7E00A4u  /* u16: place in video memory of the second layer's new row; in a flight that of the next part of the ground's moving pictures */
#define actor_feet                       0x7E00A5u  /* u16: in the record of an actor of bank C2: added to its place down when walls and characters are looked for */
#define map_second_column_to             0x7E00A6u  /* u16: place in video memory of the second layer's new column */
#define actor_shadow_size                0x7E00A7u  /* u16: actor record: size of its shadow, 0 for none */
#define map_scroll_x                     0x7E00A8u  /* u16: scroll of the map's first layer, across; in a flight that of the near horizon layer, in 256ths of a dot */
#define actor_nearest_hero               0x7E00A9u  /* u16: enemy's record: number of the character it is after */
#define map_scroll_y                     0x7E00AAu  /* u16: scroll of the map's first layer, down; in a flight the high word of the scroll of the near horizon layer */
#define actor_hero_direction             0x7E00ABu  /* u16: enemy's record: direction in which the character it is after lies */
#define map_second_scroll_x              0x7E00ACu  /* u16: scroll of the map's second layer, across; in a flight that of the far horizon layer, in 256ths of a dot */
#define actor_rested                     0x7E00ADu  /* u16: enemy's record: frames since its last attack, held against its pause */
#define map_second_scroll_y              0x7E00AEu  /* u16: scroll of the map's second layer, down; in a flight the high word of the scroll of the far horizon layer */
#define actor_owner                      0x7E00B0u  /* u16: enemy's record: first of the words it keeps for itself; in shots and parts the record of the owner, in others a script address, an angle or a count */
#define layer_1_shown_x                  0x7E00B0u  /* u16: scroll of the first layer in its tile map of 512 dots, across; in a flight that of the near horizon layer when a column was last sent */
#define actor_script_place               0x7E00B2u  /* u16: record: place in an enemy's running script */
#define layer_1_shown_y                  0x7E00B2u  /* u16: scroll of the first layer in its tile map of 512 dots, down; in a flight that of the far horizon layer, across, when a column was last sent */
#define actor_start_routine              0x7E00B4u  /* u16: enemy's record: address of its kind's start routine */
#define layer_2_shown_x                  0x7E00B4u  /* u16: scroll of the second layer in its tile map of 512 dots, across; in a flight the address in bank $C6 of the near horizon layer's new column, 0 for none */
#define actor_move_choice                0x7E00B6u  /* u16: enemy's record: address of the routine that picks its moves */
#define layer_2_shown_y                  0x7E00B6u  /* u16: scroll of the second layer in its tile map of 512 dots, down; in a flight the place in video memory of the near horizon layer's new column */
#define actor_attack_choice              0x7E00B8u  /* u16: enemy's record: address of the routine that picks its attacks */
#define map_header_marks                 0x7E00B8u  /* u8: first byte of the map's header: bits 0 and 1 how many fields have an event, bit 2 an event on arrival, bits 6 and 7 the kind of text window; in a flight the word here is the address of the far horizon layer's new column */
#define layer_2_scrolls                  0x7E00B9u  /* u8: not 0 when the map has a second layer that scrolls */
#define actor_struck_choice              0x7E00BAu  /* u16: enemy's record: address of the routine that gives the script when it is struck, 0 for none */
#define leader_record                    0x7E00BAu  /* u16: record of the hero the others go by; in a flight the place in video memory of the far horizon layer's new column */
#define actor_first_script               0x7E00BCu  /* u16: enemy's record: address of its first script */
#define place_count                      0x7E00BCu  /* u8: number of objects in the map's table, at most 48; in a flight the column of the near horizon layer's picture at the left edge */
#define place_next                       0x7E00BDu  /* u8: entry of the table of the map's objects the search goes on from; in a flight the column of the far horizon layer's picture at the left edge */
#define actor_struck_script              0x7E00BEu  /* u16: enemy's record: address of the script when it is struck */
#define hero_change_turn                 0x7E00BEu  /* u8: bit 0 which of two free heroes a player takes when he changes, turned over each time */
#define arrival_plane_or_entering        0x7E00BFu  /* u8: bit 7 the plane the heroes arrive in; in a flight a count while it enters the hovering thing, which hides the creature when not 0 */
#define actor_strike_box                 0x7E00C0u  /* s8[4]: record: box that strikes: middle across and down, half width, half height */
#define map_wrap_width                   0x7E00C0u  /* u16: width in dots of a map that joins up with itself */
#define title_block_tile                 0x7E00C0u  /* u8[64]: $C0 bytes behind the start of a block: the finished tile of 256 colors made from it */
#define map_wrap_height                  0x7E00C2u  /* u16: height in dots of a map that joins up with itself */
#define actor_rise_part                  0x7E00C4u  /* u16: enemy's record: fraction of its upward speed */
#define map_second_wrap_width            0x7E00C4u  /* u16: width in dots at which the second layer joins up with itself */
#define actor_rise                       0x7E00C6u  /* u16: enemy's record: its upward speed */
#define second_wrap_or_hover_drift       0x7E00C6u  /* u16: height in dots at which the second layer joins up with itself; in a flight the low byte is the frames for which the hovering thing still drifts */
#define flight_hover_drift_way           0x7E00C7u  /* u8: bit 6: it drifts to larger numbers across, bit 7: to smaller ones down */
#define actor_body_box                   0x7E00C8u  /* s8[4]: record: box that can be struck, laid out like the striking one */
#define layer_1_fields                   0x7E00C8u  /* u16: address in 7F of the first layer's fields, a byte each, 128 to a row */
#define layer_2_fields                   0x7E00CAu  /* u16: address in 7F of the second layer's fields, a byte each, 128 to a row */
#define actor_guard_box                  0x7E00CCu  /* s8[4]: record: box that stops a blow, laid out like the striking one */
#define pads_pressed                     0x7E00CCu  /* u8[3]: buttons newly pressed on each pad and not taken yet */
#define flight_creature_lift             0x7E00CFu  /* u8: how many dots higher the creature is drawn */
#define event_state                      0x7E00D0u  /* u8: 0 no event, 1 orders are read, from $80 on the event waits for something, $FF one event calls another */
#define event_pointer                    0x7E00D1u  /* u24: where the running event is read */
#define led_hero                         0x7E00D4u  /* u16: record of the hero the party is led by, as an offset */
#define event_return_pointer             0x7E00D6u  /* u24: where the event goes on that called the running one */
#define player_hero_bits_from_one        0x7E00D8u  /* u8: the byte before player_hero_bits, for a loop that counts the players from 1 */
#define player_hero_bits                 0x7E00D9u  /* u8[3]: for each player the bit of the hero he controls, 1, 2 or 4; 0 when he does not play */
#define map_number                       0x7E00DCu  /* u16: number of the map, set before it is entered */
#define map_next_x                       0x7E00DEu  /* u8: column where it is entered */
#define map_next_y                       0x7E00DFu  /* u8: row where it is entered, times 2 */
#define leave_way_and_facing             0x7E00E0u  /* u8: low five bits how the map is left: 1 to 4 straight on, 5 to 10 through a door, 11 to 16 further directions, $1F dealt with; bit 7 the heroes arrive facing the way in bits 5 and 6 */
#define wheel_target_line                0x7E00E0u  /* u16: in the record of the wheel of bubbles: the target's line */
#define map_walk_way                     0x7E00E1u  /* u8: how the heroes walk off a map and then onto the next: 0 not, 1 to 4 straight over an edge, from 5 on some steps */
#define screen_effects                   0x7E00E2u  /* u8: under way: bit 0 fade, 1 mosaic, 2 flash, 3 scrolling to the led hero, 4 the end of a colour */
#define wheel_target_across              0x7E00E2u  /* u16: in the record of the wheel of bubbles: the target's place across */
#define flight_kind                      0x7E00E3u  /* u8: what kind of flight it is: bits 7 and 6 the state of the world it shows and its music, bit 6 also puts the hovering thing in the sky; the low four bits the flight that goes by itself: 1 to a goal, 2 to 6 in circles, 0 without the creature */
#define fade_count                       0x7E00E4u  /* u8: frames until the next step of the fade */
#define wheel_angle                      0x7E00E4u  /* u16: in the record of the wheel of bubbles: angle at which the next pair is set */
#define fade_pace                        0x7E00E5u  /* u8: frames between two steps of the fade */
#define screen_brightness                0x7E00E6u  /* u8: brightness of the screen, $8F for off */
#define wheel_angle_step                 0x7E00E6u  /* u16: in the record of the wheel of bubbles: what the angle grows by from pair to pair, below 0 when it turns back */
#define fade_goal                        0x7E00E7u  /* u8: brightness the fade goes to */
#define map_arrival_kind                 0x7E00E8u  /* u8: how a map is entered: 0 by a door, 1 after a landing, 3 behind a scene; bit 0 the logo is up, bit 7 all stand at the places noted; bit 2 the map is being left for a scene */
#define wheel_pair_wait                  0x7E00E8u  /* u16: in the record of the wheel of bubbles: frames until the next pair is set */
#define pads_held_before                 0x7E00E9u  /* u8[3]: packed buttons held on each pad the frame before */
#define wheel_pair_next                  0x7E00EAu  /* u16: in the record of the wheel of bubbles: which of the eight pairs is set next */
#define blank_wanted                     0x7E00ECu  /* u8: what the main loop wants of the vertical blank, which clears it: bit 0 a frame is ready, 1 only that it has been, 2 colours, 3 sprites; bit 7 set along with bit 0 by a flight */
#define map_has_fights                   0x7E00EDu  /* u8: bit 7 set on a map with enemies, bit 6 while a menu is open */
#define pad_layouts_from_one             0x7E00EDu  /* u8: the byte before pad_layouts, for loops that count the players from 1 */
#define pad_layouts                      0x7E00EEu  /* u8[3]: for each player which buttons change places */
#define hold_marks                       0x7E00F1u  /* u8: who is held: bit 7 the party, by an event; bit 6 everybody, by a great spell; while not 0 nobody follows and no button is obeyed */
#define flight_view                      0x7E00F2u  /* u8: bit 7: the ground is seen from above, bit 0 it darkens, bit 1 it brightens */
#define frame_counter                    0x7E00F4u  /* u16: counts frames; flicker and slow effects go by its low bits */
#define flight_heading                   0x7E00F6u  /* u16: heading of the flight, 0 to $03FF for the full circle */
#define title_stack_routine              0x7E00F7u  /* u24: in the page of a new thread's stack: address of the thread's routine less 1 */
#define flight_height                    0x7E00F8u  /* u8: height of the flight over the ground */
#define title_stack_finish               0x7E00FAu  /* u24: in the page of a new thread's stack: address less 1 of the routine that a finished thread returns to */
#define unused_sum_part                  0x7E00FAu  /* u16: word taken away in that leftover routine */
#define world_x                          0x7E00FAu  /* u16: place in the world across, in dots, 4096 round */
#define world_y                          0x7E00FCu  /* u16: place in the world down, in dots, 4096 round */
#define title_stack_early_end            0x7E00FDu  /* u24: in the page of a new thread's stack: address less 1 of the routine run when the thread is ended early */
#define flight_spin                      0x7E00FEu  /* u8: bit 7: spinning down to land, bit 6: spinning up, below them the count of 64 frames */
#define leave_state                      0x7E00FFu  /* u8: bit 7 the flight is to begin, 6 the map is being left, 5 the party walks a stretch by itself, 0 the flight starts with a landing */
#define actor_colour_order               0x7E0100u  /* u8: order for the actor's colours: which change is wanted */
#define vertical_blank_jump              0x7E0100u  /* u8[4]: far jump to the routine for the vertical blank */
#define actor_colour_order_number        0x7E0101u  /* u8: number that goes with the order for the actor's colours */
#define actor_second_colour_order        0x7E0102u  /* u8: a second order for the actor's colours */
#define actor_second_order_number        0x7E0103u  /* u8: number that goes with the second order for the actor's colours */
#define line_interrupt_jump              0x7E0104u  /* u8[4]: far jump to the routine for the line interrupt */
#define wanderer_gust_across             0x7E0105u  /* u8: in the record of the wandering sprites: the last gust's push across, with its sign */
#define door_kept                        0x7E0108u  /* u16: number of a door kept by an event, to come back to it; saved with the game */
#define wanderer_count                   0x7E0108u  /* u16: in the record of the wandering sprites: how many of the 24 have been sent out so far */
#define colour_shift_now                 0x7E010Au  /* u16: colour that is added to the palettes now, on its way to colour_shift_end */
#define wanderer_next                    0x7E010Au  /* u16: in the record of the wandering sprites: which one is sent out next */
#define colour_shift_end                 0x7E010Cu  /* u16: colour the shift ends with; bit 15 takes it away instead of adding */
#define wanderer_wait                    0x7E010Cu  /* u16: in the record of the wandering sprites: frames until the next one is sent out */
#define door_number                      0x7E010Eu  /* u16: number of the door between maps used last */
#define wanderer_interval                0x7E010Eu  /* u16: in the record of the wandering sprites: frames from sending out one to the next */
#define flight_goal_x                    0x7E0110u  /* u8: goal of a flight by itself, across, in steps of 16 dots */
#define title_picture_light              0x7E0110u  /* u16: first number of the last block of light, from which the next one's is counted */
#define wanderer_gust_wait               0x7E0110u  /* u8: in the record of the wandering sprites: frames until the next gust */
#define flight_goal_y                    0x7E0111u  /* u8: the same, down */
#define title_picture_blue               0x7E0112u  /* u16: the same for the blocks of the blue difference */
#define title_picture_red                0x7E0114u  /* u16: the same for the blocks of the red difference */
#define title_picture_reader             0x7E0116u  /* u16: address in bank 7F of the reader of the packed picture's bits */
#define object_sound_digit               0x7E0118u  /* u8: high digit of object_sound_side while it is worked out */
#define object_sound_side                0x7E0119u  /* u8: where across the screen object_sound comes from, the same digit twice */
#define place_before                     0x7E011Eu  /* u8: what kind of place the map before was, as place_now */
#define place_forbids                    0x7E011Fu  /* u8: bit 6: no magic rope here, bit 7: no flammie drum */
#define place_now                        0x7E011Fu  /* u8: what kind of place the map is: bit 5 a dungeon one can be brought out of, the low five bits how its layers move */
#define sprites_before                   0x7E0120u  /* u16: offset behind the last sprite of the frame before */
#define flight_hover_mix                 0x7E0126u  /* u16: goes on by $37 each time the hovering thing gets a new place, to vary it */
#define flight_hover_x                   0x7E0128u  /* u16: place in the world of the thing that hovers in the sky, across */
#define flight_hover_y                   0x7E012Au  /* u16: place in the world of the thing that hovers in the sky, down */
#define actor_order                      0x7E0140u  /* u8: in an actor's record: what it is to do next, set by its script: 1 stand, 2 strike, 4 vanish, $40 pose, $44 cast, $C1 walk; in the records of a spark and of pieces flying past a word: the target's line */
#define actor_order_way                  0x7E0141u  /* u8: in a walk the direction, a bit for each side: 1 right, 2 left, 4 below, 8 above; in other orders the pose */
#define actor_order_pose                 0x7E0142u  /* u8: the pose during a walk */
#define actor_order_length               0x7E0143u  /* u8: how long the walk is; 0 for no walk at all */
#define actor_script_pos                 0x7E0144u  /* u16: in an actor's record: where its script goes on, an offset into the scripts; in a spark's record: its line; in the record of pieces flying past: the piece sent last */
#define actor_script_counters            0x7E0146u  /* u8[2]: in an actor's record: the script's four counters, half a byte each */
#define actor_kept_x                     0x7E0148u  /* u16: in an actor's record: place across that the script kept, to see whether the actor moved */
#define actor_kept_line                  0x7E014Au  /* u16: in an actor's record: line on the screen that the script kept */
#define actor_script_flags               0x7E014Cu  /* u8: bit 0: order 6 was given and not ended yet */
#define actor_order_last                 0x7E014Du  /* u8: in an actor's record: copy of the order the script gave last */
#define spark_steps_left                 0x7E014Eu  /* u8: in a spark's record a word: steps until its next turn; in an actor's record only set to 0 when a script starts */
#define actor_script_depth               0x7E014Fu  /* u8: in an actor's record: how many return offsets are on the script's stack */
#define actor_script_stack               0x7E0150u  /* u16[16]: in an actor's record: the script's return offsets */
#define actor_spell                      0x7E0170u  /* u8: actor record: number of the spell it casts */
#define actor_number_waits               0x7E0175u  /* u8: not 0 while a number is still to be shown over the actor's head */
#define actor_spell_target_count         0x7E0176u  /* u8: how many targets the spell has */
#define actor_target_count               0x7E0176u  /* u8: actor record: how many targets the spell has */
#define cast_spell_spirit                0x7E0177u  /* u8: spirit of the spell the actor casts; cleared when an enemy prepares one */
#define actor_spell_target_1             0x7E0178u  /* u8: the spell's first target, an actor's number plus 1; 0 for none */
#define actor_targets                    0x7E0178u  /* u8[3]: actor record: the spell's targets, 1 to 3 characters, 4 to 6 enemies */
#define actor_spell_target_2             0x7E0179u  /* u8: the spell's second target */
#define actor_spell_target_3             0x7E017Au  /* u8: the spell's third target */
#define actor_kind                       0x7E0180u  /* u8: actor record: what it is, below $80 a monster, $80 to $82 the heroes, others above */
#define actor_hit_points                 0x7E0182u  /* u16: in an actor's record: hit points left */
#define actor_hit_points_full            0x7E0184u  /* u16: the actor's hit points when unhurt */
#define actor_magic_points               0x7E0186u  /* u8: magic points the actor has */
#define actor_quickness                  0x7E0189u  /* u8: the actor's agility */
#define actor_condition                  0x7E0190u  /* u16: in an actor's record: condition bits; any of $8460 and nobody turns to the actor */
#define actor_conditions                 0x7E0190u  /* u16: actor record: conditions; the top bit means fallen */
#define actor_family_and_elements        0x7E0192u  /* u16: kind of being in the low byte, the actor's own elements in the high byte */
#define actor_strike_charge              0x7E019Bu  /* u8: how far the actor's weapon is charged for a stronger blow */
#define actor_first_target               0x7E01ACu  /* u8: in an actor's record: number of the first actor its script remembers, $FF for nobody */
#define actor_second_target              0x7E01ADu  /* u8: in an actor's record: number of the second actor its script remembers, $FF for nobody */
#define actor_magic_marks                0x7E01B0u  /* u8: magic that works on the actor, two bits for each of four kinds */
#define actor_shield_marks               0x7E01B1u  /* u8: more magic on the actor; bit 6 is a wall against spells */
#define actor_held_time                  0x7E01B4u  /* u8: in an actor's record, with $E000 in its offset: time left of the ailment of one who is held; 1 lets him go */
#define actor_strike_skill               0x7E01C0u  /* u8: in an actor's record: first byte of its skill levels with weapons, taken whole as the charge of a strike */
#define actor_object_kind                0x7E01E3u  /* u16: kind of the object in the low byte; a script's command sets the word */
#define actor_weapon                     0x7E01E3u  /* u8: number of the weapon in hand */
#define actor_weapon_look                0x7E01E4u  /* u8: bit 7: the second weapon is in hand; the rest comes from the weapon's record */
#define actor_act_wanted                 0x7E01E5u  /* u8: the act a character is to do next */
#define actor_weapon_first               0x7E01E8u  /* u8: number of the first of the actor's two weapons */
#define actor_weapon_second              0x7E01E9u  /* u8: number of the second of the actor's two weapons */
#define actor_strike_recharge            0x7E01EDu  /* u8: in an actor's record: time until its weapon has its full strength again; scripts let it strike only at 0 */
#define boss_scratch_1                   0x7E0200u  /* u16: scratch of the bosses' routines, first word */
#define sprite_table_upper_part          0x7E0200u  /* u8[32]: behind the 512 bytes of the copy of the sprite table the effects write: ninth x bit and size of each sprite, four to a byte */
#define boss_scratch_2                   0x7E0202u  /* u16: scratch of the bosses' routines, second word */
#define arm_history_part                 0x7E0204u  /* u16: which part of the history of places an arm of the boss has */
#define arm_history_start                0x7E0206u  /* u16: where the arm's part of the history of places begins */
#define arm_history_scratch              0x7E0208u  /* u16: scratch for the arm's history: the offset of an earlier frame or of the link being drawn */
#define arm_link_now                     0x7E020Au  /* u16: link of the arm being worked on */
#define actor_scratch_pointer            0x7E020Cu  /* u24: scratch pointer to a table or list, or the address of a routine to jump to */
#define colour_row_first_at              0x7E020Fu  /* u16: address in the palette copy of the first moving colour of a row */
#define setup_progress                   0x7E021Au  /* u8: progress counter looked at for an entry of the map's list */
#define setup_progress_low               0x7E021Cu  /* u8: lowest value of that counter for which the enemy is there */
#define setup_enemy_kind                 0x7E021Eu  /* u8: kind of the big enemy being set up */
#define strike_hero                      0x7E0224u  /* u16: number of the character looked at for a blow */
#define target_tried                     0x7E0226u  /* u16: which actor is looked at while a spell's targets are listed, 0 to 2 */
#define chaser_target_line               0x7E0230u  /* u16: in a chaser's record: the target's line */
#define setup_script_at                  0x7E0230u  /* u24: where in a setup script the next byte is read */
#define chaser_target_across             0x7E0232u  /* u16: in a chaser's record: the target's place across */
#define command_pointer                  0x7E0233u  /* u24: address a setup command or a step names: a word to write, a routine or a list */
#define chaser_line_fraction             0x7E0234u  /* u8: in a chaser's record: fraction of its line */
#define chaser_line                      0x7E0235u  /* u16: in a chaser's record: its line on the screen */
#define script_place_next                0x7E0236u  /* u16: place in the script the next command is read from */
#define chaser_across_fraction           0x7E0237u  /* u8: in a chaser's record: fraction of its place across */
#define chaser_across                    0x7E0238u  /* u16: in a chaser's record: its place across the screen */
#define chaser_heading                   0x7E023Au  /* u8: in a chaser's record: the way it flies, 256 to the full turn */
#define unread_code_operand              0x7E023Au  /* u16: named only by a table's bytes when they are taken for code; nothing uses it */
#define chaser_trail_number              0x7E023Bu  /* u8: in a chaser's record: which of the 120 places of its trail was written last */
#define chaser_swing_left                0x7E023Cu  /* s8: in a chaser's record: what is left of a swing, to either side */
#define wall_middle_x                    0x7E023Cu  /* u16: middle of the box held against the walls, across; also the speed wanted when aiming at a character */
#define chaser_pause_count               0x7E023Du  /* u8: in a chaser's record: counts six calls down; it stands still at 2 and at 0 */
#define chaser_target_distance           0x7E023Eu  /* u16: in a chaser's record: how far off the target was along its heading when last looked at */
#define wall_middle_y                    0x7E023Eu  /* u16: middle of the box held against the walls, down */
#define wall_half_width                  0x7E0240u  /* u16: half the width of the box held against the walls */
#define wall_half_height                 0x7E0242u  /* u16: half the height of the box held against the walls */
#define multiply_a                       0x7E0246u  /* u16: first number for the multiplication, or the number to divide */
#define multiply_a_high                  0x7E0248u  /* u16: high word of that number where it has 32 bits */
#define body_half_width                  0x7E024Au  /* u16: half the width of the box that may be struck; also scratch for barred ways and for a square root */
#define body_half_height                 0x7E024Cu  /* u16: half the height of the box that may be struck */
#define multiply_b                       0x7E024Eu  /* u16: second number for the multiplication, or what is divided by; also the square root */
#define multiply_b_high                  0x7E0250u  /* u16: high word of that number where it has 32 bits */
#define guard_half_width                 0x7E0252u  /* u16: half the width of the box that wards off blows; also the distance of two middles */
#define guard_half_height                0x7E0254u  /* u16: half the height of the box that wards off blows; also the distance of two middles */
#define product_low                      0x7E0256u  /* u16: product or quotient, lowest word */
#define product_word_1                   0x7E0258u  /* u16: product or quotient, second word */
#define product_word_2                   0x7E025Au  /* u16: product, third word */
#define product_word_3                   0x7E025Cu  /* u16: product, highest word */
#define remainder                        0x7E025Eu  /* u16: what a division leaves over */
#define remainder_high                   0x7E0260u  /* u16: high word of what a division leaves over */
#define strike_body_height               0x7E0262u  /* u16: height over the ground of the one who may be struck */
#define strike_height                    0x7E0264u  /* u16: height over the ground of the one who strikes */
#define actor_count_scratch              0x7E0266u  /* u16: scratch count of the actors' routines */
#define picture_scratch_1                0x7E0268u  /* u16: scratch for sending pictures, first word */
#define tile_block_sent                  0x7E0268u  /* u16: block of the shared store that is being sent */
#define picture_scratch_2                0x7E026Au  /* u16: scratch for sending pictures, second word */
#define tile_slot_sent                   0x7E026Au  /* u16: slot of the shared store that is being sent */
#define picture_scratch_3                0x7E026Cu  /* u16: scratch for sending pictures, third word */
#define tile_block_row                   0x7E026Cu  /* u16: part of the block's place that comes from its row */
#define picture_scratch_4                0x7E026Eu  /* u16: scratch for sending pictures and laying out sprites, fourth word */
#define picture_scratch_5                0x7E0270u  /* u16: scratch for pictures and actors, fifth word: a barred side's bit, a sprite's size, half a video word or a pointer's bank */
#define map_piece_width                  0x7E0272u  /* u16: width of the piece of map being written */
#define map_piece_left                   0x7E0274u  /* u16: how much of the piece of map is still to be written */
#define actor_script                     0x7E0276u  /* u24: pointer to the animation script or other data being read */
#define actor_source                     0x7E0279u  /* u24: pointer to the picture or the map's squares being read */
#define actor_target                     0x7E027Cu  /* u24: pointer to the sprite list or map being written, or to what the map's squares are made of */
#define actor_next_sprite                0x7E027Fu  /* u16: number of the next free sprite while the actors are drawn */
#define unread_sprite_high_place         0x7E0281u  /* u16: copy of where the sprites' high bits go; nothing reads it */
#define unread_sprite_constant           0x7E0283u  /* u16: set to $0080 before sprites are laid out; nothing reads it */
#define sprite_pieces_left               0x7E0285u  /* u16: pieces of the sprite list still to be laid out */
#define actor_now                        0x7E0287u  /* u16: address of the record of the actor now running */
#define actor_pieces_now                 0x7E0289u  /* u16: sprite pieces of the actor being drawn */
#define actor_now_number                 0x7E028Bu  /* u16: number of the actor now running */
#define actor_now_look                   0x7E028Du  /* u16: look of the actor being drawn: how its picture is turned */
#define actor_now_screen_x               0x7E028Fu  /* u16: place on the screen of the actor being drawn, across */
#define actor_now_screen_y               0x7E0291u  /* u16: place on the screen of the actor being drawn, down */
#define actor_now_picture_shift          0x7E0293u  /* u16: how far the picture of the actor being drawn is moved, across in the low byte, down in the high */
#define actor_scratch_1                  0x7E0295u  /* u16: scratch of the actors' routines, first word; a fade keeps a copy of 16 colours from here on */
#define actor_scratch_2                  0x7E0297u  /* u16: scratch of the actors' routines, second word */
#define actor_scratch_3                  0x7E0299u  /* u16: scratch of the actors' routines, third word */
#define actor_scratch_4                  0x7E029Bu  /* u16: scratch of the actors' routines, fourth word */
#define actor_scratch_5                  0x7E029Du  /* u16: scratch of the actors' routines, fifth word */
#define actor_scratch_6                  0x7E029Fu  /* u16: scratch of the actors' routines, sixth word */
#define actor_scratch_7                  0x7E02A1u  /* u16: scratch of the actors' routines, seventh word */
#define actor_scratch_8                  0x7E02A3u  /* u16: scratch of the actors' routines, eighth word */
#define aim_step_x_part                  0x7E02A5u  /* u16: step of length one towards a place, across, fraction */
#define aim_step_x                       0x7E02A7u  /* u16: step of length one towards a place, across, whole number */
#define aim_step_y_part                  0x7E02A9u  /* u16: step of length one towards a place, down, fraction */
#define aim_step_y                       0x7E02ABu  /* u16: step of length one towards a place, down, whole number */
#define aim_length                       0x7E02ADu  /* u16: distance to a place in dots */
#define aim_square_high                  0x7E02AFu  /* u16: high word of the square of the way across, when a distance is worked out */
#define actor_move_order                 0x7E02C3u  /* u16: bit 0 set: the actor does not slide along what bars its way */
#define word_zero                        0x7E02C5u  /* u16: always 0 */
#define word_ones                        0x7E02C7u  /* u16: always $FFFF */
#define actor_place_now                  0x7E02C9u  /* u8: the number an actor's $99 is compared with to see whether it has a turn */
#define tile_copies                      0x7E02CAu  /* u8: number of entries in the list of tile copies */
#define tile_slot_start_table            0x7E02CBu  /* u16: address in bank C1 of the 77 bytes the shared tile slots are set to at each round; set by commands of the setup scripts */
#define turn_matrix_a                    0x7E02CDu  /* u16: first number of the matrix the mode 7 picture is turned by */
#define turn_matrix_b                    0x7E02CFu  /* u16: for M7B at the next vertical blank */
#define turn_matrix_c                    0x7E02D1u  /* u16: for M7C at the next vertical blank */
#define turn_matrix_d                    0x7E02D3u  /* u16: for M7D at the next vertical blank */
#define turn_centre_x                    0x7E02D5u  /* u16: for M7X at the next vertical blank */
#define turn_centre_y                    0x7E02D7u  /* u16: for M7Y at the next vertical blank */
#define boss_start_x                     0x7E0300u  /* u16: place where a boss appears, across, in dots */
#define boss_start_y                     0x7E0302u  /* u16: place where a boss appears, down, in dots */
#define setup_variant                    0x7E0304u  /* u16: variant given to the big enemy being set up; set by commands of the setup scripts */
#define random_ring                      0x7E0306u  /* u8[55]: the random bytes the actors' numbers are mixed from */
#define random_places                    0x7E033Du  /* u8[2]: the two places in the ring of random bytes */
#define colour_row_palettes              0x7E033Fu  /* u8[16]: for each row of colours the palette it was loaded with */
#define burst_copy_wanted                0x7E0351u  /* u16: 1 asks for the burst's picture to be sent to video memory */
#define picture_copy_wanted              0x7E0352u  /* u8: 1 asks the vertical blank to copy one block of $800 bytes to video memory */
#define picture_copy_from                0x7E0353u  /* u16: where in bank 7F the block starts */
#define picture_copy_to                  0x7E0355u  /* u16: video memory address of the block */
#define boss_own_word_1                  0x7E0358u  /* u16: a word the boss of the fight keeps for itself: a middle, an angle, a fraction of a height or a row of a table */
#define hover_middle                     0x7E035Au  /* u16: hovering boss: height it bobs about */
#define boss_own_word_2                  0x7E035Cu  /* u16: another word the boss of the fight keeps for itself: a middle or an angle */
#define spell_caster                     0x7E0360u  /* u16: record of the enemy that lets a spell go */
#define actor_messages_off               0x7E0362u  /* u16: top bit set: the actors' messages are turned off */
#define big_enemy_brought_back           0x7E0364u  /* u16: $FFFF once the big enemy's pictures were loaded again after another screen, else 0 */
#define rules_flags                      0x7E0380u  /* u8: fighting rules: bit 6 the party's points have changed, bit 7 the fight is over */
#define rules_second_number              0x7E0381u  /* u8: number of the second of the two actors the rules work on */
#define rules_first_number               0x7E0382u  /* u8: number of the first of the two actors */
#define rules_first                      0x7E0383u  /* u16: record offset of the first of the two actors */
#define rules_second                     0x7E0385u  /* u16: record offset of the second of the two actors */
#define blow_defence_full                0x7E0387u  /* u16: defence of the one struck, with the magic on it */
#define blow_strength                    0x7E0389u  /* u16: strength of the blow, then the damage */
#define magic_strength                   0x7E0389u  /* u16: strength the spell comes down on a target with, then the damage, healing or points it makes */
#define blow_hit_percent                 0x7E038Du  /* u8: the attacker's hit percentage for this blow */
#define magic_hit_percent                0x7E038Du  /* u8: the spell's hit percentage; before that a quarter of magic_ability */
#define blow_evade_percent               0x7E038Eu  /* u8: evade percentage of the one struck */
#define blow_element_factor              0x7E038Fu  /* u8: what the elements make of the blow, in halves: 1, 2 or 4 */
#define magic_element_factor             0x7E038Fu  /* u8: what the spell's element makes of it, in halves: 1, 2 or 4 */
#define blow_wall                        0x7E0390u  /* u8: what the wall around the one struck takes off */
#define magic_ability                    0x7E0391u  /* u8: the caster's intelligence or wisdom, whichever the spell goes by */
#define blow_attackers                   0x7E0392u  /* u8: bits of the attackers still to be worked out */
#define blow_attacker_count              0x7E0393u  /* u8: counts the three attackers down */
#define blow_defence                     0x7E0394u  /* u16: defence that counts against this blow */
#define magic_defence                    0x7E0394u  /* u16: defence that counts against this spell */
#define blow_strength_kept               0x7E0396u  /* u16: strength of the blow before the defence was taken away */
#define rules_strength                   0x7E0396u  /* u16: strength of the spell, the blow or the trap before a defence is taken away; the ailments that come with it get their time from it */
#define rules_ailments_begun             0x7E0398u  /* u16: ailments that have just taken hold of the actor being settled */
#define blow_ailments                    0x7E039Au  /* u16: ailments a blow has just given */
#define rules_ailments_given             0x7E039Au  /* u16: ailments a blow, a spell or a trap has just given, not yet put into force */
#define rules_effect_time                0x7E039Cu  /* u8: how long what a spell gives, or ailments that have just begun, will last */
#define blow_charge_twice                0x7E039Du  /* u8: the charge of the blow times two */
#define magic_level                      0x7E039Du  /* u8: level of the spell or of the magic it belongs to, 0 to 8; the look of one ailment goes by it too */
#define rules_skill_points               0x7E039Eu  /* u8: points towards the next level of the magic or weapon in use */
#define message_count                    0x7E039Fu  /* u8: how many messages wait in the queue */
#define message_wait                     0x7E03A0u  /* u8: frames until the next message may be shown */
#define message_last                     0x7E03A1u  /* u8: place of the queue the next message is added at, 0 to 11 */
#define message_first                    0x7E03A2u  /* u8: place of the queue that is shown next, 0 to 11 */
#define message_shown                    0x7E03A3u  /* u8: messages shown since the window was opened */
#define rules_scratch                    0x7E03A4u  /* u16: a number put aside for a moment */
#define rules_scratch_second             0x7E03A6u  /* u16: a second number put aside for a moment; the percentage when one is to be taken of rules_scratch_third */
#define rules_scratch_third              0x7E03A8u  /* u16: a third number put aside for a moment; the whole when a percentage of it is to be taken */
#define rules_scratch_fourth             0x7E03AAu  /* u16: scratch of the fighting rules, a byte or a word: a sum, a loop's count, a bound */
#define spell_way_down                   0x7E03AAu  /* u16: how far down it is to one who might take a spell that was thrown back; nothing here reads it */
#define rules_new_conditions             0x7E03ACu  /* u16: conditions that have just begun */
#define rules_scratch_fifth              0x7E03ACu  /* u16: another number put aside for a moment: a hero's bit, a chest's rule, a place across or the points to add */
#define ended_ailments_or_spell_y        0x7E03AEu  /* u16: ailments that have just ended; when a spell is thrown back the place down of the one it comes from */
#define rules_share                      0x7E03AEu  /* u16: a part to be added or taken away: a quarter of a strength or a defence, or the money to be paid */
#define rules_count_or_limit             0x7E03B0u  /* u16: a loop's count, or the skill level that cannot be gone beyond */
#define rules_life_unchanged             0x7E03B0u  /* u16: $FFFF while an actor's ailments are put into force, 0 once he has died or risen by it */
#define rules_count                      0x7E03B2u  /* u8: a count for loops */
#define chest_member                     0x7E03B4u  /* u16: record offset of the character looked at, in the search for the one who opened a chest */
#define rules_seed                       0x7E03B4u  /* u16: shift register that fills the random numbers; elsewhere a record offset in a loop */
#define rules_table_bank                 0x7E03B6u  /* u8: bank of the table whose address is in the two bytes before */
#define update_number                    0x7E03BAu  /* u8: number of the actor whose values are worked out */
#define update_actor                     0x7E03BDu  /* u16: record offset of the actor whose values are worked out */
#define weapon_pointer                   0x7E03C0u  /* u24: the weapon's number times 12 in bank $D0; the fields start at $1000 */
#define armour_pointer_3                 0x7E03C3u  /* u24: the third piece of armour, number times 10 in bank $D0; the fields start at $3ED0 */
#define armour_pointer_2                 0x7E03C6u  /* u24: the second piece of armour */
#define armour_pointer_1                 0x7E03C9u  /* u24: the first piece of armour */
#define rules_place                      0x7E03CCu  /* u16: record offset of the actor looked at in a loop, or a place in a record made by writing over its low byte; after a multiplication the product */
#define rules_product                    0x7E03CCu  /* u24: product of a byte and a word, 24 bits; elsewhere a record offset, or the bits a loop goes through */
#define rules_first_factor               0x7E03D0u  /* u16: first of two numbers to multiply; elsewhere the record offset of the other side's first actor, or a byte with two skill levels */
#define rules_sum                        0x7E03D0u  /* u24: a sum of money or experience before it is capped */
#define rules_factor                     0x7E03D4u  /* u16: the word a byte is multiplied with; elsewhere a record offset or the place of a weapon's skill */
#define rules_second_factor              0x7E03D4u  /* u16: second of two numbers to multiply; elsewhere the place in a table of orders */
#define rules_work_number                0x7E03D8u  /* u24: a number being worked on: a quotient of 24 bits, the bits a message goes through, a weapon's number or a limit of points */
#define bits_to_tell_high                0x7E03D9u  /* u8: high byte of the bits a message routine goes through */
#define spell_pointer                    0x7E03DCu  /* u24: the spell's number times 64 in bank $D0; its fields end at $2ADF */
#define rules_unread_words               0x7E03E0u  /* u16[8]: cleared at the start with the fighting rules' variables; nothing reads them */
#define random_turn                      0x7E03F0u  /* u8: which of the random numbers has its turn, 0 to 14 */
#define random_numbers                   0x7E03F1u  /* u8[15]: the fifteen bytes of the random number generator */
#define draw_list_0                      0x7E0500u  /* u16[15]: record offsets in drawing order, objects with bit 0 of object_plane clear */
#define draw_list_0_bytes                0x7E053Eu  /* u16: bytes in use in that list */
#define draw_list_1                      0x7E0540u  /* u16[15]: record offsets in drawing order, objects with bit 0 of object_plane set */
#define draw_list_1_bytes                0x7E057Eu  /* u16: bytes in use in that list */
#define map_kept_places                  0x7E05F0u  /* u8[16]: what was in the 16 places from $20 on while a map is changed */
#define screen_palettes                  0x7E0600u  /* u16[128]: the colors of the eight background palettes, on their way to the screen */
#define staff_roll_palette               0x7E0602u  /* u8[6]: in the copy of the palette: the staff roll's three colors */
#define sprite_palettes                  0x7E0700u  /* u16[128]: the colours of the eight sprite palettes, on their way to the screen */
#define run_colours                      0x7E07B8u  /* u16[4]: in the palette copy: the last four colours of row 13, which the flying boss moves round */
#define leaper_turning_colours           0x7E07CEu  /* u16[5]: palette copy: the five colours of the leaping boss that go round */
#define shine_colour_1                   0x7E07D8u  /* u16: colour 12 of row 14, first of four that move round */
#define shine_colour_2                   0x7E07DAu  /* u16: colour 13 of row 14 */
#define shine_colour_3                   0x7E07DCu  /* u16: colour 14 of row 14 */
#define shine_colour_4                   0x7E07DEu  /* u16: colour 15 of row 14 */
#define sprite_palette_last_row          0x7E07E0u  /* u16[16]: in the palette copy: the last row of the sprites' colours */
#define sprite_table                     0x7E0800u  /* u8[512]: 128 sprites of 4 bytes: x, y, tile, attributes */
#define ring_mark_sprite_boy             0x7E082Cu  /* u16[2]: sprite that marks what the boy wears: place, then tile and colours */
#define ring_mark_sprite_girl            0x7E0830u  /* u16[2]: the same for the girl */
#define ring_mark_sprite_sprite          0x7E0834u  /* u16[2]: the same for the sprite child */
#define sprite_high_table                0x7E0A00u  /* u8[32]: ninth x bit and size of each sprite, four to a byte */
#define creature_swings                  0x7E0A40u  /* u8[6]: swing of each part of the flying creature, 0 to 15 */
#define creature_places                  0x7E0A46u  /* u8[6]: place across of each part of the flying creature */
#define creature_goals                   0x7E0A4Cu  /* u8[6]: place across each part of the flying creature moves to */
#define recharge_tiles                   0x7E0A50u  /* u8[48]: tile numbers of the heroes' recharge figures, 16 bytes a hero */
#define status_line_place                0x7E0A55u  /* u8: where a hero's hit points stand in the status line, low byte of the address in video memory; 0 for none */
#define layer_follow_way                 0x7E0A80u  /* u8: four records of 16 bytes: how this layer follows the other: 0 not, 1 at half speed, 2 the same, else double */
#define layer_follow_count               0x7E0A81u  /* u8: counts the steps of one dot at half speed */
#define layer_own_motion                 0x7E0A82u  /* u8: in the record of a layer's direction: its own movement, 0 none, 1 or 3 swaying, 2 steady */
#define layer_drift_part                 0x7E0A84u  /* u8: part of a dot added up in the steady movement */
#define layer_drift_back                 0x7E0A85u  /* u8: the same record: bit 7 the steady movement goes backwards */
#define layer_drift_speed                0x7E0A86u  /* u16: the same record: dots a frame of the steady movement, parts in the low byte; the parts gathered when swaying */
#define layer_wave_place                 0x7E0A8Au  /* u16: the same record: where in the wave the layer is, 1024 round */
#define layer_wave_size                  0x7E0A8Cu  /* u8: the same record: how far the wave goes */
#define layer_wave_speed                 0x7E0A8Eu  /* u16: the same record: how fast the wave runs */
#define layer_1_follow_way_y             0x7E0A90u  /* u8: layer_follow_way of the second record, the first layer's way down */
#define next_layer_own_motion            0x7E0A92u  /* u8: layer_own_motion of the record behind the one whose offset is added */
#define layer_2_follow_way_x             0x7E0AA0u  /* u8: layer_follow_way of the third record, the second layer's way across */
#define layer_2_follow_way_y             0x7E0AB0u  /* u8: layer_follow_way of the fourth record, the second layer's way down */
#define world_unpacker                   0x7E0B00u  /* u8[64]: copy of the loop that unpacks a row of the world */
#define flight_column_fields             0x7E0B80u  /* u8[128]: the column of the ground to send */
#define hero_body_tile_lists             0x7E0C00u  /* u16[48]: for each of the three heroes the addresses of his body's 16 tiles, in the bank his record names; in a flight the last lines of the ground's cosines and sines, first set */
#define ground_sines_low                 0x7E0C40u  /* u16[32]: first set, last lines: sines */
#define hero_held_tile_lists             0x7E0C60u  /* u16[120]: for each of the three heroes the addresses in work RAM of the 40 tiles of what he holds */
#define ground_sines_negated_low         0x7E0C80u  /* u16[32]: first set, last lines: sines with the other sign */
#define ground_rows_low                  0x7E0CC0u  /* u16[32]: first set, last lines: rows of the map */
#define ground_cosines_low_second        0x7E0D00u  /* u16[32]: second set, last lines: cosines */
#define ground_sines_low_second          0x7E0D40u  /* u16[32]: second set, last lines: sines */
#define enemy_held_tile_list             0x7E0D60u  /* u16[40]: the first enemy: addresses in work RAM of the 40 tiles of what it holds or of its effect */
#define ground_sines_negated_low_second  0x7E0D80u  /* u16[32]: second set, last lines: sines with the other sign */
#define enemy_held_tiles_2               0x7E0DB0u  /* u16[40]: addresses of the tiles of what the second enemy holds, four a piece */
#define ground_rows_low_second           0x7E0DC0u  /* u16[32]: second set, last lines: rows of the map */
#define enemy_held_tiles_3               0x7E0E00u  /* u16[40]: addresses of the tiles of what the third enemy holds, four a piece */
#define actor_taken                      0x7E0E60u  /* u8[9]: for each of the nine actors' records, 1 while it is in use */
#define enemy_tiles_1                    0x7E0E60u  /* u16[16]: addresses of the tiles of the first enemy's picture, four a piece; with big enemies 48 words */
#define unread_cleared_each_frame        0x7E0E69u  /* u16: cleared in each frame by the big enemies' round; they do not read it */
#define tile_copy_from                   0x7E0E7Du  /* u16: list of tile copies, 4 bytes an entry: where the tiles are taken from */
#define tile_copy_to                     0x7E0E7Fu  /* u16: list of tile copies: where the tiles go in video RAM */
#define enemy_tiles_2                    0x7E0E80u  /* u16[16]: the same for the second enemy when the enemies are small */
#define enemy_tiles_3                    0x7E0EA0u  /* u16[16]: the same for the third enemy when the enemies are small */
#define enemy_tiles_4                    0x7E0EC0u  /* u16[16]: the same for the fourth enemy; with big enemies 48 words for the second one */
#define tile_block_slots                 0x7E0ED5u  /* u8[128]: for each block of 16 x 16 dots the slot of the shared store that holds it */
#define enemy_tiles_5                    0x7E0EE0u  /* u16[16]: the same for the fifth enemy */
#define enemy_tiles_6_or_haze_head       0x7E0F00u  /* u16[16]: addresses of the tiles of the sixth enemy's picture, when the enemies are small; in a flight the first eight bytes head the table that gives each line its haze */
#define haze_lines                       0x7E0F08u  /* u8[152]: the colour added to each line of a flight, brightest at the horizon */
#define enemy_tiles_7                    0x7E0F20u  /* u16[16]: the same for the seventh enemy; with big enemies 48 words for the third one */
#define enemy_tiles_8                    0x7E0F40u  /* u16[16]: the same for the eighth enemy */
#define tile_slot_blocks                 0x7E0F55u  /* u8[77]: for each slot of the shared store the block it holds; $80 free */
#define enemy_tiles_9                    0x7E0F60u  /* u16[16]: the same for the ninth enemy */
#define setup_enemy                      0x7E0FA2u  /* u16: number of the enemy being set up from the map's list */
#define setup_enemies_before             0x7E0FA4u  /* u16: how many enemies of the map's list were set up before it */
#define setup_enemy_entry                0x7E0FA6u  /* u16: offset of the enemy's entry in the map's list */
#define tile_slots_first_end             0x7E0FA8u  /* u8: end of the slots in use this frame, of those from 0 on */
#define tile_slots_second_end            0x7E0FAAu  /* u8: end of the slots in use this frame, of those from $30 on */
#define unread_actors_drawn_mark         0x7E0FACu  /* u16: written when the actors were drawn; nothing reads it */
#define actor_layer_wanted               0x7E0FAEu  /* u16: asks the vertical blank to send a big enemy's layer; bit 1 for the turning one */
#define actor_layer_x                    0x7E0FB0u  /* u16: place on the map, across, of the actor drawn as a layer */
#define actor_layer_y                    0x7E0FB2u  /* u16: the same down, with half the height taken off */
#define actor_layer_shift_x              0x7E0FB4u  /* u16: what is added to that place, across */
#define actor_layer_shift_y              0x7E0FB6u  /* u16: what is added to that place, down */
#define unread_map_piece_height          0x7E0FBAu  /* u16: height of the piece of map being written; nothing reads it */
#define actor_layer_screen_y             0x7E0FBCu  /* u16: place of the layer on the screen, down */
#define actor_layer_scroll_x             0x7E0FBEu  /* u16: scroll value of the layer, across */
#define leap_pull_part                   0x7E0FC0u  /* u16: fraction of the pull added to a leaping boss's upward speed each frame */
#define leap_pull                        0x7E0FC2u  /* u16: pull of the ground: added in each frame to the upward speed of what leaps or falls */
#define ground_line_tables               0x7E0FD8u  /* u8[40]: four tables that say where the ground's four numbers for each line lie */
#define flammie_sky_color_number_lines   0x7E1000u  /* u8[16]: Flammie's coming: line table that names color 0 */
#define ground_cosines                   0x7E1000u  /* u16[128]: first set: cosine by the scale of each line */
#define flammie_sky_color_lines          0x7E1020u  /* u8[16]: Flammie's coming: line table with the sky's color, then black */
#define flammie_kept_page                0x7E1040u  /* u8[48]: the map's variables from $20 on, kept while Flammie comes */
#define flicker_step                     0x7E1057u  /* u8: step of the screen's white flicker or of the mosaic */
#define colour_end_count                 0x7E105Au  /* u8: steps of four frames until the colour over the picture ends */
#define flammie_sprite_list              0x7E1100u  /* u8[220]: Flammie's coming: sprites of a frame, five bytes each: upper bits, column, line, tile, attributes */
#define ground_sines                     0x7E1100u  /* u16[128]: first set: sine by the scale of each line */
#define ground_sines_negated             0x7E1200u  /* u16[128]: first set: the sines with the other sign */
#define ground_rows                      0x7E1300u  /* u16[128]: first set: row of the map each line shows */
#define ground_cosines_second            0x7E1400u  /* u16[128]: second set: cosine by the scale of each line */
#define ground_sines_second              0x7E1500u  /* u16[128]: second set: sine by the scale of each line */
#define flammie_sprite_table             0x7E15E0u  /* u8[512]: Flammie's coming: sprites as the hardware wants them */
#define ground_sines_negated_second      0x7E1600u  /* u16[128]: second set: the sines with the other sign */
#define title_light_block                0x7E1600u  /* u16[64]: first of four blocks of light, 8 lines of 8 numbers; the others are a page further each */
#define ground_rows_second               0x7E1700u  /* u16[128]: second set: row of the map each line shows */
#define flammie_sprite_upper_bits        0x7E17E0u  /* u8[32]: Flammie's coming: size and ninth column bit of the sprites, four a byte */
#define ring_pad                         0x7E1800u  /* u8: the pad that guides the ring menu, low byte; bit 6 goes to the next character; also read with the next byte as a word */
#define ring_pad_high                    0x7E1801u  /* u8: high byte of the pad's word: 1 right, 2 left, 4 down, 8 up, $40 back, $80 choose */
#define ring_flags                       0x7E1802u  /* u8: bit 0: player one's colors and sprites, bit 2: write the ring's text again, bit 4: write zeros in front of a number too, bits 5 to 7: the player as a bit */
#define ring_pick_flags                  0x7E1803u  /* u8: bit 0: a window was open, bit 1: gear was changed, bit 3: only the armor rings, bit 4: no caption, bit 5: a target is being chosen, bit 6: a first pick is made, bit 7: an element's spells are open */
#define ring_end_flags                   0x7E1804u  /* u8: bit 3: the back button is down since the menu opened, bit 4: the choice was refused, bit 5: two things change places, bit 6: a trade in a shop, bit 7: the shop's text stays */
#define ring_opener                      0x7E1805u  /* u8: number of the character whose pad opened the menu */
#define ring_turn                        0x7E1806u  /* u8: direction the ring turns: $FF right, 1 left, 0 at rest */
#define ring_turning                     0x7E1807u  /* u8: not 0 while the ring is between two icons */
#define ring_character                   0x7E1808u  /* u8: character the ring is for: 0 boy, 1 girl, 2 sprite child */
#define ring_kind                        0x7E1809u  /* u8: the ring shown: 0 items, 1 magic, 2 settings, 3 weapons, 4 helmets, 5 body armor, 6 accessories */
#define ring_entry                       0x7E180Au  /* u8: place on the ring of the entry at the top */
#define ring_count                       0x7E180Bu  /* u8: number of entries on the ring */
#define ring_out_of_sight                0x7E180Cu  /* u16: not 0 while no entry was drawn inside the screen this frame */
#define ring_angle_list                  0x7E180Eu  /* u16: address of the angles for this number of entries */
#define ring_entry_word                  0x7E1810u  /* u16: the word of the entry list being worked on; bit 15: blinks */
#define ring_motion                      0x7E1812u  /* u16: what the ring is doing: 1 a new ring flies in, 2 up, 4 down, 5 opening, 6 closing, 0 at rest; the first target while one is chosen */
#define ring_step                        0x7E1814u  /* u16: step to the next ring, 1, or to the one before, -1; the second target while one is chosen */
#define ring_spin                        0x7E1816u  /* u16: angle the ring is turned by when it opens; the third target while one is chosen */
#define ring_target_all                  0x7E1818u  /* u16: fourth entry of the list of targets: $FFFF all at once, $FFFE that cannot be */
#define ring_middle_x                    0x7E181Au  /* u16: column of the ring's middle */
#define ring_middle_y                    0x7E181Cu  /* u16: line of the ring's middle */
#define ring_radius                      0x7E181Eu  /* u16: radius of the ring */
#define ring_scratch_word                0x7E1820u  /* u16: scratch of the ring menu and the bags: a word, or two bytes put aside for a moment */
#define shadow_transfer                  0x7E1820u  /* u8[10]: table for the shadow's window: lines and pointers */
#define ring_scratch                     0x7E1822u  /* u16: blink counter, the price in a shop, or the address of the chosen target */
#define ring_turn_step                   0x7E1824u  /* u16: angle the entries turn by this frame */
#define ring_stays_open                  0x7E1826u  /* u16: 0 when the ring menu is to close; while two things change places, not 0 once they have landed */
#define ring_icons_place                 0x7E1828u  /* u16: where the icons of the open ring are, counted from D8:FD60 */
#define ring_worn_place                  0x7E182Au  /* u16: where in the characters' records the worn thing of the ring's kind is */
#define ring_first_place                 0x7E182Cu  /* u16: first place of the ring's kind in the bags; during an exchange the place being worked on */
#define ring_turned                      0x7E182Eu  /* u16: how many entries the list was turned by when the ring opened */
#define ring_unread_word                 0x7E1830u  /* u16: cleared when the ring menu opens; nothing in the menus reads it */
#define shadow_line_sides                0x7E1830u  /* u8[36]: left and right side of the shadow's window for each of its 16 lines, with an empty line before and one behind them */
#define ring_sprite_next                 0x7E1832u  /* u16: where the next sprite of the ring goes */
#define ring_target_count                0x7E1834u  /* u8: how many targets a spell or item can go to */
#define ring_entry_number                0x7E1835u  /* u8: number of the chosen entry, counted from the list's start */
#define ring_pad_number                  0x7E1836u  /* u8: number of the pad and player that guides the menu, 0 to 2 */
#define ring_glow_frames                 0x7E1837u  /* u8: frames since the icons' colors last moved on */
#define ring_picture_frames              0x7E1838u  /* u8: frames since the spells with two pictures last changed between them */
#define ring_spell                       0x7E1839u  /* u8: number of the chosen spell */
#define ring_goods                       0x7E183Cu  /* u16: place of the shop's list of goods in its bank; in the armor rings the number of the kind's first thing */
#define ring_owner_record                0x7E183Eu  /* u16: record of the character whose menu is to open; the high byte is twice his number */
#define ring_opener_record               0x7E1840u  /* u16: record of the one whose pad was pressed, or the shop's number */
#define target_kind                      0x7E1842u  /* u8: at whom the chosen spell or item can go, bit 7 the enemies; at the smith's the weapon's code; while two things change places the second one's column */
#define spell_cost                       0x7E1843u  /* u8: magic points the spell costs; at the smith's the kind of the weapon; while two things change places the second one's line */
#define ring_record                      0x7E1844u  /* u16: address of the second part, from $E180 on, of the character's or shopkeeper's record */
#define ring_element                     0x7E1846u  /* u8: element of the chosen spell; at the smith's the entry to open the ring at */
#define ring_menu_kind                   0x7E1847u  /* u8: 0 a character's menu, 1 buying, 2 selling, 3 the smith's */
#define ring_turn_delay                  0x7E1848u  /* u8: frames a direction must be held before the ring goes on turning */
#define ring_member_record               0x7E1849u  /* u16: offset of the character's record: 512 for each character */
#define caption_worn_place               0x7E184Bu  /* u16: for the defense in the caption: where in the characters' records the worn piece of the ring's kind is */
#define caption_first_place              0x7E184Du  /* u16: for the defense in the caption: first place of the ring's kind in the bags */
#define swap_first_record                0x7E184Fu  /* u16: record of the first pick's wearer */
#define swap_second_record               0x7E1851u  /* u16: record of the second pick's wearer; or where closing up the pack ends */
#define swap_place                       0x7E1853u  /* u16: place in a record of what is worn for this ring */
#define swap_first_slot                  0x7E1855u  /* u16: slot in the pack of the first pick */
#define swap_second_slot                 0x7E1857u  /* u16: slot in the pack of the second pick */
#define ring_caption_kind                0x7E1859u  /* u16: address of the ring's two bytes in ring_kind_table */
#define shop_price_code                  0x7E185Bu  /* u8: $99: the shop takes double prices */
#define first_pick                       0x7E185Cu  /* u8: entry of the ring picked first */
#define first_pick_owner                 0x7E185Du  /* u8: whose it is: a character, $FF nobody, $FE the bin */
#define ring_remembered_kept             0x7E1860u  /* u8[4]: copy of ring_remembered while a shop uses that */
#define ring_place_angle                 0x7E1868u  /* u16: angle whose place on the ring is wanted */
#define ring_place_x                     0x7E186Au  /* u16: middle for the place on the ring; the first slot of this ring's gear in the pack */
#define ring_place_y                     0x7E186Cu  /* u16: line of the middle; the place in a record of this ring's gear */
#define ring_place_radius                0x7E186Eu  /* u16: radius for the place on the ring */
#define ring_remembered                  0x7E1870u  /* u8[3]: the ring each character had open last */
#define ring_items_entry                 0x7E1873u  /* u8: entry the ring of items was left at */
#define ring_girl_entry                  0x7E1874u  /* u8: entry the girl's ring of magic was left at */
#define ring_sprite_entry                0x7E1875u  /* u8: entry the sprite child's ring of magic was left at */
#define ring_settings_entry              0x7E1876u  /* u8: entry the ring of settings was left at */
#define ring_other_character             0x7E1877u  /* u8: character other than the opener's that the ring was for last */
#define ring_spell_entries               0x7E1878u  /* u8[8]: spell each element was left at: the girl's in bits 4 and 5, the sprite child's in bits 0 and 1 */
#define ring_icon_list                   0x7E1880u  /* u16[16]: icons of the ring's entries: picture in the low byte, colors in the high one; $FFFF ends; also the digits of the boy's place */
#define ring_entry_marks                 0x7E18A0u  /* u16[16]: a word for each entry: wearer from 1 in bits 0 and 1, bit 14 cannot be chosen, bit 15 two pictures */
#define ring_entries                     0x7E18C0u  /* u8[192]: twelve records of 16 bytes: flags, x, y, sprite, angle, mark */
#define ring_stack                       0x7E19CEu  /* u16: stack pointer at the start of a character's menu, to leave it from deep inside */
#define ring_caption                     0x7E19D0u  /* u8[32]: the text of the chosen entry: clear, a name code and its number, then numbers */
#define menu_action                      0x7E19F0u  /* u8: what the ring menu ended with: 0 an item, 1 magic, 2 other weapons, $80 nothing, $C0 a window menu */
#define menu_action_what                 0x7E19F1u  /* u8: item, spell's character or setting of the action */
#define menu_action_who                  0x7E19F2u  /* u8: character or characters the action is for */
#define menu_action_target               0x7E19F3u  /* u8: target of the action */
#define menu_pad                         0x7E19FDu  /* u8: which of the three pads the menu listens to */
#define menu_character                   0x7E19FEu  /* u8: the character a menu is opened for: 0 hero, 1 girl, 2 sprite */
#define title_blue_block                 0x7E1A00u  /* u16[64]: block of the blue difference, one number for four dots */
#define title_red_block                  0x7E1B00u  /* u16[64]: block of the red difference, one number for four dots */
#define title_tints                      0x7E1C00u  /* u8[256]: for each of 64 cells what is added to red, green and blue, and a byte unused */
#define text_state                       0x7E1D00u  /* u8: state of the text reader: $80 the text stopped, $40 the window is full, $20 the edge of a tile is kept (Japan), $10 clearing without an order, $08 reading an inserted name, $01 the line is full */
#define title_block_steps                0x7E1D00u  /* u8[65]: 64 steps by which the numbers of a block are multiplied, then a 0 as their end */
#define text_pointer                     0x7E1D01u  /* u24: where the text goes on */
#define text_bank                        0x7E1D03u  /* u8: bank of the text */
#define text_status                      0x7E1D04u  /* u8: $01 the text is running; the other bits ask the vertical blank to send parts of the window */
#define text_mode                        0x7E1D05u  /* u8: the kind of text: up to 3 in the game as the map's header says, 5 in the menus, 7 made of sprites */
#define window_tiles_vram                0x7E1D06u  /* u16: where the tile buffer goes in video memory */
#define window_tiles_bytes               0x7E1D08u  /* u16: how many bytes of the tile buffer are sent */
#define message_text_flags               0x7E1D10u  /* u8: bit 0: the last text was a message, which a talk drops first; bit 1 is only ever cleared */
#define window_requests                  0x7E1D11u  /* u8: more for the next vertical blank: $01 the other map, $04 two blocks of tiles, $08 empty the map */
#define text_send_wanted                 0x7E1D12u  /* u8: every part of the window asked to be sent */
#define text_caller                      0x7E1D13u  /* u8: who runs the text code in this frame: 1 the messages of the fight, 2 a talk, 0 any other and between the frames */
#define text_owner_flag                  0x7E1D14u  /* u16: where the flag lies that tells the owner of a sprite text that it is ready */
#define text_owner_sprites               0x7E1D16u  /* u16: where the list of the eight sprites of a sprite text lies */
#define text_vram_row_step               0x7E1D18u  /* u16: words from the upper row of a sprite text's tiles to the lower one */
#define window_map_bytes                 0x7E1D1Au  /* u16: how many bytes of the window's map are sent */
#define before_sound_ram                 0x7E1DFFu  /* u8: the byte before the sound code's work RAM, which is cleared by a count from its length down to 1; not used itself */
#define sound_order                      0x7E1E00u  /* u8[4]: the four bytes handed to the sound program */
#define sound_request_number             0x7E1E01u  /* u8: number of the sound */
#define sound_request_loudness           0x7E1E02u  /* u8: how loud the sound is */
#define sound_request_side               0x7E1E03u  /* u8: from which side the sound comes */
#define before_song_now                  0x7E1E04u  /* u8: read together with song_now as a word and dropped; nothing else uses it */
#define song_now                         0x7E1E05u  /* u8: number of the song that plays, $FF for none */
#define song_now_echo                    0x7E1E06u  /* u8: echo setting the song plays with, 0 to 15 */
#define song_now_start                   0x7E1E07u  /* u8: fourth byte of the order that started the song */
#define song_before                      0x7E1E09u  /* u8: number of the song before this one */
#define song_before_how                  0x7E1E0Au  /* u16: echo setting and fourth byte of the song before */
#define sound_send_count                 0x7E1E10u  /* u16: count of the next step to the sound program; when a block with a length is sent, its end */
#define song_list_end                    0x7E1E12u  /* u16: where the song's list of samples ends in the table */
#define sound_data_from                  0x7E1E14u  /* u24: the data being sent; while lists are made, pointers of two bytes into them */
#define samples_new_bytes                0x7E1E17u  /* u16: length of all the samples to load */
#define sound_envelopes_to               0x7E1E1Au  /* u16: address the envelope of the next instrument is written to */
#define sample_slot_end                  0x7E1E24u  /* u16: offset of the slot after the last one in use or needed */
#define sample_slots                     0x7E1E28u  /* u16[16]: the samples in the sound processor's memory, by number from 1, 0 for an empty slot */
#define sample_starts                    0x7E1E48u  /* u16[17]: where each slot's sample begins in the sound processor's memory; the next one's start is its end */
#define sample_lengths                   0x7E1E6Au  /* u16[16]: length of each slot's sample */
#define sample_needed                    0x7E1E8Au  /* u16[16]: for each slot its sample's number if the new song needs it, else 0 */
#define song_samples                     0x7E1EAAu  /* u16[16]: the samples the song uses, in the order of its instruments */
#define samples_to_load                  0x7E1ECAu  /* u16[16]: the song's samples that are not loaded yet */
#define sound_number_twice               0x7E1EEAu  /* u16: work word for a number times three */
#define echo_delay_now                   0x7E1EF0u  /* u8: the echo's delay, in steps of 16 ms */
#define echo_buffer_start                0x7E1EF1u  /* u16: where the echo buffer begins in the sound processor's memory; samples must end before it */
#define effects_overwritten              0x7E1EF3u  /* u8: 1 if the song is so long that it lies over the effects */
#define fixed_samples_end                0x7E1EF8u  /* u16: where the samples that are always loaded end; also the sign that the sound program was loaded */
#define sound_bytes_unread               0x7E1EFAu  /* u8[2]: 0 and the number of the sound bank, written when the sound program is loaded; nothing reads them */
#define song_tunings                     0x7E1F00u  /* u16[32]: tuning of each of the song's instruments */
#define song_directory                   0x7E1F40u  /* u16[64]: start and loop address of each of the song's samples */
#define song_envelopes                   0x7E1FC0u  /* u16[32]: envelope of each of the song's instruments */
#define object_tile_rooms                0x7E2000u  /* u8[24576]: tiles unpacked for the pictures of six objects: 4096 bytes for each record in turn, 32 bytes a tile */
#define title_color_distances            0x7E59E0u  /* u8[24]: eight distances between colors, the nearest first: red, green and blue of each */
#define title_texts                      0x7E59F8u  /* u8[603]: the intro's lines of text one after the other: blanks before it, letters, a 0; one more 0 ends a run of lines */
#define title_text_fade_1                VER(0x7E5DA0u, 0x7E5DB1u)  /* u16[32]: 32 steps from black to full for the text's first color */
#define title_text_fade_2                VER(0x7E5DE0u, 0x7E5DF1u)  /* u16[32]: the same for the second color */
#define title_text_fade_3                VER(0x7E5E20u, 0x7E5E31u)  /* u16[32]: the same for the third color */
#define title_text_fade_4                VER(0x7E5E60u, 0x7E5E71u)  /* u16[32]: the same for a fourth color, which is never shown */
#define title_transfer_modes             VER(0x7E5EB4u, 0x7E5EC5u)  /* u8[5]: DMA mode for each kind of transfer, kinds 1 to 5 */
#define title_transfer_steps             VER(0x7E5EB9u, 0x7E5ECAu)  /* u8[5]: step of the video memory's address for each kind of transfer */
#define title_transfer_registers         VER(0x7E5EBEu, 0x7E5ECFu)  /* u8[5]: low byte of the register each kind of transfer writes */
#define title_sky_figures                VER(0x7E5EEEu, 0x7E5EFFu)  /* u8[36]: three figures of four sprites: down, right, and the tile with its flips for each */
#define title_flyer_shapes               VER(0x7E5F26u, 0x7E5F37u)  /* u8[164]: where each of the flyer's ten frames begins, a word each, then the shapes: nine pairs of down and right */
#define title_panel_sprite_places        VER(0x7E6028u, 0x7E6039u)  /* u8[18]: how far down and how far right each of the layer 3 panel's nine sprites lies */
#define title_panel_frame_tiles          VER(0x7E603Au, 0x7E604Bu)  /* u8[4]: first tile of the panel's nine sprites for each of their four frames */
#define title_register_kinds             VER(0x7E603Eu, 0x7E604Fu)  /* u8[52]: for each screen register from $2100: 0 one byte, 1 the high byte belongs to the next register, else written twice, with its 16 bits kept at this place */
#define title_picture_screen             VER(0x7E60C8u, 0x7E60D9u)  /* u8[928]: tile numbers of the picture on layer 1 that comes out of the dark, 29 lines of 32 */
#define title_intro_screens              VER(0x7E64A6u, 0x7E64B7u)  /* u8[1856]: tile numbers of the intro's two text screens, the logo and the presenter's name, 29 lines of 32 each */
#define screen_colors_kept               0x7E8000u  /* u16[128]: colors of the background while a menu darkens the screen */
#define ring_colors_kept                 0x7E8100u  /* u16[64]: colors of the ring's icons, from which their glow is made */
#define transfer_at_once                 0x7E8210u  /* u8: not 0: transfers are sent at once, not at the next vertical blank */
#define transfer_records                 0x7E8212u  /* u16: address of the 32 transfer records of 16 bytes */
#define transfer_list                    0x7E8214u  /* u16: address of the list of the records waiting to be sent */
#define transfer_counters                0x7E8216u  /* u16: address of the 32 counters of transfers not sent yet */
#define transfer_spare_memory            0x7E8218u  /* u16: address of $C0 bytes taken together with the list */
#define transfer_count                   0x7E821Au  /* u16: how many transfers are on the list */
#define transfer_ready                   0x7E821Cu  /* u16: how many of them may be sent; after sending, how many were */
#define line_channels                    0x7E821Eu  /* u8: a bit for each channel with a transfer on every line */
#define line_channel_state               0x7E8220u  /* u8[8]: a byte for each such channel, 0 once it is free */
#define line_main_record                 0x7E8228u  /* u16: record of the every line transfer on the channel of bit 7 */
#define effect_blank_taken               0x7E822Au  /* u8: how often the effects put in their own vertical blank handler */
#define game_blank_jump                  0x7E822Cu  /* u16[2]: the game's four bytes at $0100, kept while the effects have their own */
#define effect_blanks                    0x7E8230u  /* u16: vertical blanks that nobody has waited for yet */
#define effect_blank_waiting             0x7E8232u  /* u16: not 0 while somebody waits for a vertical blank */
#define effect_kept_tiles                0x7E8234u  /* u16: address of the video memory that is saved while a spell effect runs */
#define effect_blocks_most               0x7E8236u  /* u8: highest block of the effects' memory looked at so far, counted from 1 */
#define effect_block_first               0x7E8238u  /* u16: first free block of the effects' memory; blocks are 64 bytes from $7E:8200 on */
#define effect_blocks                    0x7E823Au  /* u8[240]: for each block how many of its piece follow, itself counted; 0 is free */
#define effect_blocks_taken              0x7E832Au  /* u8[240]: 1 for each block that is taken */
#define effect_sprites                   0x7E841Au  /* u16: address of the effects' 64 records of single sprites, 16 bytes each */
#define effect_sprite_groups             0x7E841Cu  /* u16: address of the 16 records of groups of four sprites */
#define effect_sprite_table              0x7E841Eu  /* u16: address of the copy of the sprite table that the effects write */
#define effect_sprites_single            0x7E8420u  /* u8: not 0: the effects take single sprites, 0: groups of four */
#define effect_sprites_low_only          0x7E8421u  /* u8: not 0: sizes and ninth bits across are not written to the sprite table */
#define effect_sprites_unread            0x7E8422u  /* u8: set to 0 when the effects' sprites are made; nothing reads it */
#define effect_palettes                  0x7E8424u  /* u16: address of the effects' 16 palettes, with the kept ones $200 behind */
#define register_nodes                   0x7E8426u  /* u16: address of the 64 nodes of 4 bytes for changes to picture registers */
#define register_node_free               0x7E8428u  /* u16: address of the first free node, 0 for none */
#define register_list_steady             0x7E842Au  /* u16: head of the list of changes sent in every vertical blank */
#define register_list_steady_last        0x7E842Cu  /* u16: address of that list's last node */
#define register_list_once               0x7E842Eu  /* u16: head of the list of changes sent in the next vertical blank */
#define register_list_once_last          0x7E8430u  /* u16: address of that list's last node */
#define register_shadow                  0x7E8432u  /* u16: address of the $60 bytes with the values the picture registers have */
#define gust_last_distance               0x7E8434u  /* u16: how many dots further off the last piece of the pieces flying past starts; 16 times as much for each target */
#define effect_wanderers                 0x7E8436u  /* u16: address of the record of the small wandering sprites */
#define tile_before_line                 0x7E8FE0u  /* u8[32]: the tile before the line of text being drawn (Japan): dots pushed over a tile's left edge are added 32 bytes back */
#define menu_tilemap                     0x7E9000u  /* u16[1024]: the menus' text screen map, 32 tiles a row, before it is sent; also the letters of a line, their dots and colors on their way */
#define kana_tile_buffer                 0x7E9400u  /* u8[1792]: the same as window_tile_buffer, for the places in it that only the Japanese version uses */
#define window_tile_buffer               0x7E9400u  /* u8[1792]: tiles of the window or of a line of text on their way to video memory */
#define text_buffer_back_four            VER(0x7E9BFCu, 0x7E9BFBu)  /* u16: four bytes before the menus' text at window_map: with the place behind a piece of text, the last four bytes of it */
#define window_map_from_one              0x7E9BFFu  /* u8: the byte before window_map, for loops that count from 1 */
#define window_map                       0x7E9C00u  /* u8[1280]: tile map of the window layer, 32 words a row; in the menus the list of sprites, the text put together for drawing, or the orders of the buttons */
#define name_letter_codes                0x7E9E20u  /* u8[512]: the table of letters for names, unpacked: letter, then page byte */
#define number_digits                    0x7EA136u  /* u8[8]: a number of three bytes on its way in, its decimal digits on the way out; on the action grid's screen the square the cursor is on */
#define number_decimal_from_one          0x7EA145u  /* u8: the byte before number_decimal, for a loop that counts from 1 */
#define number_decimal                   0x7EA146u  /* u8[4]: the number being built in decimal, two digits a byte, low byte first */
#define window_put_row                   0x7EA156u  /* u8: row of the map where the next tile or letter is put */
#define window_put_column                0x7EA157u  /* u16: column of the map where the next tile is put; on the name screen the byte offset in the row of the next letter */
#define menu_sprite_x                    0x7EA159u  /* u8: column where a frame or figure is drawn */
#define menu_sprite_y                    0x7EA15Au  /* u8: line where a frame or figure is drawn */
#define skill_icon_sprite                0x7EA15Bu  /* u8: number of the next icon's sprite */
#define window_open_step                 0x7EA15Cu  /* u8: step of opening a window */
#define text_step                        0x7EA15Du  /* u8: which step of showing a line is next */
#define window_close_step                0x7EA15Eu  /* u8: step of closing a window */
#define window_clear_step                0x7EA15Fu  /* u8: step of clearing a window */
#define choice_step                      0x7EA160u  /* u8: which step of the choosing is next */
#define staff_roll_step                  0x7EA161u  /* u8: what the staff roll is doing: 0 load, 1 empty the screen, 2 read a line, 3 move up, 4 move out, 5 end, 6 load the dots */
#define window_kind                      0x7EA162u  /* u8: window that has the turn: 0 talk, 1 message, 2 money; on the save screens the slot whose text is made */
#define window_rows_left                 0x7EA163u  /* u8: rows still to do as a window or a choice's box is drawn */
#define window_columns_left              0x7EA164u  /* u8: columns or tiles still to do as a window or a choice's box is drawn */
#define window_top                       0x7EA165u  /* u8: row of the frame's top edge */
#define window_left                      0x7EA166u  /* u8: column of the frame's left edge */
#define window_bottom                    0x7EA167u  /* u8: row of the frame's bottom edge; on the status screen, as a word with the next byte, the ailments still to be named */
#define window_right                     0x7EA168u  /* u8: column of the frame's right edge */
#define ailment_lines                    0x7EA169u  /* u16: meant to count the ailments named; stays 0 */
#define window_line_chars                0x7EA16Au  /* u8: how many characters a line of the window has */
#define window_rows                      0x7EA16Bu  /* u8: height of the window in rows, without its frame; also that of a choice's box */
#define window_columns                   0x7EA16Cu  /* u8: width of the window in tiles, without its frame; also that of a choice's box */
#define window_work_byte                 0x7EA16Du  /* u8: 1 once the closing of a window has begun; in the flight how the next tile is turned: 1 mirrored, 2 upside down */
#define status_level_shown               0x7EA16Eu  /* u8: the character's level as the status screen shows it, 1 to 99 */
#define window_clears_inside             0x7EA16Fu  /* u8: not 0 while the steps of the flight's window only clear its inside for new text */
#define text_command                     0x7EA170u  /* u8: the text command that runs, $50 to $5F; 0 when the next is to be read */
#define menu_count_inner                 0x7EA171u  /* u16: a count for inner loops, a byte or a word; elsewhere a number put aside for a moment */
#define menu_scratch                     0x7EA173u  /* u16: a number put aside for a moment */
#define menu_count_rows                  0x7EA175u  /* u8: a count for loops over rows */
#define menu_count_outer                 0x7EA176u  /* u8: a count for outer loops */
#define save_member_shown                0x7EA177u  /* u8: number of the character whose line is made */
#define menu_work_word                   0x7EA178u  /* u16: a number kept through a longer piece of work: the end of the icon loader's list, a count of rows or lines, the slot chosen, the window's pattern */
#define weapon_skill_cursor              0x7EA17Au  /* u8: the weapon skill screen's cursor while the magic screen is open; on the save screen which of the side texts is being drawn */
#define magic_skill_cursor               0x7EA17Bu  /* u8: the magic skill screen's cursor while the weapon screen is open */
#define text_row                         0x7EA17Cu  /* u8: row of the window at which the text goes on */
#define text_column                      0x7EA17Du  /* u8: column of the window at which the text goes on */
#define text_free_tile                   0x7EA17Eu  /* u16: number of the next free tile for text; on the status screen the first tile and the colours of a Mana Seed's sprites */
#define text_line                        0x7EA180u  /* u8: the line of the window the text is in */
#define text_line_shown                  0x7EA181u  /* u8: how many characters of the line are used up */
#define window_pattern_from              0x7EA182u  /* u16: offset of the window's background pattern; while choosing, twice the player's number */
#define skill_icons_shown                0x7EA184u  /* u8: icons put on the skill screen so far */
#define skill_icon_place                 0x7EA185u  /* u8: places for icons gone through so far; odd ones are on the right */
#define window_strip_turn                0x7EA186u  /* u8: flight: how the tiles of the strip are turned, 1 mirrored, 2 upside down */
#define money_window_open                0x7EA187u  /* u8: bit 0: the money window is open */
#define window_kind_kept                 0x7EA188u  /* u8: window that waits while the money window has the turn */
#define text_dots_from                   0x7EA189u  /* u16: where the next character's tiles are read in the drawn line */
#define text_dot_mask                    0x7EA18Bu  /* u8: which dots of a column of tiles are kept or filled where a character of the Japanese text ends inside a tile */
#define text_vram_next                   0x7EA18Cu  /* u16: where in video memory the next character, line of text or picture goes */
#define text_vram_words                  0x7EA18Eu  /* u16: words of video memory the character just made ready takes, in the low byte; the other values put there are not read */
#define staff_roll_line                  0x7EA18Fu  /* u16: where in the map the staff roll's line starts */
#define menu_dma_bytes                   0x7EA191u  /* u16: how many bytes the next transfer sends; while a Japanese line is drawn the place in window_tile_buffer that is read */
#define text_columns_left                0x7EA193u  /* u8: columns of the window left in the line, counted down for the Japanese text; nothing reads it */
#define menu_dma_source                  0x7EA194u  /* u16: where in its bank the next transfer starts */
#define text_top_row                     0x7EA196u  /* u8: row where the text of the window begins */
#define text_left_column                 0x7EA197u  /* u8: column where the text of the window begins */
#define piece_attributes                 0x7EA198u  /* u8: attribute bits put over a fixed picture's own; elsewhere scratch: a byte of a tile being mirrored, or the settings still to be tried */
#define text_draw_step                   0x7EA199u  /* u16: words of video memory from one line of text to the next; elsewhere scratch for sums */
#define staff_roll_put_at                0x7EA19Bu  /* u16: where in the map the next letter goes */
#define cursor_blink_wait                0x7EA19Fu  /* u8: frames until the action grid's cursor changes */
#define menu_second_work_word            0x7EA1A0u  /* u16: a number kept through a longer piece of work: the place in the frame's tiles or background, the lines of help made, the upper tile of the letter picked */
#define menu_third_work_word             0x7EA1A2u  /* u16: a number kept through a longer piece of work: where a row of the frame's tiles starts, the setting tried next, the lower tile of the letter picked */
#define text_line_buffer                 0x7EA1A4u  /* u8[33]: the line of text that was read, a byte a character; in the Japanese version 16 words of character and font page */
#define sample_background_palette        0x7EA1A6u  /* u8[6]: three colors of the sample window's background */
#define sample_frame_palette             0x7EA1AEu  /* u8[6]: three colors of the sample window's frame; the second is the main color */
#define text_font_page                   0x7EA1C5u  /* u8: font page of the characters that follow (Japan) */
#define text_page_run                    0x7EA1C6u  /* u8: how many characters of that page are still to come (Japan) */
#define menu_next_tile                   0x7EA1C7u  /* u16: next tile, or place in video memory, for what a menu screen puts down; scratch for sums while a line is drawn */
#define font_row_pairs_left              0x7EA1C9u  /* u8: pairs of rows still to be unpacked of a character of the Japanese font */
#define text_places_left                 0x7EA1CAu  /* u8: places left in the line being read */
#define pad_setup_bits                   0x7EA1CBu  /* u8: the setting being tried, without the shoulder buttons' bits */
#define name_length                      0x7EA1CCu  /* u8: letters typed so far, 0 to 6 */
#define letter_bytes_left                0x7EA1CDu  /* u8: bytes still to be laid down of a character of the Japanese text; on the name screen the high byte of name_length while that is counted as a word */
#define text_line_count                  0x7EA1CEu  /* u16: characters in the line, bit 7 when the text ended there; the high byte is not used; on the window screen the bits of a colour part still to be moved */
#define text_shown_count                 0x7EA1D0u  /* u8: characters shown since the line was read; in the menus a count for other loops: letters of a name still to be compared, the spell being listed */
#define text_return_or_colour            0x7EA1D1u  /* u16: where the text goes on after an inserted name or the money window; on the window screen the first of three bytes with the red, green and blue of the main colour, 0 to 31 each */
#define text_bank_kept                   0x7EA1D3u  /* u8: bank of that text */
#define choice_count                     0x7EA1D4u  /* u8: how many answers there are to choose from */
#define choice_pointer                   0x7EA1D5u  /* u16: the text behind the choices; also the list a name is taken from */
#define choice_columns                   0x7EA1D7u  /* u8[9]: first column of each answer, and the one behind the last; on the controller screen the first two bytes are the round button held now and the one being given a new order */
#define choice_windows                   0x7EA1E0u  /* u16[16]: windows the cursor can stand on: place in the tile map and size, in turns */
#define menu_choice_count                0x7EA200u  /* u8: how many choices the cursor of a menu screen can stand on; in a question of the text the answer that is marked */
#define menu_pad_wait                    0x7EA201u  /* u8: frames counted up to the next look at the pads, which is at 4 */
#define menu_screen                      0x7EA202u  /* u8: the open screen: 0 game select, 1 save file, 2 load file, 3 name, 4 action grid, 5 window edit, 6 controller, 7 status, 8 magic skill, 9 weapon skill, 10 save confirm */
#define menu_pads_held_before            0x7EA203u  /* u16[3]: the three pads at the menu's last look */
#define menu_button                      0x7EA209u  /* u8: number of the button being looked at, 0 to 11 */
#define menu_flags                       0x7EA20Au  /* u8: 1 leave the screen, 2 send the tile map, 4 send the sprites, 8 leave a window's inside alone, 16 letter grid, 32 window is a choice, 64 skill grid is lit, 128 setting up or closing */
#define menu_scroll                      0x7EA20Bu  /* u8: how far the background has drifted */
#define menu_blank_count                 0x7EA20Cu  /* u8: vertical blanks since the screen was set up */
#define menu_record                      0x7EA20Du  /* u16: offset in bank C7 of the open screen's record */
#define help_text                        0x7EA20Fu  /* u8: number of the screen's help text; $FF for none */
#define menu_next_screen                 0x7EA210u  /* u8: the screen to open next, $FF closes the menu; the start of a new game leaves 2 or 3 here */
#define menu_choice                      0x7EA211u  /* u8: number of the choice, or of the save slot chosen */
#define menu_state                       0x7EA212u  /* u8: 1 text ended, 2 list the files, 4 file without a good copy, 8 skill grid started, 16 picture is dark, 32 charge is being chosen, 64 a round button is lit, 128 window colour or shoulder buttons changed */
#define menu_idle_frames                 0x7EA213u  /* u16: frames without a button on the game select screen */
#define save_bad_copies                  0x7EA215u  /* u8: two bits for each of the four save slots, the first one lowest: first copy bad, second copy bad */
#define save_bad_copies_shifted          0x7EA216u  /* u8: the same, moved down to the slot being looked at */
#define text_vram_tile                   0x7EA217u  /* u16: number of the tile the next line of text starts at */
#define nmi_jump_kept                    0x7EA21Bu  /* u16[2]: the interrupt's jump as it was before the menu opened */
#define menu_character_kept              0x7EA21Fu  /* u8: menu_character as it was when the menu opened */
#define menu_player                      0x7EA220u  /* u16: number of the player the menu belongs to, 0 to 2: the one who leads the character it was opened for */
#define window_skin_kept                 0x7EA222u  /* u8: the window pattern as it was when the screen opened */
#define skin_backgrounds_kept            0x7EA223u  /* u8[8]: the backgrounds of the window patterns as they were when the screen opened */
#define menu_member                      0x7EA22Bu  /* u8: number of the character the screen is about */
#define menu_blink_colour                0x7EA22Du  /* u16: the colour number 30 of the menus, which blinks */
#define letters_or_pad_setups            0x7EA22Fu  /* u8[13]: a number as letters with 0 for leading zeros, or a character's name copied for the text; on the controller screen the first three bytes are the players' setups being worked on */
#define pad_setups_kept                  0x7EA237u  /* u8[3]: the three controller setups as they were when the menu opened */
#define number_last_page_byte            0x7EA23Au  /* u8: page byte before the last digit of a number made ready as letters */
#define save_loaded_checksum             0x7EA23Cu  /* u16: checksum of the save slot the game was loaded from */
#define skin_main_colour                 0x7EA23Eu  /* u16[8]: main colour of each window skin */
#define window_skin                      0x7EA24Eu  /* u8: which of the eight window skins is chosen, 0 to 7 */
#define skin_backgrounds                 0x7EA24Fu  /* u8[8]: number of the background pattern chosen for each window skin */
#define member_grid_square               0x7EA257u  /* u8[3]: for each character the square of the action grid the cursor was left on, 0 to 15 */
#define saved_map                        0x7EA25Au  /* u16: number of the map the game is saved on and goes on from; $75 in a new game */
#define moved_palettes                   0x7EBE00u  /* u16[256]: all palettes as they are shown while the colours move */
#define object_held_sprites              0x7EC000u  /* u8[96]: the finished sprites of what an object holds: x, y, tile, attributes; an object's own lie at half its record's offset; for a glide the first two bytes of each are whole dots a frame across and down */
#define held_glide_sums                  0x7EC002u  /* u8: for a piece of a held picture: parts of a dot gathered across, then down */
#define held_glide_ways                  0x7EC030u  /* u8: for a piece of a held picture: the whole way across, then down */
#define held_glide_parts                 0x7EC032u  /* u8: for a piece of a held picture: parts of a dot a frame across, then down */
#define object_shot_lists                0x7EC060u  /* u8[96]: behind an object's finished sprites, by kind of effect: the tile lists of a trail's three shots, or three sprites of sparks while a spell's shots leave, or in the first byte how many held pieces glide */
#define held_glide_frames                0x7EC061u  /* u8: how many frames the glide lasts */
#define gather_spark_place               0x7EC06Cu  /* u16: the place those sprites start from, x and y */
#define sprite_palettes_kept             0x7EC600u  /* u16[128]: the colours of the eight sprite palettes, kept to be brought back */
#define ready_speeds                     0x7EC700u  /* u8[112]: four bytes for each of 28 orders of an animation: speed across, down, third speed; $80 leaves one as it is */
#define place_table                      0x7EC800u  /* u8[768]: table of the map's objects, 48 entries of 16 bytes; an entry's first byte is 0 for none, 1 while the object waits to appear, bit 7 set while a record belongs to it */
#define place_record                     0x7EC802u  /* u16: offset of the record of an object in play */
#define place_flags                      0x7EC807u  /* u8: bit 6: the object appears wherever the picture is */
#define place_flag                       0x7EC808u  /* u8: in an entry of the table of the map's objects: number of the event flag that decides whether the object is there */
#define place_flag_range                 0x7EC809u  /* u8: in the same entry: values of that flag for which the object is there, the lowest in the high four bits, the highest in the low four */
#define place_tile_x                     0x7EC80Au  /* u8: place in tiles, across, in the low seven bits */
#define place_tile_y                     0x7EC80Bu  /* u8: place in tiles, down, in the low seven bits */
#define place_looks                      0x7EC80Cu  /* u8: bits 0 to 2 priority, 3 the second plane, 4 and 5 palette, 6 and 7 facing */
#define place_kind                       0x7EC80Du  /* u8: kind of the object; $57 to $7F are bosses */
#define place_event                      0x7EC80Eu  /* u16: entry of the map's list of objects: its event in the low twelve bits */
#define empty_tiles                      0x7ECB00u  /* u8[64]: two tiles of zeros, sent to video memory where an object has no picture */
#define names_and_pack_from_one          0x7ECBFFu  /* u8: the byte before names_and_pack, for a loop that counts from 1 and for the slot before a given one */
#define names_and_pack                   0x7ECC00u  /* u8[36]: names of the three characters, 12 bytes each; the slots of the pack, which lies behind them, are counted from here too */
#define pack_armour                      0x7ECC24u  /* u8[36]: armour in the pack, 12 bytes each for helmets, armour and accessories: number in bits 0 to 5, wearer and one in bits 6 and 7, $FF free, $FE closes a row */
#define pack_items                       0x7ECC48u  /* u8[12]: items in the pack, number in bits 0 to 4, how many in bits 5 to 7, $FF free */
#define weapon_kinds_owned               0x7ECC54u  /* u8[8]: the weapons of each kind the party has, $FF for none */
#define party_money                      0x7ECC6Au  /* u24: the party's money */
#define pad_setups_chosen                0x7ECC6Du  /* u8[3]: each player's controller setup as chosen in the menu; it goes into the saved game */
#define unread_after_pad_setups          0x7ECC70u  /* u8: cleared for a new game; nothing reads it */
#define member_fighting_ways             0x7ECC73u  /* u8[3]: for each character how he fights by himself, from the square of the action grid; the menu keeps the top bit as it is */
#define mana_sword_strength              0x7ECC76u  /* u8: added to the charge of each blow with the Mana Sword */
#define hero_weapon_kept                 0x7ECC77u  /* u8: the first character's weapon while he has the Mana Sword */
#define mana_magic_timers                0x7ECC78u  /* u8[2]: time left of the two Mana Magic spells */
#define action_grid_chosen               0x7ECC7Au  /* u8[3]: for each character the square of the action grid he is set to */
#define hero_charge_wanted               0x7ECC7Du  /* u8[3]: the charge set for each of the three heroes */
#define return_scroll_x                  0x7ECD00u  /* u16: noted for the way back to a map: scroll of the first layer, across */
#define return_scroll_y                  0x7ECD02u  /* u16: the same, down */
#define return_second_scroll_x           0x7ECD04u  /* u16: noted scroll of the second layer, across */
#define return_second_scroll_y           0x7ECD06u  /* u16: noted scroll of the second layer, down */
#define return_map_number                0x7ECD08u  /* u16: noted number of the map */
#define return_plane                     0x7ECD0Au  /* u8: noted plane of the led hero */
#define return_places                    0x7ECD70u  /* u8[144]: noted for the way back to a map, three bytes for each of its objects: tile across, tile down and looks */
#define kept_return                      0x7ECE00u  /* u8[256]: second copy of what is noted from return_scroll_x on, for a way back later */
#define event_flags_from_one             0x7ECEFFu  /* u8: the byte before event_flags, for a loop that counts from 1 */
#define event_flags                      0x7ECF00u  /* u8[256]: values 0 to 15 that tell how far the story has gone */
#define pack_or_money_refusal            0x7ECF0Fu  /* u8: 0 when the last thing got or paid for went through, 1 no room for armour or not enough money, 2 no room for the item */
#define mana_seeds                       0x7ECF90u  /* u8[8]: state of the eight Mana Seeds; 1 counts as Mana power */
#define weapon_levels                    0x7ECFB0u  /* u8[8]: level each kind of weapon has been forged to, one less than shown; a skill can go one above it */
#define weapon_orbs                      0x7ECFB8u  /* u8[8]: orbs found for each kind of weapon, one less than shown; the weapon can be forged up to this level */
#define weapon_orbs_most                 0x7ECFC0u  /* u8[8]: limit of the orbs for each kind of weapon */
#define show_place_flag                  0x7ECFF5u  /* u8: not 0: the boy's place on the map is shown in digits while a ring is open */
#define leftover_call_flag               0x7ECFF6u  /* u8: not 0 would call leftover_call_target when a menu that takes the whole screen ends; nothing sets it */
#define wanderer_rate                    0x7ECFF7u  /* u8: the low four bits say how often a wandering sprite is sent out: 0 none at all, 1 to 15 choose the time between two */
#define frameless_window_flag            0x7ECFF8u  /* u8: not 0 would open windows without a frame and with background pattern 4; nothing sets it */
#define enemy_extra_force                0x7ECFFBu  /* u8: the extra force of enemies; its square is added to a blow */
#define hero_extra_force                 0x7ECFFCu  /* u8: the extra force of the characters; its square is added to a blow */
#define actors_halted                    0x7ECFFFu  /* u8: the last of the story's flags: with bit 0 set the big enemies stand still */
#define missile_kind                     0x7ED000u  /* u8: missile record, 16 bytes each, 64 for an object: 0 free, 1 straight, 2 of two pieces, from 3 on it comes back; the high five bits are frames until it starts */
#define missile_way                      0x7ED001u  /* u8: missile record: 0 up, 1 down, 2 right, 3 left; bit 7 the plane of the map it flies in */
#define missile_x                        0x7ED002u  /* u16: missile record: place on the map, across */
#define missile_y                        0x7ED004u  /* u16: missile record: place on the map, down, its height already taken away */
#define missile_height                   0x7ED006u  /* u8: missile record: height over the ground */
#define missile_lies_time                0x7ED007u  /* u8: missile record: frames for which it still lies where it struck, 0 while it flies */
#define missile_time                     0x7ED008u  /* u8: missile record: time in the air, $FF at the end of its way; it slows down with it */
#define missile_arc                      0x7ED009u  /* u8: missile record: place on its arc, from $80 on it sinks */
#define missile_time_step                0x7ED00Au  /* u8: missile record: what is added to its time and its arc each frame; on the way back its speed */
#define missile_first_height             0x7ED00Bu  /* u8: in a shot's record: height it started with */
#define missile_sprite_shift             0x7ED00Cu  /* u16: missile record: signed shift of its picture, across in the low byte and down in the high one; it is also the place in its sprite */
#define missile_tile                     0x7ED00Eu  /* u16: missile record: tile and attributes of its sprite */
#define second_missile                   0x7ED010u  /* u8[16]: the record of an object's second missile, laid out as the first one from missile_kind on */
#define third_missile                    0x7ED020u  /* u8[16]: the record of an object's third missile, laid out as the first one from missile_kind on */
#define object_second_shape              0x7ED030u  /* u8: second shape number of each object, 64 bytes apart */
#define colour_motion_kind               0x7ED200u  /* u8: in the record of a moving row of colours: kind of motion */
#define colour_motion_back               0x7ED201u  /* u8: in the same record: 1 while the motion goes backward */
#define colour_motion_wait               0x7ED202u  /* u8: in the same record: frames until the next step */
#define colour_motion_pace               0x7ED203u  /* u8: in the same record: frames from one step to the next */
#define colour_motion_row                0x7ED204u  /* u16: in the same record: first colour of the row, as an offset in the palette */
#define colour_motion_step               0x7ED206u  /* u16: in the same record: step the motion is at */
#define colour_motion_sets               0x7ED208u  /* u16: in the same record: address of the sets of 15 colours */
#define colour_motion_ends               0x7ED20Au  /* u8[2]: in the same record: first and last colour of a part that goes round, as offsets */
#define colour_motion_length             0x7ED20Cu  /* u8: in the same record: length of that part */
#define colour_motion_mixed              0x7ED300u  /* u16[1200]: sets of colours mixed for the motions that swing, 480 bytes each */
#define map_colours                      0x7EDE00u  /* u16[256]: the palette of the map without its motions */
#define sprite_palettes_plain            0x7EDF00u  /* u16[128]: the colours of the sprite palettes as they were loaded */
#define actor_records_from_one           0x7EDFFFu  /* u8: the byte before the actors' records, for a loop that counts from 1 */
#define member_in_use                    0x7EE000u  /* u16: in an actor's record: 1 while the actor is in play */
#define object_state                     0x7EE000u  /* u8: 0 record not in use, bit 7 out of play; the first field of a record of 512 bytes */
#define object_effect_done               0x7EE001u  /* u8: for an enemy whose effect other code looks after: 1 a number is over, 2 a spell is over */
#define object_x                         0x7EE002u  /* u16: place on the map in dots, across */
#define object_y                         0x7EE004u  /* u16: place on the map in dots, down */
#define object_speed_x                   0x7EE006u  /* u8: speed across, bit 7 to the left */
#define object_speed_y                   0x7EE007u  /* u8: speed down, bit 7 upwards */
#define object_rise                      0x7EE008u  /* u8: speed upwards, added to object_lift; negative while it sinks */
#define object_stun                      0x7EE00Au  /* u8: frames until the object can act again */
#define object_plane                     0x7EE00Bu  /* u8: bit 0 which drawing list the object is in */
#define object_new_frame                 0x7EE00Cu  /* u8: not zero when the body has a new frame and what is held must be made anew */
#define object_shake                     0x7EE00Du  /* u8: counts the picture's shaking down in sixteens; bits 0 and 1 the directions */
#define object_look_flags                0x7EE00Eu  /* u8: bit 7 not drawn, 6 the body flickers, 5 what is held flickers, 1 and 0 it trembles */
#define object_hidden                    0x7EE00Fu  /* u8: not zero for an object that is not to act or cast a shadow */
#define object_facing                    0x7EE010u  /* u8: direction the object faces, bit 7 turned over */
#define object_animation                 0x7EE011u  /* u8: number of the animation, bit 7 from the common list */
#define object_frame_time                0x7EE012u  /* u8: frames until the next step of the animation */
#define object_slant                     0x7EE013u  /* u8: walking at a slant: 1 down with right or up with left, $80 the other two */
#define object_unread_word               0x7EE014u  /* u16: in an object's record: cleared with the rest of its movement; nothing reads it */
#define object_script_next               0x7EE016u  /* u16: address in bank D1 of the animation's next step */
#define object_script_start              0x7EE018u  /* u16: address in bank D1 of the animation's first step */
#define hero_charge_step                 0x7EE01Au  /* u8: in a hero's record: step of the weapon's charge, 0 to $2C; while it goes on he creeps */
#define hero_charge_level                0x7EE01Bu  /* u8: in a hero's record: level the weapon's charge has reached so far */
#define object_deed                      0x7EE01Cu  /* u8: in an actor's record: 0 free, $20 strikes, $80 strikes the charged blow */
#define hero_buttons                     0x7EE01Du  /* u8: A, X, L and R as the hero's player holds them; bit 7 the hero runs */
#define hero_unread_number               0x7EE01Eu  /* u8: in a hero's record: set to 8, 4 and 0 for the three heroes; nothing reads it */
#define hero_charge_wait                 0x7EE01Fu  /* u8: in a hero's record: frames until the charge's next step */
#define object_screen_x                  0x7EE020u  /* u16: place on the screen, across */
#define object_screen_y                  0x7EE022u  /* u16: place on the screen, down */
#define object_held_form                 0x7EE024u  /* u8: first byte of the held picture's frame data */
#define object_held_shift                0x7EE025u  /* u8: shift of the held picture for this frame, two signed digits: y, x */
#define object_frame_offset              0x7EE026u  /* u16: number of the body's frame times two */
#define object_flags                     0x7EE028u  /* u8: flags of the animation step, one place up: bits 6 and 7 turn the picture over */
#define object_met_flags                 0x7EE029u  /* u8: bits 0 and 1 stopped across and down by another object, 2 and 3 pushed across and down, 7 it can be pushed */
#define object_frame_list                0x7EE02Au  /* u16: address in bank D1 of the frame list of the object's shape */
#define object_player                    0x7EE02Cu  /* u8: number of the player who leads this hero, from 1; 0 for none */
#define object_blocked                   0x7EE02Du  /* u8: how often a follower could not get on; at 6 a way round is looked for */
#define object_detour_and_hits           0x7EE02Eu  /* u8: for a follower who is stuck, bit 0 the side on which he looks for a way round; for one whose missiles fly, a bit for each opponent they have met */
#define object_set_animation             0x7EE02Fu  /* u8: animation that goes before all others, 0 for none */
#define object_animated                  0x7EE030u  /* u16: facing and animation that are now running, to notice a change */
#define object_leaves_for_good           0x7EE032u  /* u8: 1 for an object that a script called or changed into another: far off the screen it goes and does not come back */
#define object_body_bank                 0x7EE033u  /* u8: bank of the body's frame data */
#define object_place                     0x7EE034u  /* u16: offset of the object's entry in the table of the map's objects */
#define object_pace                      0x7EE036u  /* u8: 0, or how many frames pass between two steps */
#define object_pace_count                0x7EE037u  /* u8: counts those frames */
#define object_unread_byte               0x7EE038u  /* u8: in an object's record: cleared with the rest of its movement; nothing reads it */
#define object_tremble_time              0x7EE039u  /* u8: frames for which the object still trembles */
#define object_pushed_x                  0x7EE03Au  /* u8: speed across at which it is pushed: 1, bit 7 to the left */
#define object_pushed_y                  0x7EE03Bu  /* u8: speed down at which it is pushed: 1, bit 7 upwards */
#define object_place_looks               0x7EE03Cu  /* u8: copy of place_looks */
#define object_place_kind                0x7EE03Du  /* u8: copy of place_kind */
#define object_event                     0x7EE03Eu  /* u16: the object's event in the low twelve bits; bits 12 to 14 how it starts: 1 near, 2 touch, 3 face to face; bit 15 the object can be pushed */
#define object_forced_frame              0x7EE040u  /* u8: frame to show while object_forced_time runs */
#define object_forced_time               0x7EE041u  /* u8: frames for which object_forced_frame is shown */
#define object_event_waits               0x7EE042u  /* u8: 1 while an event that waits for the actors has to wait for this one */
#define object_asleep                    0x7EE043u  /* u8: 1 for an object far off the screen, whose record may be filled with another */
#define object_place_flags               0x7EE044u  /* u8: copy of place_flags: bit 7 its script does not run, bit 6 it does not go to sleep off the screen */
#define object_lift                      0x7EE045u  /* u16: height over the ground that comes on top of object_height */
#define object_colour_pace               0x7EE047u  /* u8: speed of the moving colours: high digit the pause, low digit its count */
#define object_ground                    0x7EE048u  /* u16: last two bytes of the ground of the tile it stands on: what it does in bits 4 to 7, 2 stairs, 3 carries along, 4 sounds, 13 an event */
#define object_tile_calls                0x7EE04Au  /* u8: $80 when a led hero has stepped on a tile that does something */
#define object_tile_new                  0x7EE04Bu  /* u8: tile a led hero has just stepped on */
#define object_tile                      0x7EE04Cu  /* u8: number of the map's tile the object stands on */
#define object_ground_seen               0x7EE04Du  /* u8: first byte of the ground under the object when it was last looked at, to notice a change */
#define object_near_marks                0x7EE04Eu  /* u8: a bit for each hero who is near, and in bits 3 to 5 for each who touches it */
#define object_effect_colours            0x7EE04Fu  /* u8: row of colours in effect_colours for the effect the object is under */
#define object_gaps_first                0x7EE050u  /* u16: gap to the first hero: across, then down, 128 at most */
#define object_sides_first               0x7EE052u  /* u8: side of the first hero: bit 6 he is on the left, bit 7 above */
#define object_gaps_second               0x7EE053u  /* u16: gap to the second hero */
#define object_sides_second              0x7EE055u  /* u8: side of the second hero */
#define object_gaps_third                0x7EE056u  /* u16: gap to the third hero */
#define object_sides_third               0x7EE058u  /* u8: side of the third hero */
#define menu_actor_hit_by                0x7EE059u  /* u8: in an actor's record: a bit for each actor that has hit this one */
#define object_hit_by                    0x7EE059u  /* u8: bits of the actors that struck the first actor */
#define object_strike_marks              0x7EE05Au  /* u8: whom this blow has already hit, a bit each; in the high half whose weapon or second box it has met */
#define object_pusher                    0x7EE05Bu  /* u16: record of the hero who pushes this object */
#define object_steps_away                0x7EE05Du  /* u8: not zero while the animation goes through steps somewhere else and will come back */
#define object_target                    0x7EE05Eu  /* u16: record of the actor this one attacks */
#define object_effect                    0x7EE060u  /* u8: effect the object is under: 0 none, $20 gathers power, $40 a number over the head, $80 casts, $C0 a spell on it, $E0 its shots are flying */
#define object_missiles_fly              0x7EE061u  /* u8: not 0 while the object's missiles are in the air; for an enemy that other code draws also that a number or effect has new tiles to send */
#define object_walk_length               0x7EE062u  /* u8: length of the walk the script ordered */
#define hero_run_and_figure              0x7EE063u  /* u8: in a hero's record: bit 0 he may run while the button is held; the high digit counts how long his recharge figure still stays */
#define object_order_done                0x7EE064u  /* u8: $80 once the script's order is carried out */
#define object_action_list               0x7EE065u  /* u16: address in bank D1 of the hero's own animations for his shape */
#define object_walking                   0x7EE067u  /* u8: $80 while the object walks by its script */
#define object_shape                     0x7EE068u  /* u8: number of the object's shape */
#define object_colours                   0x7EE069u  /* u8: number of the object's colours, 0 for those of its kind */
#define object_held_list                 0x7EE06Au  /* u16: address in bank D4 of the list of held pictures */
#define object_held_tiles                0x7EE06Cu  /* u16: where in work RAM the list of tiles to send for the held picture goes */
#define object_body_tiles                0x7EE06Eu  /* u16: where in work RAM the list of tiles to send for the body goes */
#define object_body_picture              0x7EE070u  /* u16: first of 16 bytes copied from the values of the object's kind: place of the body's tiles in units of 64 bytes in the low ten bits, bank less $D5 in the next three; the rest are object_body_traits */
#define object_body_traits               0x7EE071u  /* u8: bit 7 events of the ground work for the object, 6 it always faces up, 5 it has no walking animation; bits 0 to 4 belong to object_body_picture */
#define object_body_list                 0x7EE072u  /* u16: address of the body's frame list in object_body_bank */
#define object_height                    0x7EE074u  /* u8: height over the ground in the low seven bits, bit 7 has a shadow */
#define object_animation_list            0x7EE075u  /* u16: address in bank D1 of the object's animations, 6 directions each */
#define object_kind_action_list          0x7EE077u  /* u16: address in bank D1 of the animations of the object's kind; a hero has 240 bytes there for each shape */
#define object_frame_list_first          0x7EE07Bu  /* u16: address in bank D1 of the frame list of an enemy's body while it holds the first of its two weapons */
#define object_frame_list_second         0x7EE07Du  /* u16: the same while it holds the second one; in a hero's record the high byte is part of object_shift_list */
#define object_shift_list                0x7EE07Eu  /* u16: address in bank D1 of the held picture's shift for each frame */
#define object_body_source               0x7EE080u  /* u16: base added to the tile numbers of the body's frames */
#define object_body_tile_bank            0x7EE082u  /* u8: bank of the tiles of the body */
#define object_body_pieces               0x7EE083u  /* u8: number of pieces of the body */
#define object_held_pieces               0x7EE084u  /* u8: number of pieces of the held picture */
#define object_charges_alone             0x7EE085u  /* u8: $80 while a hero whom no player leads charges his weapon by himself */
#define object_held_tile                 0x7EE086u  /* u16: first tile and attributes of the held picture */
#define object_flips                     0x7EE088u  /* u8: bits 6 and 7: how the body's frame is turned over */
#define object_shadow_size               0x7EE089u  /* u8: size of the shadow, 0 to 3 */
#define object_body_tile                 0x7EE08Au  /* u16: first tile and attributes of the body */
#define object_player_waits              0x7EE08Cu  /* u8: number of the player who gets this hero back once he can act again */
#define object_held_last_block           0x7EE08Du  /* u8: not 0 asks the vertical blank to send the last two pieces of the held picture by themselves */
#define object_priority                  0x7EE08Eu  /* u8: 0 as in the tile word, else changes the priority bits */
#define object_body_list_made            0x7EE090u  /* u8[48]: the body's pieces: x, y, tile, attributes */
#define object_held_box                  0x7EE0C0u  /* u8[4]: hit box of the held picture: middle across and down from the object's place, with sign, then width and height, 0 for none */
#define object_weapon_size               0x7EE0C2u  /* u8[2]: size of the weapon's box, across and down; 0 for none */
#define object_box_1                     0x7EE0C8u  /* u8[4]: first box of the body: x, y, width, height */
#define object_box_2                     0x7EE0CCu  /* u8[4]: second box of the body: x, y, width, height */
#define object_held_list_made            0x7EE0D0u  /* u8[40]: the held picture's pieces: x, y, tile, attributes */
#define object_colours_at                0x7EE0F8u  /* u16: where in sprite_palettes the 15 colours of the object lie */
#define object_few_colours_at            0x7EE0FAu  /* u16: where in sprite_palettes the five colours of its weapon or effect lie */
#define object_effect_script             0x7EE0FCu  /* u16: address in bank D1 of the next step of the script of the effect the object is under */
#define object_effect_script_start       0x7EE0FEu  /* u16: address the script of flying shots starts over from */
#define palette_cycle_flags              0x7EE100u  /* u8: bit 7 runs, 6 on the way back, 5 turns colours round, 0 back and forth */
#define palette_cycle_first              0x7EE101u  /* u8: first row of the moving colours */
#define palette_cycle_last               0x7EE102u  /* u8: last row of the moving colours */
#define palette_cycle_now                0x7EE103u  /* u8: row of the moving colours shown now; when colours are turned round, the last of them */
#define part_cycle_flags                 0x7EE104u  /* u8: as palette_cycle_flags, for a few colours only */
#define part_cycle_first                 0x7EE105u  /* u8: first set of the few moving colours */
#define part_cycle_last                  0x7EE106u  /* u8: last row of the few moving colours */
#define part_cycle_now                   0x7EE107u  /* u8: row of the few moving colours shown now; when colours are turned round, the last of them */
#define object_spell_waits               0x7EE108u  /* u8: bit 7: a spell has landed on the object and its picture is still to be shown */
#define object_spell_kind                0x7EE109u  /* u8: kind of the spell that has landed */
#define object_spell_number              0x7EE10Au  /* u8: number of the spell that has landed */
#define object_spell_power               0x7EE10Bu  /* u8: power of the spell that has landed; bit 7 it goes to several */
#define object_spell_caster              0x7EE10Cu  /* u16: record of the caster of the spell that has landed */
#define shot_kind                        0x7EE110u  /* u8: first of a spell's three shots, 16 bytes each: 0 none, 1 the whole held picture, 2 and 3 turned the way it flies, 4 the sprites named at $0C */
#define object_cast_power                0x7EE111u  /* u8: power of the spell the object casts; bit 7 it goes to several */
#define shot_heading                     0x7EE112u  /* u8: the way the shot flies, 256 steps a circle */
#define shot_speed                       0x7EE113u  /* u8: speed of the shot; for kind 4 the number of its sprites times four */
#define object_held_motion               0x7EE114u  /* u8: for a picture held or landed: bit 7 its pieces glide, bit 6 it is a chain of pieces that comes out; for a spell's first shot the frames until it leaves */
#define object_chain_next                0x7EE115u  /* u8: in an object's record: how far in the waiting pieces the chain has come, in bytes */
#define object_chain_shown               0x7EE116u  /* u8: in an object's record: how many pieces of the chain are shown */
#define object_chain_left                0x7EE117u  /* u8: in an object's record: how many pieces of the chain are still to come */
#define object_free_x                    0x7EE118u  /* u16: place of a picture that is apart from its object, across */
#define object_free_y                    0x7EE11Au  /* u16: place of a picture that is apart from its object, down */
#define object_free_speed_x              0x7EE11Cu  /* u8: speed across of a picture apart from its object, bit 7 to the left; for a number the pace of its swing, for a first shot parts of a dot left over or, in a trail, where its sprites are */
#define object_free_speed_y              0x7EE11Du  /* u8: speed down of a picture apart from its object, bit 7 upwards; for a number the height of its swing, for a first shot parts of a dot left over */
#define object_free_pause                0x7EE11Eu  /* u8: frames between two moves of a picture apart from its object; for a number the phase of its swing, for a trail the offset of the shot that is set next */
#define object_free_pause_left           0x7EE11Fu  /* u8: counts those frames down; for a number the time left once it has come to rest */
#define second_shot_kind                 0x7EE120u  /* u8: kind of a spell's second shot as in shot_kind, 0 for none */
#define object_used_item                 0x7EE121u  /* u8: number of the item used on the object, looked at when its effect is over; 0 for a spell */
#define second_shot_heading              0x7EE122u  /* u8: way the second shot flies; in a trail a step of its turning; under a spell or an item the object's own object_rise is kept here */
#define second_shot_speed                0x7EE123u  /* u8: speed of the second shot; in a trail its turning step or the number of its sprites times four */
#define second_shot_wait                 0x7EE124u  /* u8: frames until the second shot leaves, in a trail frames of its script; under a spell or an item the object's own part_cycle_last is kept here */
#define second_shot_top_speed            0x7EE125u  /* u8: speed up to which the second shot gains; under a spell or an item the object's own part_cycle_now is kept here */
#define second_shot_target               0x7EE126u  /* u16: record of the second shot's target, bit 15 for none; for a chain of pieces the low byte is which of the ten pieces shown is replaced next */
#define second_shot_x                    0x7EE128u  /* u16: place of the second shot from the caster, across; under a spell or an item the object's own object_deed and object_steps_away are kept here */
#define second_shot_y                    0x7EE12Au  /* u16: place of the second shot from the caster, down; under a spell or an item the object's own object_target is kept here */
#define second_shot_sprites              0x7EE12Cu  /* u16: in a trail where the second shot's sprites are in the list; else parts of a dot left over, across and down */
#define object_part_cycle_kept           0x7EE12Eu  /* u16: the object's own part_cycle_flags and part_cycle_first while it is under a spell or an item */
#define third_shot_kind                  0x7EE130u  /* u8: kind of a spell's third shot as in shot_kind, 0 for none */
#define third_shot_heading               0x7EE132u  /* u8: way the third shot flies; in a trail a step of its turning */
#define third_shot_speed                 0x7EE133u  /* u8: speed of the third shot; in a trail its turning step or the number of its sprites times four */
#define third_shot_wait                  0x7EE134u  /* u8: frames until the third shot leaves; under a spell or an item the object's own object_speed_x is kept here */
#define third_shot_top_speed             0x7EE135u  /* u8: speed up to which the third shot gains; under a spell or an item the object's own object_speed_y is kept here */
#define third_shot_target                0x7EE136u  /* u16: record of the third shot's target, bit 15 for none */
#define third_shot_x                     0x7EE138u  /* u16: place of the third shot from the caster, across */
#define third_shot_y                     0x7EE13Au  /* u16: place of the third shot from the caster, down */
#define third_shot_sprites               0x7EE13Cu  /* u16: in a trail where the third shot's sprites are in the list; else parts of a dot left over, across and down */
#define object_order                     0x7EE140u  /* u8: order the object's script gave last: 1 stand, 2 strike, 4 vanish, $40 pose, $44 pose and cast, $C0 sound, $C1 walk */
#define object_order_values              0x7EE141u  /* u8[3]: what belongs to that order: a pose, a kind or a sound; for a walk the sides, the animation and the length */
#define actor_script_returns             0x7EE14Fu  /* u8: in an actor's record: how many returns its script has stacked */
#define menu_actor_spell                 0x7EE170u  /* u8: in an actor's record: the spell it casts */
#define object_cast_spell                0x7EE170u  /* u8: number of the spell the object casts */
#define actor_spell_level                0x7EE171u  /* u8: in an actor's record: level its spell is cast with, 0 to 8 */
#define actor_spell_reached              0x7EE172u  /* u8[3]: in an actor's record: numbers of those its spell has already worked on, $FF for a free place */
#define actor_show_number                0x7EE175u  /* u8: in an actor's record: how the waiting number is shown: $D0 damage, $D8 healing, $E0 magic points lost, $E8 magic points given, 0 for none */
#define object_spell_target_count        0x7EE176u  /* u8: in an actor's record: how many its spell is shared among */
#define actor_spell_spirit               0x7EE177u  /* u8: in a character's record: number of the spirit whose magic it uses */
#define actor_spell_targets              0x7EE178u  /* u8[3]: in an actor's record: whom its spell goes to, in the low three bits 1 for the first record, 0 for nobody */
#define actor_number                     0x7EE17Bu  /* u16: in an actor's record: the number to show over its head */
#define actor_next_level_at              0x7EE17Du  /* u24: in a character's record: experience the next level takes */
#define member_kind                      0x7EE180u  /* u8: in an actor's record: what it is; $F9 and up a chest */
#define object_body_kind                 0x7EE180u  /* u8: kind of the object, by which its body, its script and its values are chosen: $80 to $82 the heroes, below them monsters */
#define actor_level                      0x7EE181u  /* u8: in an actor's record: level less one; one that waits for a spell gets the spell's number here */
#define object_hit_points                0x7EE182u  /* u16: hit points now */
#define object_hit_points_most           0x7EE184u  /* u16: hit points when unhurt */
#define object_magic_points              0x7EE186u  /* u8: magic points now */
#define object_magic_points_most         0x7EE187u  /* u8: magic points when none are spent */
#define actor_strength                   0x7EE188u  /* u8: in an actor's record: strength, 1 to 99 */
#define actor_agility                    0x7EE189u  /* u8: in an actor's record: agility */
#define actor_constitution               0x7EE18Au  /* u8: in an actor's record: constitution */
#define actor_intelligence               0x7EE18Bu  /* u8: in an actor's record: intelligence */
#define actor_wisdom                     0x7EE18Cu  /* u8: in an actor's record: wisdom */
#define actor_experience                 0x7EE18Du  /* u24: in a character's record his experience, in an enemy's what it is worth */
#define actor_condition_now              0x7EE190u  /* u16: in an actor's record: ailments; bit 15 dead */
#define actor_family                     0x7EE192u  /* u8: in an enemy's record: what kind of being it is; bit 5 the undead, bit 6 one that turns the draining of magic points round */
#define actor_elements                   0x7EE193u  /* u8: in an enemy's record: its own elements, which it resists */
#define actor_weapon_against             0x7EE194u  /* u8: in an actor's record: kinds of being its weapon is made against; no record has them on the other side, so it does nothing */
#define actor_weapon_elements            0x7EE195u  /* u8: in an actor's record: elements of its blows in bits 0 to 5; bit 6 drains hit points, bit 7 the Mana Sword */
#define actor_critical                   0x7EE196u  /* u8: in an actor's record: chance of a critical hit, in 256 */
#define actor_hit_percent                0x7EE197u  /* u8: in an actor's record: hit percentage */
#define actor_attack                     0x7EE198u  /* u8: in an actor's record: attack, weapon and strength together */
#define actor_weapon_ailments            0x7EE199u  /* u16: in an actor's record: ailments its weapon can give */
#define actor_charge                     0x7EE19Bu  /* u8: in an actor's record: charge level of its blow */
#define actor_weapon_skill               0x7EE19Cu  /* u8: in a character's record: skill level with the weapon in hand */
#define actor_weapon_magic_left          0x7EE19Du  /* u8: in an actor's record: blows for which the magic on its weapon lasts */
#define actor_condition_before           0x7EE19Eu  /* u16: in an actor's record: the ailments at the last turn */
#define actor_weak_elements              0x7EE1A0u  /* u16: in an actor's record: elements that hurt it twice as much, in the high byte */
#define actor_resisted_elements          0x7EE1A2u  /* u16: in an actor's record: elements that hurt it half as much, in the high byte */
#define actor_evade_percent              0x7EE1A4u  /* u8: in an actor's record: evade percentage */
#define actor_defence                    0x7EE1A5u  /* u16: in an actor's record: defence against blows */
#define actor_magic_evade_percent        0x7EE1A7u  /* u8: in an actor's record: evade percentage against magic */
#define actor_magic_defence              0x7EE1A8u  /* u16: in an actor's record: defence against magic */
#define actor_guarded_ailments           0x7EE1AAu  /* u16: in an actor's record: ailments that cannot take hold */
#define menu_actor_targets               0x7EE1ACu  /* u8[2]: in an actor's record: numbers of the two actors it turns to, $FF for none */
#define object_target_number             0x7EE1ACu  /* u8: number of the actor to turn on, in the low four bits */
#define actor_weapon_magic               0x7EE1AEu  /* u8: in an actor's record: magic on its weapon; the high half counts sure critical hits, the low half adds strength */
#define actor_blow_sound                 0x7EE1AFu  /* u8: in an actor's record: sound of the blow it was dealt */
#define actor_magic                      0x7EE1B0u  /* u8: in an actor's record: magic on it, two bits for each of four kinds */
#define actor_shields                    0x7EE1B1u  /* u8: in an actor's record: 4 a cure was tried, 8 fell dead, 16 a barrier that takes damage, 32 has a marked place, 64 a wall against spells */
#define actor_ailment_timers             0x7EE1B2u  /* u8[5]: in an actor's record: time left of the ailments, one for each group */
#define actor_attack_magic_time          0x7EE1B7u  /* u8: in an actor's record: time left of the magic on its attack */
#define actor_wall_count                 0x7EE1B8u  /* u8: in an actor's record: how many spells the wall around it still throws back */
#define actor_look_timer                 0x7EE1B9u  /* u8: in an actor's record: counted down each turn; at its end a dead character's look becomes $F1 */
#define actor_hit_magic_time             0x7EE1BAu  /* u8: in an actor's record: time left of the magic on its hit percentage */
#define actor_evade_magic_time           0x7EE1BBu  /* u8: in an actor's record: time left of the magic on its evade percentage */
#define actor_defence_magic_time         0x7EE1BCu  /* u8: in an actor's record: time left of the magic on its defence */
#define actor_wall_points                0x7EE1BDu  /* u16: in an actor's record: damage the wall around it can still take */
#define actor_wall_strength              0x7EE1BFu  /* u8: in an actor's record: what the wall around it takes off a blow */
#define actor_weapon_skills              0x7EE1C0u  /* u8[4]: in a character's record: skill level with each weapon, half a byte each, even ones in the high half */
#define actor_magic_skills               0x7EE1C4u  /* u8[4]: in a character's record: skill level with each spirit, half a byte each, even ones in the high half; an enemy's one level in the first byte */
#define actor_chest_outcome              0x7EE1C8u  /* u8: in a chest's record: what happens when it is opened */
#define actor_money                      0x7EE1C8u  /* u16: in an enemy's record: money it is worth; in a chest's the low byte is what happens when it is opened */
#define actor_drop_weapon                0x7EE1C9u  /* u8: in a chest's record: the weapon whose orb it holds */
#define actor_drop_number                0x7EE1CAu  /* u8: in a chest's record: number of its drop record */
#define actor_chest_chance               0x7EE1CEu  /* u8: in an enemy's record: chance in 64 of leaving a chest; bit 6 always */
#define actor_chest_effect               0x7EE1CFu  /* u8: in an enemy's record: what the chest does, plus 1; 0 leaves it to chance */
#define actor_weapon_skill_points        0x7EE1D0u  /* u8[8]: in a character's record: points towards the next skill level with each weapon */
#define actor_magic_skill_points         0x7EE1D8u  /* u8[8]: in a character's record: points towards the next skill level with each spirit */
#define actor_armour                     0x7EE1E0u  /* u8[3]: in a character's record: numbers of the three pieces of armour */
#define actor_weapon_in_hand             0x7EE1E3u  /* u16: kind of the object in the low byte */
#define actor_weapon_type                0x7EE1E4u  /* u8: in an actor's record: which of the eight kinds of weapon is in hand; bit 7 for an enemy that holds its second one */
#define actor_act                        0x7EE1E5u  /* u8: in an actor's record: act that waits to be done, $FF for none */
#define actor_extra_force                0x7EE1E6u  /* u8: in an actor's record: its square is added to a blow at full strength */
#define actor_name                       0x7EE1E7u  /* u8: number of the actor's name; $80 to $82 are the party */
#define actor_first_weapon               0x7EE1E8u  /* u8: in an actor's record: number of its weapon, or of the first of the two an enemy can hold */
#define actor_second_weapon              0x7EE1E9u  /* u8: in an actor's record: number of what it holds when the top bit of $E1E4 is set */
#define actor_killer                     0x7EE1ECu  /* u8: in an actor's record: number of the one who gets the reward for it, $0F for none */
#define actor_recharge                   0x7EE1EDu  /* u8: in an actor's record: time until the weapon has its full strength again */
#define object_recharge                  0x7EE1EDu  /* u8: counts down while a hero's weapon recharges */
#define actor_condition_in_force         0x7EE1EEu  /* u16: in an actor's record: the ailments that were last put into force */
#define actor_attacker                   0x7EE1F0u  /* u8: in an actor's record: number of the one who hit it last, $FF for none; for one who opens a chest the chest's number */
#define actor_damage                     0x7EE1F1u  /* u16: in an actor's record: damage still to be worked in */
#define actor_healing                    0x7EE1F3u  /* u16: in an actor's record: hit points still to be given */
#define actor_magic_loss                 0x7EE1F5u  /* u8: in an actor's record: magic points still to be taken */
#define actor_magic_gain                 0x7EE1F6u  /* u8: in an actor's record: magic points still to be given */
#define actor_ailment_chance             0x7EE1F7u  /* u8: in an actor's record: chance in 100 that its weapon's ailments take hold */
#define actor_rest                       0x7EE1F8u  /* u8: in an actor's record: turns for which nothing is worked in */
#define actor_changes                    0x7EE1FAu  /* u8: in an actor's record: 1 values or shape, 2 ailments, 4 look have changed */
#define actor_marks                      0x7EE1FBu  /* u8: in an actor's record: 1 a special enemy, 2 acted on, 4 at a chest, 8 the sprite code is to be told, 16 waits for a spell, 64 its death ends the fight, 128 a character */
#define actor_effect_turns               0x7EE1FCu  /* u8: in an actor's record: turns for which object_effect has been $20; at 64 that effect is ended */
#define actor_magic_forces               0x7EE1FDu  /* u8[2]: in an enemy's record: strength of its spells, first those by intelligence, then those by wisdom */
#define girl_state                       0x7EE200u  /* u8: the girl's record: 0 not in use, bit 7 out of play */
#define girl_x                           0x7EE202u  /* u16: the girl's record: place on the map in dots, across */
#define girl_y                           0x7EE204u  /* u16: the girl's record: place on the map in dots, down */
#define girl_speed_x                     0x7EE206u  /* u8: the girl's record: speed across, bit 7 to the left */
#define girl_speed_y                     0x7EE207u  /* u8: the girl's record: speed down, bit 7 upwards */
#define girl_rise                        0x7EE208u  /* u8: the girl's record: speed upwards */
#define girl_stun                        0x7EE20Au  /* u8: the girl's record: frames until the hero can act again */
#define girl_plane                       0x7EE20Bu  /* u8: the girl's record: bits that say in which drawing list the hero is and on which layer of the map */
#define girl_look_flags                  0x7EE20Eu  /* u8: the girl's record: bit 7 not drawn, the others flicker and tremble */
#define girl_hidden                      0x7EE20Fu  /* u8: the girl's record: not zero while the hero is not to act or cast a shadow */
#define girl_facing                      0x7EE210u  /* u8: the girl's record: direction the hero faces, bit 7 turned over */
#define girl_buttons                     0x7EE21Du  /* u8: the girl's record: A, X, L and R as the hero's player holds them; bit 7 the hero runs */
#define girl_unread_number               0x7EE21Eu  /* u8: the girl's record: set to 4 when a map is entered; nothing reads it */
#define girl_screen_y                    0x7EE222u  /* u16: the girl's record: place on the screen, down */
#define girl_player                      0x7EE22Cu  /* u8: the girl's record: bit of the player who leads this hero: 1, 2 or 4; 0 for none */
#define girl_forced_frame                0x7EE240u  /* u8: the girl's record: frame that is shown while a forced one is asked for; for the flight without the creature the next frame to be made */
#define girl_tile_calls                  0x7EE24Au  /* u8: the girl's record: $80 when this hero, led by a player, has stepped on a tile that does something */
#define girl_gaps_second                 0x7EE253u  /* u16: the girl's record: the hero record's field for the gap to the second hero; by a fault an enemy looking for a target reads it one record behind his own */
#define girl_hit_by                      0x7EE259u  /* u8: bits of the actors that struck the second character */
#define girl_walking                     0x7EE267u  /* u8: the girl's record: $80 while the hero walks by a script */
#define girl_held_tiles                  0x7EE26Cu  /* u16: the girl's record: where in work RAM the list of tiles to send for the held picture goes */
#define girl_body_tiles                  0x7EE26Eu  /* u16: the girl's record: where in work RAM the list of tiles to send for the body goes */
#define girl_body_tile_bank              0x7EE282u  /* u8: the girl's record: bank of the tiles of the body */
#define girl_body_pieces                 0x7EE283u  /* u8: the girl's record: number of pieces of the body */
#define girl_held_pieces                 0x7EE284u  /* u8: the girl's record: number of pieces of the held picture */
#define girl_charges_alone               0x7EE285u  /* u8: the girl's record: not zero while the hero, led by nobody, is to charge the weapon */
#define girl_held_tile                   0x7EE286u  /* u16: the girl's record: first tile and attributes of the held picture */
#define girl_body_tile                   0x7EE28Au  /* u16: the girl's record: first tile and attributes of the body */
#define girl_held_last_block             0x7EE28Du  /* u8: the girl's record: not 0 asks the vertical blank to send pieces 9 and 10 of the held picture by themselves */
#define girl_priority                    0x7EE28Eu  /* u8: the girl's record: 0 as in the tile word, else changes the priority bits */
#define girl_body_list_made              0x7EE290u  /* u8[48]: the girl's record: the body's pieces: x, y, tile, attributes */
#define girl_colours_at                  0x7EE2F8u  /* u16: the girl's record: where in sprite_palettes the 15 colours of the hero lie */
#define girl_few_colours_at              0x7EE2FAu  /* u16: the girl's record: where in sprite_palettes the five colours of the weapon or effect lie */
#define girl_body_kind                   0x7EE380u  /* u8: the girl's record: kind of the hero, $80 to $82 for the three themselves; it chooses the icon in the status line */
#define girl_hit_points                  0x7EE382u  /* u16: the girl's record: hit points left */
#define girl_hit_points_most             0x7EE384u  /* u16: the girl's record: the most hit points */
#define girl_magic_points                0x7EE386u  /* u8: the girl's record: magic points left */
#define girl_magic_points_most           0x7EE387u  /* u8: the girl's record: the most magic points */
#define girl_condition                   0x7EE390u  /* u16: the girl's record: ailments; bit 15 dead */
#define girl_spells                      0x7EE3C8u  /* u8[8]: the girl's spells of each element, bits 3 to 5 */
#define girl_name_number                 0x7EE3E7u  /* u8: the girl's record: number of her name, always $81 */
#define sprite_child_state               0x7EE400u  /* u8: the sprite child's record: 0 not in use, bit 7 out of play */
#define sprite_child_x                   0x7EE402u  /* u16: the sprite child's record: place on the map in dots, across */
#define sprite_child_y                   0x7EE404u  /* u16: the sprite child's record: place on the map in dots, down */
#define sprite_child_speed_x             0x7EE406u  /* u8: the sprite child's record: speed across, bit 7 to the left */
#define sprite_child_speed_y             0x7EE407u  /* u8: the sprite child's record: speed down, bit 7 upwards */
#define sprite_child_rise                0x7EE408u  /* u8: the sprite child's record: speed upwards */
#define sprite_child_stun                0x7EE40Au  /* u8: the sprite child's record: frames until the hero can act again */
#define sprite_child_plane               0x7EE40Bu  /* u8: the sprite child's record: bits that say in which drawing list the hero is and on which layer of the map */
#define sprite_child_look_flags          0x7EE40Eu  /* u8: the sprite child's record: bit 7 not drawn, the others flicker and tremble */
#define sprite_child_hidden              0x7EE40Fu  /* u8: the sprite child's record: not zero while the hero is not to act or cast a shadow */
#define sprite_child_facing              0x7EE410u  /* u8: the sprite child's record: direction the hero faces, bit 7 turned over */
#define sprite_child_buttons             0x7EE41Du  /* u8: the sprite child's record: A, X, L and R as the hero's player holds them; bit 7 the hero runs */
#define sprite_child_unread_number       0x7EE41Eu  /* u8: the sprite child's record: set to 0 when a map is entered; nothing reads it */
#define sprite_child_screen_y            0x7EE422u  /* u16: the sprite child's record: place on the screen, down */
#define sprite_child_player              0x7EE42Cu  /* u8: the sprite child's record: bit of the player who leads this hero: 1, 2 or 4; 0 for none */
#define sprite_child_forced_frame        0x7EE440u  /* u8: the sprite child's record: frame that is shown while a forced one is asked for; for the flight without the creature the next frame to be made */
#define sprite_child_tile_calls          0x7EE44Au  /* u8: the sprite child's record: $80 when this hero, led by a player, has stepped on a tile that does something */
#define sprite_child_gaps_third          0x7EE456u  /* u16: the sprite child's record: the hero record's field for the gap to the third hero; by a fault an enemy looking for a target reads it two records behind his own */
#define sprite_child_hit_by              0x7EE459u  /* u8: bits of the actors that struck the third character */
#define sprite_child_walking             0x7EE467u  /* u8: the sprite child's record: $80 while the hero walks by a script */
#define sprite_child_held_tiles          0x7EE46Cu  /* u16: the sprite child's record: where in work RAM the list of tiles to send for the held picture goes */
#define sprite_child_body_tiles          0x7EE46Eu  /* u16: the sprite child's record: where in work RAM the list of tiles to send for the body goes */
#define sprite_child_body_tile_bank      0x7EE482u  /* u8: the sprite child's record: bank of the tiles of the body */
#define sprite_child_body_pieces         0x7EE483u  /* u8: the sprite child's record: number of pieces of the body */
#define sprite_child_held_pieces         0x7EE484u  /* u8: the sprite child's record: number of pieces of the held picture */
#define sprite_child_charges_alone       0x7EE485u  /* u8: the sprite child's record: not zero while the hero, led by nobody, is to charge the weapon */
#define sprite_child_held_tile           0x7EE486u  /* u16: the sprite child's record: first tile and attributes of the held picture */
#define sprite_child_body_tile           0x7EE48Au  /* u16: the sprite child's record: first tile and attributes of the body */
#define sprite_child_held_last_block     0x7EE48Du  /* u8: the sprite child's record: not 0 asks the vertical blank to send pieces 9 and 10 of the held picture by themselves */
#define sprite_child_priority            0x7EE48Eu  /* u8: the sprite child's record: 0 as in the tile word, else changes the priority bits */
#define sprite_child_body_list_made      0x7EE490u  /* u8[48]: the sprite child's record: the body's pieces: x, y, tile, attributes */
#define sprite_child_colours_at          0x7EE4F8u  /* u16: the sprite child's record: where in sprite_palettes the 15 colours of the hero lie */
#define sprite_child_few_colours_at      0x7EE4FAu  /* u16: the sprite child's record: where in sprite_palettes the five colours of the weapon or effect lie */
#define sprite_child_body_kind           0x7EE580u  /* u8: the sprite child's record: kind of the hero, $80 to $82 for the three themselves; it chooses the icon in the status line */
#define sprite_child_hit_points          0x7EE582u  /* u16: the sprite child's record: hit points left */
#define sprite_child_hit_points_most     0x7EE584u  /* u16: the sprite child's record: the most hit points */
#define sprite_magic_points              0x7EE586u  /* u8: the sprite child's record: magic points left */
#define sprite_magic_points_most         0x7EE587u  /* u8: the sprite child's record: the most magic points */
#define sprite_child_condition           0x7EE590u  /* u16: the sprite child's record: ailments; bit 15 dead */
#define sprite_spells                    0x7EE5C8u  /* u8[8]: the sprite child's spells of each element, bits 0 to 2 */
#define sprite_child_name_number         0x7EE5E7u  /* u8: the sprite child's record: number of its name, always $82 */
#define first_enemy_state                0x7EE600u  /* u8: first record behind the heroes, an enemy or a person: 0 not in use, bit 7 out of play */
#define first_enemy_effect_done          0x7EE601u  /* u8: first record behind the heroes, an enemy or a person: 1 a number is over, 2 a spell is over; also the start for reading the second byte of a pair of gaps */
#define first_enemy_held_tiles           0x7EE66Cu  /* u16: first record behind the heroes, an enemy or a person: where in work RAM the list of tiles to send for the held picture goes */
#define first_enemy_body_tiles           0x7EE66Eu  /* u16: first record behind the heroes, an enemy or a person: where in work RAM the list of tiles to send for the body goes */
#define first_enemy_body_tile_bank       0x7EE682u  /* u8: first record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define first_enemy_body_pieces          0x7EE683u  /* u8: first record behind the heroes, an enemy or a person: number of pieces of the body */
#define first_enemy_held_pieces          0x7EE684u  /* u8: first record behind the heroes, an enemy or a person: number of pieces of the held picture */
#define first_enemy_held_tile            0x7EE686u  /* u16: first record behind the heroes, an enemy or a person: first tile and attributes of the held picture */
#define first_enemy_body_tile            0x7EE68Au  /* u16: first record behind the heroes, an enemy or a person: first tile and attributes of the body */
#define first_enemy_held_last_block      0x7EE68Du  /* u8: first record behind the heroes, an enemy or a person: not 0 asks the vertical blank to send pieces 9 and 10 of the held picture by themselves */
#define first_enemy_own_word             0x7EE6B6u  /* u16: a word the first enemy keeps for itself; 0 picks the other mode 7 picture */
#define first_enemy_colours_at           0x7EE6F8u  /* u16: first record behind the heroes, an enemy or a person: where in sprite_palettes the 15 colours of the object lie */
#define first_enemy_few_colours_at       0x7EE6FAu  /* u16: first record behind the heroes, an enemy or a person: where in sprite_palettes the five colours of its weapon or effect lie */
#define flight_hero_pieces               0x7EE700u  /* u8[192]: for the flight without the creature: four rounds of the three heroes' frames, 16 bytes each */
#define object_count_or_ground           0x7EE800u  /* u8[1024]: while a map is set up the first byte is the number of objects in its list; in a flight dots of 16 tiles of the ground that can take the place of flight_ground_shown; else the second record behind the heroes, whose first byte is its state */
#define second_enemy_in_use              0x7EE800u  /* u16: 1 while the second enemy is in play */
#define map_object_list                  0x7EE802u  /* u24: address of the map's list of objects, 8 bytes each */
#define second_enemy_body_tile_bank      0x7EE882u  /* u8: second record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define second_enemy_body_pieces         0x7EE883u  /* u8: second record behind the heroes, an enemy or a person: number of pieces of the body */
#define second_enemy_held_pieces         0x7EE884u  /* u8: second record behind the heroes, an enemy or a person: number of pieces of the held picture */
#define second_enemy_held_last_block     0x7EE88Du  /* u8: second record behind the heroes, an enemy or a person: not 0 asks the vertical blank to send pieces 9 and 10 of the held picture by themselves */
#define second_enemy_conditions          0x7EE990u  /* u16: second enemy's conditions */
#define third_enemy_in_use               0x7EEA00u  /* u16: 1 while the third enemy is in play */
#define third_enemy_state                0x7EEA00u  /* u8: third record behind the heroes, an enemy or a person: 0 not in use, bit 7 out of play */
#define third_enemy_body_tile_bank       0x7EEA82u  /* u8: third record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define third_enemy_body_pieces          0x7EEA83u  /* u8: third record behind the heroes, an enemy or a person: number of pieces of the body */
#define third_enemy_held_pieces          0x7EEA84u  /* u8: third record behind the heroes, an enemy or a person: number of pieces of the held picture */
#define third_enemy_held_last_block      0x7EEA8Du  /* u8: third record behind the heroes, an enemy or a person: not 0 asks the vertical blank to send pieces 9 and 10 of the held picture by themselves */
#define third_enemy_conditions           0x7EEB90u  /* u16: third enemy's conditions */
#define flight_ground_shown              0x7EEC00u  /* u8[1024]: dots of the 16 tiles of the ground that are shown */
#define fourth_enemy_body_tile_bank      0x7EEC82u  /* u8: fourth record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define fourth_enemy_body_pieces         0x7EEC83u  /* u8: fourth record behind the heroes, an enemy or a person: number of pieces of the body */
#define fifth_actor_in_use               0x7EEE00u  /* u16: 1 while the fifth of the enemies' records is in play */
#define fifth_enemy_body_tile_bank       0x7EEE82u  /* u8: fifth record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define fifth_enemy_body_pieces          0x7EEE83u  /* u8: fifth record behind the heroes, an enemy or a person: number of pieces of the body */
#define fifth_actor_routine              0x7EEE8Eu  /* u16: routine that runs the fifth of the enemies' records */
#define band_window_table                0x7EEF00u  /* u8: line table of the window's edges for the band across the screen */
#define band_mode_table                  0x7EEF20u  /* u16[3]: line table of the background mode for the band across the screen */
#define band_window_edges                0x7EEF80u  /* u8[128]: left and right edge of the window for each line of the band */
#define flight_moving_pictures           0x7EF000u  /* u8[4096]: dots of the 64 tiles of the ground that move */
#define sixth_actor_in_use               0x7EF000u  /* u16: 1 while the sixth of the enemies' records is in play */
#define light_ring_table                 0x7EF018u  /* u8: line table of the round of light, with pointers to light_ring_edges */
#define light_ring_edges                 0x7EF020u  /* u8[448]: left and right edge of the round of light for each line, as shown */
#define sixth_enemy_body_tile_bank       0x7EF082u  /* u8: sixth record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define sixth_enemy_body_pieces          0x7EF083u  /* u8: sixth record behind the heroes, an enemy or a person: number of pieces of the body */
#define sixth_actor_routine              0x7EF08Eu  /* u16: routine that runs the sixth of the enemies' records */
#define light_ring_next_edges            0x7EF220u  /* u8[512]: the same as they are worked out for the next frame */
#define seventh_enemy_body_tile_bank     0x7EF282u  /* u8: seventh record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define seventh_enemy_body_pieces        0x7EF283u  /* u8: seventh record behind the heroes, an enemy or a person: number of pieces of the body */
#define eighth_enemy_body_tile_bank      0x7EF482u  /* u8: eighth record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define eighth_enemy_body_pieces         0x7EF483u  /* u8: eighth record behind the heroes, an enemy or a person: number of pieces of the body */
#define arm_link_history                 0x7EF500u  /* u16[256]: two arms on chains: place of each of 4 links in the last 16 frames, across and down; $200 bytes an arm */
#define light_ring_widths                0x7EF500u  /* u8[224]: half the width of the round of light for each line from its middle */
#define spark_distance                   0x7EF640u  /* u8: spark record, 8 bytes each: how far it flies */
#define spark_time                       0x7EF641u  /* u8: spark record: how far it is on its way */
#define spark_speed                      0x7EF642u  /* u8: spark record: added to its time each frame */
#define spark_direction                  0x7EF643u  /* u8: spark record: its direction in 256 parts of a circle */
#define spark_picture_time               0x7EF645u  /* u8: spark record: time of its picture */
#define spark_tile                       0x7EF646u  /* u16: spark record: tile and look of its sprite */
#define ninth_enemy_body_tile_bank       0x7EF682u  /* u8: ninth record behind the heroes, an enemy or a person: bank of the tiles of the body */
#define ninth_enemy_body_pieces          0x7EF683u  /* u8: ninth record behind the heroes, an enemy or a person: number of pieces of the body */
#define circle_table                     0x7EF700u  /* u8[256]: half the width of a circle at each height, 255 for the whole */
#define actor_piece_lists                0x7EF800u  /* u8[1152]: sprite pieces of the nine enemy records, 128 bytes each: their number, then across, down and a tile word for each */
#define message_queue                    0x7EFE00u  /* u8[360]: twelve places of 30 bytes: time to stay, then the text; an ailment's message has the record at 16 and the status at 18 */
#define marked_places                    0x7EFF86u  /* u16[6]: for each character the place across and down that was marked */
#define burst_dot_x                      0x7F0000u  /* u16: dot of a burst, 8 bytes each: its place across */
#define map_fields                       0x7F0000u  /* u8[16384]: 128 rows of 128 tile numbers: the first layer of a map, or the piece of the world under a flight; the globe's picture; the flat map makes four tiles at a time here */
#define title_record_head                0x7F0000u  /* u8[16]: the first 16 bytes of whatever record in bank 7F is worked on: a sprite, a transfer, a thread, a message, a pad, a register's value; each file lists its own fields */
#define burst_dot_y                      0x7F0002u  /* u16: dot of a burst: its place down */
#define burst_dot_speed_x                0x7F0004u  /* u16: dot of a burst: its speed across */
#define burst_dot_speed_y                0x7F0006u  /* u16: dot of a burst: its speed down */
#define title_sends_at_once              0x7F0010u  /* u16: not 0 while the title program is set up: transfers are made at once instead of in the vertical blank */
#define title_panel_frame                0x7F0012u  /* u16: in what the thread of the layer 3 panel keeps: which of the four frames is shown */
#define title_panel_delay                0x7F0014u  /* u16: in what the thread of the layer 3 panel keeps: frames until the next one is shown */
#define title_tile_groups                0x7F0016u  /* u16: address of the eight tile groups' records, 8 bytes each */
#define title_color_scratch              0x7F0018u  /* u16: address of 52 bytes in which distances between colors are made */
#define title_scenery_colors             0x7F001Au  /* u16: address of the scenery's 232 colors, 4 bytes each: red, green, blue */
#define title_scenery_color_words        0x7F001Cu  /* u16: address of the same colors as words, until they are sent */
#define title_area_number_1              0x7F001Eu  /* s16: a signed number noted down with the screen's size, not used */
#define title_area_number_2              0x7F0020u  /* s16: a second one, not used */
#define title_area_height                0x7F0022u  /* u16: 224, the screen's height, not used */
#define title_area_width                 0x7F0024u  /* u16: 256, the screen's width, not used */
#define title_area_byte_1                0x7F0026u  /* u8: set to 0 and not used */
#define title_area_memory                0x7F0030u  /* u16: address of 32 bytes that are taken and never used */
#define title_fixed_color_value          0x7F0032u  /* u8: in the title program's copy of the screen registers: the value of $2132 */
#define title_area_byte_2                0x7F0034u  /* u8: set to 0 and not used */
#define title_text_scroll_transfer       0x7F003Au  /* u16: the transfer, line by line, of the prologue's scroll */
#define title_text_edge_transfer         0x7F003Cu  /* u16: the one of the window's right edge */
#define title_text_layers_transfer       0x7F003Eu  /* u16: the one of the layers on the sub screen */
#define title_text_numbers_transfer      0x7F0040u  /* u16: the one of the number of the color to be set */
#define title_text_colors_1              0x7F0042u  /* u16: address of the table, line by line, of the text's first color; its transfer is in the next word */
#define title_text_colors_1_transfer     0x7F0044u  /* u16: the transfer of that table */
#define title_text_colors_2              0x7F0046u  /* u16: the table of the second color */
#define title_text_colors_2_transfer     0x7F0048u  /* u16: the transfer of that table */
#define title_text_colors_3              0x7F004Au  /* u16: the table of the third color */
#define title_text_colors_3_transfer     0x7F004Cu  /* u16: the transfer of that table */
#define title_text_colors_4              0x7F004Eu  /* u16: the table of a fourth color, which nothing makes */
#define title_text_edges                 0x7F0052u  /* u16: address of the table, line by line, of the window's right edge */
#define title_text_layers                0x7F0054u  /* u16: address of the table, line by line, of the layers on the sub screen */
#define title_scroll_lines_1             0x7F0056u  /* u8: the prologue's scroll table: lines in the first group, not scrolled */
#define title_scroll_1                   0x7F0057u  /* u16: scroll of the first group */
#define title_scroll_lines_2             0x7F0059u  /* u8: lines in the second group, not scrolled */
#define title_scroll_2                   0x7F005Au  /* u16: scroll of the second group */
#define title_scroll_lines_3             0x7F005Cu  /* u8: lines in the third group, where the text rolls */
#define title_scroll_3                   0x7F005Du  /* u16: scroll of the prologue's text */
#define title_scroll_lines_4             0x7F005Fu  /* u8: lines in the last group, which holds for the rest of the screen */
#define title_scroll_4                   0x7F0060u  /* u16: scroll of the last group */
#define title_scroll_end                 0x7F0062u  /* u8: 0, the end of the scroll table */
#define title_prologue_line              0x7F0063u  /* u8: how many lines of the prologue have come up */
#define title_transfers                  0x7F0064u  /* u16: address of the 32 transfer records, 16 bytes each */
#define title_transfer_queue             0x7F0066u  /* u16: address of the queue: the addresses of the records to be sent */
#define title_transfer_counters          0x7F0068u  /* u16: address of the 32 counters of the records each owner holds */
#define title_transfer_spare             0x7F006Au  /* u16: address of 192 bytes that are taken and never used */
#define title_transfers_queued           0x7F006Cu  /* u16: how many transfers are in the queue */
#define title_transfers_to_send          0x7F006Eu  /* u16: how many of them the vertical blank may send; after it, how many it did */
#define title_line_channels              0x7F0070u  /* u8: the channels with a transfer line by line, a bit each, as given to HDMAEN */
#define title_before_channel_owners      0x7F0071u  /* u8: the byte before title_line_channel_owners, so that a channel's number plus 1 finds its owner; not used itself */
#define title_line_channel_owners        0x7F0072u  /* u8[8]: number of the thread that holds each channel, 0 for none */
#define title_line_channel_0             0x7F007Au  /* u16: the record of the transfer line by line on channel 0, 0 for none */
#define title_sky_stars                  0x7F007Cu  /* u16: address of the list of the sky's sixteen blinking sprites */
#define title_sky_figure                 0x7F007Eu  /* u16: address of the list of the four sprites of the sky's figure */
#define title_code_tree                  0x7F008Au  /* u16: address of the tree by which the packed picture's codes are read */
#define title_interrupt_wanted           0x7F008Cu  /* u8: how often the interrupt was asked for; it is off at 0 */
#define title_interrupts_let_in          0x7F008Eu  /* u8: not 0 for the moment in which interrupts are let in between two things */
#define title_nmitimen                   0x7F0090u  /* u8: copy of NMITIMEN: bit 0 pads read, bit 5 interrupt by line, bit 7 by the vertical blank */
#define title_pads                       0x7F0092u  /* u16: address of the five pads' records, 16 bytes each */
#define title_pad_second                 0x7F0094u  /* u16: meant for the word of an adapter's second or fourth pad; nothing writes it */
#define title_pad_adapters               0x7F0096u  /* u8: bit 6: an adapter for four pads on port 1, bit 7: on port 2 */
#define title_pad_adapter_thread         0x7F0097u  /* u8: number of the thread to be told when an adapter comes or goes, 0 for none */
#define title_main_stack                 0x7F0098u  /* u16: stack pointer from before the threads, to go back to when all have ended */
#define title_threads_alive              0x7F009Au  /* u16: how many threads have been started and have not ended */
#define title_threads                    0x7F009Cu  /* u16: address of the 20 thread records, 16 bytes each: next, state, priority, number, parent, stack, memory, messages, timer */
#define title_thread_running             0x7F009Eu  /* u16: record of the running thread, 0 before the first one runs */
#define title_threads_ready              0x7F00A0u  /* u16: head of the list of threads ready to run, in the order of their priority */
#define title_threads_waiting            0x7F00A2u  /* u16: head of the list of threads that wait for a message */
#define title_threads_ended              0x7F00A4u  /* u16: first of the threads that have ended and still hold their things */
#define title_threads_free               0x7F00A6u  /* u16: the first free thread record, 0 for none */
#define title_stacks_used                0x7F00AAu  /* u8[20]: for each thread's stack the number of the thread that asked for it, 0 if free */
#define title_last_thread                0x7F00BEu  /* u8: number of the thread that waits for all others to end */
#define title_page_highest               0x7F00C0u  /* u8: the highest page of memory that was ever given out */
#define title_page_first_free            0x7F00C2u  /* u16: the first free page of memory */
#define title_pages_left                 0x7F00C4u  /* u8[256]: for each page of 128 bytes in bank 7F how many pages its block has from there on, 0 for a free page */
#define title_page_owners                0x7F01C4u  /* u8[256]: for each page the number of the thread that took it */
#define title_messages                   0x7F02C4u  /* u16: address of the 256 messages, 8 bytes each: next, sender, value */
#define title_messages_free              0x7F02C6u  /* u16: the first free message */
#define title_sprites                    0x7F02C8u  /* u16: address of the 128 sprite records, 16 bytes each */
#define title_sprite_groups              0x7F02CAu  /* u16: address of the 32 records for groups of four sprites, 16 bytes each */
#define title_sprite_buffer              0x7F02CCu  /* u16: address of the 544 bytes that go to the sprite memory every frame */
#define title_sprites_single             0x7F02CEu  /* u8: 1 if sprites are taken one by one, 0 for groups of four */
#define title_sprites_no_extra           0x7F02CFu  /* u8: not 0 to leave out the bits for a sprite's size and the ninth bit of its column */
#define title_sprite_kind_changed        0x7F02D0u  /* u8: 1 after a group of sprites got another kind */
#define title_palettes                   0x7F02D2u  /* u16: address of the sixteen palettes, 32 bytes each, with room for a second copy of them behind */
#define title_scenery_tilemap            0x7F02D4u  /* u16: address of the buffer of the scenery's tilemap */
#define title_register_pool              0x7F02D6u  /* u16: address of the 64 records for new values of screen registers, 4 bytes each */
#define title_register_free              0x7F02D8u  /* u16: the first free record for a screen register, 0 for none */
#define title_register_kept              0x7F02DAu  /* u16: head of the list of registers written every frame: the first record's offset in the pool is in its high byte */
#define title_register_kept_last         0x7F02DCu  /* u16: address of the last record of the list of registers written every frame */
#define title_register_once              0x7F02DEu  /* u16: head of the list of registers written once: the first record's offset in the pool is in its high byte */
#define title_register_once_last         0x7F02E0u  /* u16: address of the last record of the list of registers written once */
#define title_register_values            0x7F02E2u  /* u16: address of the screen registers' last values, 96 bytes: one byte a register, then those of 16 bits */
#define title_random_place               0x7F02E4u  /* u8: place in the ring of the random byte made last */
#define title_random_ring                0x7F02E5u  /* u8[15]: the ring of random bytes */
#define title_tilemaps                   0x7F02F4u  /* u16: address of the four layers' tilemap records, 8 bytes each: block, size, buffer */
#define title_copy_pool                  0x7F02F6u  /* u16: address of the 32 records for small copies in the vertical blank, 8 bytes each */
#define title_copy_free                  0x7F02F8u  /* u16: the first free copy record, 0 for none */
#define title_copy_kept                  0x7F02FAu  /* u16: head of the list of copies made every frame: the first one's offset in the pool */
#define title_copy_kept_last             0x7F02FCu  /* u16: address of the last record of the list of copies made every frame */
#define title_copy_once                  0x7F02FEu  /* u16: head of the list of copies made once: the first one's offset in the pool */
#define title_copy_once_last             0x7F0300u  /* u16: address of the last record of the list of copies made once */
#define title_timers                     0x7F0302u  /* u16: address of the 32 timers, 4 bytes each: state, thread, frames to go */
#define title_timers_left                0x7F0304u  /* u16: how many timers were not counted down before the vertical blank */
#define title_intro_buffer               0x7F0306u  /* u16: the buffer of the intro's text layer */
#define title_intro_tiles                0x7F0308u  /* u16: where the intro's letters are in video memory */
#define title_intro_palette              0x7F030Au  /* u16: address of the colors of the intro's text layer */
#define title_intro_band                 0x7F030Cu  /* u16: address of the table, line by line, that shows the picture in a band only */
#define title_intro_band_transfer        0x7F030Eu  /* u16: the transfer record that runs the band's table, 0 for none */
#define title_intro_attributes           0x7F0310u  /* u8: high byte of every tile of the intro's text screens */
#define title_intro_scenery              0x7F0311u  /* u8: number of the thread that loads and shows the scenery, 0 for none */
#define title_intro_text                 0x7F0312u  /* u8: number of the thread that writes the makers' names or the prologue, 0 for none */
#define title_intro_skip                 0x7F0314u  /* u8: number of the thread that a button starts to end the intro, 0 for none */
#define title_intro_sound                0x7F0315u  /* u8: number of the thread that loads the sound program */
#define title_intro_sound_ready          0x7F0316u  /* u8: 1 when the sound program is loaded */
#define title_intro_logo_shown           0x7F0317u  /* u8: 1 once the intro has shown the logo */
#define title_intro_sprites              0x7F0318u  /* u8[20]: numbers of the threads with sprites, 0 where there is none */
#define title_vram_owners                0x7F032Cu  /* u16: address of the 32 bytes that say who holds each 2 KB of video memory, 0 for nobody */
#define burst_dots                       0x7F2000u  /* u16[1024]: 256 dots of a beaten enemy's burst: place across and down, speed across and down */
#define map_second_fields                0x7F4000u  /* u8[16384]: the fields of the map's second layer: number of the tile, 128 to a row */
#define globe_row_lists                  0x7F5000u  /* u16[64]: globe: where each row's list of longitudes starts in bank 7F */
#define globe_row_sizes                  0x7F5080u  /* u16[64]: globe: half the width of each row in dots */
#define burst_picture                    0x7F6000u  /* u16[4096]: the picture the burst's dots are drawn into */
#define map_picture_order                0x7F8000u  /* u8: record of a turning picture, 8 bytes each: bits 6 and 7 how its frames follow each other, bits 0 to 5 its number */
#define title_color_cube                 0x7F8000u  /* u8[4096]: number of the nearest scenery color for 16 reds, 16 greens and 16 blues, 0 where none was looked for yet */
#define map_picture_step                 0x7F8001u  /* u8: in the record: step in the order of the frames, or turns left to rest */
#define map_picture_frames               0x7F8002u  /* u16: in the record: address of its four frames in bank $DC; the top bit says that the record is in use */
#define map_picture_vram                 0x7F8004u  /* u16: in the record: its place in video memory */
#define map_picture_at                   0x7F8006u  /* u16: in the record: offset of the frame shown */
#define map_pictures_after_first         0x7F8008u  /* u8[56]: the records of the second to the eighth turning picture, 8 bytes each, as the first one's at map_picture_order */
#define moving_tile_send                 0x7F8200u  /* u8: record of a moving tile, 16 bytes each: 1 when a new frame is to be sent */
#define moving_tile_kind                 0x7F8201u  /* u8: in the record: how the tile moves, 0 to 15 */
#define moving_tile_frames               0x7F8202u  /* u16: in the record: where its frames lie in bank $7F */
#define moving_tile_at                   0x7F8204u  /* u16: in the record: offset of the frame, or of the row, that is shown */
#define moving_tile_vram                 0x7F8206u  /* u16: in the record: the tile's place in video memory */
#define moving_tile_timer                0x7F8208u  /* u8: in the record: frames until the next step */
#define moving_tile_pace                 0x7F8209u  /* u8: in the record: what the timer starts from */
#define moving_tile_source               0x7F820Au  /* u16: in the record: the whole frame to send */
#define moving_tile_target               0x7F820Cu  /* u16: in the record: where in video memory it goes */
#define moving_row_target_1              0x7F8300u  /* u16: second record, 16 bytes each: where in video memory the row's first word goes */
#define moving_row_word_1                0x7F8302u  /* u16: second record: the row's first word, bit planes 1 and 2 */
#define moving_row_target_2              0x7F8304u  /* u16: second record: where the second word goes */
#define moving_row_word_2                0x7F8306u  /* u16: second record: the second word, bit planes 3 and 4 */
#define moving_row_target_3              0x7F8308u  /* u16: second record: where the third word goes, in the second tile of a pair */
#define moving_row_word_3                0x7F830Au  /* u16: second record: the third word */
#define moving_row_target_4              0x7F830Cu  /* u16: second record: where the fourth word goes */
#define moving_row_word_4                0x7F830Eu  /* u16: second record: the fourth word */
#define map_tile_grounds                 0x7FB800u  /* u8[1024]: four bytes of ground for each tile of the first layer; the first has the height in bits 4 and 5, bit 15 of the first word says that the tile can change by itself */
#define map_second_tile_grounds          0x7FBC00u  /* u8[1024]: four bytes of ground for each tile of the second layer, as in map_tile_grounds */
#define map_tile_pictures                0x7FC000u  /* u16[1024]: four tile words for each tile of the first layer: upper left, upper right, lower left, lower right */
#define map_second_tile_pictures         0x7FC800u  /* u16[1024]: four tile words for each tile of the second layer, in the same order */
#define map_row_upper                    0x7FD000u  /* u16[34]: upper line of tiles of the first layer's new row */
#define map_row_lower                    0x7FD044u  /* u16[34]: its lower line */
#define map_second_row_upper             0x7FD100u  /* u16[34]: upper line of tiles of the second layer's new row */
#define map_second_row_lower             0x7FD144u  /* u16[34]: its lower line */
#define map_column_left                  0x7FD200u  /* u16[32]: left column of tiles of the first layer's new column */
#define map_column_right                 0x7FD240u  /* u16[32]: its right column */
#define map_second_column_left           0x7FD280u  /* u16[32]: left column of tiles of the second layer's new column */
#define map_second_column_right          0x7FD2C0u  /* u16[32]: its right column */
#define field_red                        0x7FD800u  /* u8[256]: flat map: red of each kind of field */
#define field_green                      0x7FD900u  /* u8[256]: flat map: green of each kind of field */
#define field_blue                       0x7FDA00u  /* u8[256]: flat map: blue of each kind of field, two bits lower than in the colour */
#define world_rows                       0x7FE000u  /* u8[7680]: flat map: 16 rows of the world, 512 fields each; the last one is also world_row */
#define world_row                        0x7FFE00u  /* u8[512]: globe: one row of the world */
#define map_work_area                    0x7FFF00u  /* u8[256]: room for work in between: the list of a map piece's small parts, 4 bytes each, with their places from byte 32 on; nine tiles made of one shape, each a dot further right; the next column of the logo */
#define map_piece_part_places            0x7FFF20u  /* u32[56]: where in the piece they go: number and $80, a byte not used, address in 7F */
#endif
