/* text_start.c: the text's first values, breaking a text off, the title's choice of a game, and the flight's text actor. */
#include "menu/text_start.h"

#include <string.h>

#include "actor/actor.h"
#include "audio/sound.h"
#include "engine/map_run.h"
#include "menu/menu_loop.h"
#include "menu/staff_roll.h"
#include "menu/text_inside.h"
#include "menu/window.h"
#include "save/save.h"
#include "sprite/unpacker.h"

/*
 * @routine C0:00BA SaveMenuOpen
 */
Progress SaveMenuOpen(int map)
{
    g.saved_map = (u16)map;
    return MenuRun(MENU_SAVE, 0);
}

/* What the engine keeps of a map and of a flight. */
static void forget_map(void)
{
    g.map_mosaic = 0;
    g.map_main_screens = 0;
    g.map_sub_screens = 0;
    g.map_colour_sums = 0;
    g.map_back_colour = 0;
    g.map_screen_mode = 0;
    g.colour_shift = (ColourShift){ 0 };
    g.secret_presses = 0;
    g.flight_sine = 0;
    g.flight_cosine = 0;
    g.flight_matrix_cosine = 0;
    g.flight_matrix_sine = 0;
    g.event_object = NULL;
    g.text_scroll_x = 0;
    g.text_scroll_y = 0;
    g.screen_shake = 0;
    g.event_field_first = 0;
    g.party_gathering = 0;
    g.flight_fade_brightness = 0;
    g.logo_stage = LOGO_OFF;
    g.frame_turn = 0;
    g.boss_in_play = false;
    g.map_shake_x = 0;
    g.map_shake_y = 0;
    g.sprite_next = 0;
    g.layer_movement = 0;
    g.changed_field_layer = 0;
    g.changed_field_line = 0;
    g.scroll_step_x = 0;
    g.scroll_step_y = 0;
    g.map_x_tile = 0;
    g.map_y_tile = 0;
    g.map_second_x_tile = 0;
    g.map_second_y_tile = 0;
    g.flight_by_itself = false;
    g.flight_show = (FlightShow){ 0 };
    g.flight_row_wanted = NO_EDGE;
    g.flight_column_wanted = NO_EDGE;
    g.object_sound = 0;
    g.flight_goal_heading = 0;
    g.pictures_turned = false;
    g.object_palettes_swapped = false;
    g.layer_1_tiles_x = 0;
    g.layer_1_tiles_y = 0;
    g.layer_2_tiles_x = 0;
    g.layer_2_tiles_y = 0;
    g.map_scroll_x = 0;
    g.map_scroll_y = 0;
    g.map_second_scroll_x = 0;
    g.map_second_scroll_y = 0;
    g.layer_1_shown_x = 0;
    g.layer_1_shown_y = 0;
    g.layer_2_shown_x = 0;
    g.layer_2_shown_y = 0;
    g.map_header_marks = 0;
    g.layer_2_scrolls = 0;
    g.leader_record = &g.actors[0];
    g.place_count = 0;
    g.hero_change_turn = 0;
    g.arrival_second_plane = false;
    g.map_wrap_width = 0;
    g.map_wrap_height = 0;
    g.map_second_wrap_width = 0;
    g.map_second_wrap_height = 0;
    g.event_state = EVENT_NONE;
    g.led_hero = &g.actors[0];
    g.map_number = 0;
    g.map_next_x = 0;
    g.map_next_y = 0;
    g.leave_way = 0;
    g.arrive_facing = 0;
    g.map_walk_way = 0;
    g.screen_effects = 0;
    g.flight_kind = 0;
    g.fade_count = 0;
    g.fade_pace = 0;
    g.screen_brightness = 0;
    g.fade_goal = 0;
    g.map_arrival_kind = 0;
    g.blank_wanted = 0;
    g.map_has_fights = false;
    g.menu_draws = false;
    g.hold_marks = 0;
    g.flight_from_above = false;
    g.flight_fade = VIEW_STAYS;
    g.frame_counter = 0;
    g.flight_heading = 0;
    g.flight_height = 0;
    g.world_x = 0;
    g.world_y = 0;
    g.flight_spin = SPIN_NONE;
    g.flight_spin_count = 0;
    g.leave_state = 0;
}

/* The names, the bags, the money and how the party is set to fight. */
static void forget_party(void)
{
    memset(g.actors, 0, HEROES * sizeof(g.actors[0]));
    memset(g.names, 0, sizeof(g.names));
    memset(g.pack, 0, sizeof(g.pack));
    g.party_money = 0;
    memset(g.pad_setups_chosen, 0, sizeof(g.pad_setups_chosen));
    memset(g.member_fighting_ways, 0, sizeof(g.member_fighting_ways));
    g.mana_sword_strength = 0;
    g.hero_weapon_kept = 0;
    memset(g.mana_magic_timers, 0, sizeof(g.mana_magic_timers));
    memset(g.action_grid_chosen, 0, sizeof(g.action_grid_chosen));
    memset(g.hero_charge_wanted, 0, sizeof(g.hero_charge_wanted));
}

/*
 * @routine C0:0FAA MenuClearForTitle
 * WHAT IT DOES: Forgets the game that was, before the menu that chooses one. The first player is there, and has the first
 * character.
 */
static void clear_for_title(void)
{
    forget_map();
    forget_party();
    memset(g.pads_held, 0, sizeof(g.pads_held));
    memset(g.pads_pressed, 0, sizeof(g.pads_pressed));
    memset(g.pads_held_before, 0, sizeof(g.pads_held_before));
    memset(g.pad_layouts, 0, sizeof(g.pad_layouts));
    memset(g.player_hero_bits, 0, sizeof(g.player_hero_bits));
    g.player_hero_bits[0] = 1;
    g.actors[0].state = 1;
}

/*
 * @routine C0:0FD5 SoundLeaveTitleMenu
 * WHAT IT DOES: Fades the music out when the game starts.
 */
static void fade_menu_music(void)
{
    enum { ORDER_VOLUME = 0x80, SLOWLY_TO_NOTHING = 0x20 };

    sound_send_short(ORDER_VOLUME, SLOWLY_TO_NOTHING, 0);
}

/*
 * @routine C0:00C9 MenuTitleChoice
 * WHAT IT DOES: Shows the saved games after the title and starts the chosen one, or a new game. When nobody touched the menu
 * for long, the title comes again.
 */
Progress MenuTitleChoice(void)
{
    enum { BEGIN, CHOOSE };
    enum { NO_ROPE_NO_DRUM = 0xFF };            /* as if in a dungeon, too */
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        g.menu_pad = 0;
        g.menu_dark = true;
        clear_for_title();
        g.place_now = NO_ROPE_NO_DRUM;
        step_to(&step, CHOOSE);
    }
    if (MenuRun(MENU_CHOOSE_GAME, 0) == WAITING)
        return WAITING;
    if (g.menu_idled_out) {
        BootTitleFirst();
        return WAITING;
    }
    fade_menu_music();
    ActorResetAll((u8)save_loaded_sum());
    BootEnterGame(g.saved_map);
    return WAITING;
}

/* What a menu screen, or a choice in one, left behind. */
static void forget_menu(void)
{
    memset(g.choice_columns, 0, sizeof(g.choice_columns));
    memset(g.choice_windows, 0, sizeof(g.choice_windows));
    memset(g.menu_pads_held_before, 0, sizeof(g.menu_pads_held_before));
    memset(g.person_name, 0, sizeof(g.person_name));
    memset(g.member_grid_square, 0, sizeof(g.member_grid_square));
    g.menu_frame_x = 0;
    g.menu_frame_y = 0;
    g.weapon_skill_cursor = 0;
    g.magic_skill_cursor = 0;
    g.menu_next_tile = 0;
    g.menu_choice_count = 0;
    g.menu_pad_wait = 0;
    g.menu_screen = 0;
    g.menu_leave = false;
    g.menu_map_changed = false;
    g.menu_sprites_changed = false;
    g.menu_keep_inside = false;
    g.menu_letter_grid = false;
    g.menu_next_is_choice = false;
    g.menu_grid_lit = false;
    g.help_text = 0;
    g.menu_next_screen = 0;
    g.menu_choice = 0;
    g.menu_text_ended = false;
    g.menu_files_wanted = false;
    g.menu_skills_started = false;
    g.menu_dark = false;
    g.menu_charge_chosen = false;
    g.menu_button_lit = false;
    g.menu_setup_changed = false;
    g.menu_idled_out = false;
    g.menu_player = 0;
    g.menu_member = 0;
    g.menu_blink_colour = 0;
    g.saved_map = 0;
}

/*
 * @routine C0:0E8D WindowLoadSkinColours
 * WHAT IT DOES: Gives each of the eight window skins the main colour of its frame.
 */
static void load_skin_colours(void)
{
    enum { MAIN_COLOUR = 1 };

    for (int skin = 0; skin < COUNT(g.skin_main_colour); skin++)
        g.skin_main_colour[skin] = WindowPaletteColour(skin, false, MAIN_COLOUR);
}

/*
 * @routine C0:0E40 TextInit
 * HOW: Each skin gets the background pattern of its own number.
 */
void TextInit(void)
{
    text = (TextMachine){ .page_run = 1 };
    g.text_pointer = NULL;
    g.text_status = (TextStatus){ 0 };
    g.text_window_open = false;
    g.text_mode = 0;
    g.text_free_tile = 0;
    memset(g.menu_tilemap, 0, sizeof(g.menu_tilemap));
    memset(g.window_map, 0, sizeof(g.window_map));
    forget_menu();
    g.window_skin = 0;
    load_skin_colours();
    for (int skin = 0; skin < COUNT(g.skin_backgrounds); skin++)
        g.skin_backgrounds[skin] = (u8)skin;
    TextRollReset();
}

/*
 * @routine C0:0EBF TextResetSteps
 * HOW: The writing goes back to the start of the window, and the letters to the first tile.
 */
void TextResetSteps(void)
{
    text.row = text.top_row;
    text.column = text.left_column;
    g.text_free_tile = TILE_LETTERS;
    text.open_step = 0;
    text.print_step = PRINT_READ;
    text.close_step = 0;
    text.clear_step = 0;
    text.closing = false;
    text.choice_step = 0;
    text.order = 0;
    text.line_shown = 0;
    text.shown_count = 0;
    text.message_holds = false;
}

/*
 * @routine C0:1063 TextClearAll
 */
void TextClearAll(void)
{
    text.state = (TextState){ 0 };
    text.talk_open = false;
    g.text_window_open = false;
    memset(g.window_map, 0, sizeof(g.window_map));
    g.text_status = (TextStatus){ .update = true, .map_changed = true };
    text.money_open = false;
    text.opens_again = false;
    text.pad_held = false;
    TextResetSteps();
}

void TextEnterMenu(void)
{
    g.text_mode = TEXT_IN_MENU;
    g.text_status = (TextStatus){ 0 };
    g.text_window_open = false;
    text.state = (TextState){ 0 };
}

void TextLeaveMenu(void)
{
    g.text_mode = TEXT_ON_MAP;
    text.kind = WINDOW_TALK;
    g.text_status = (TextStatus){ 0 };
    text.state = (TextState){ 0 };
    memset(g.window_map, 0, sizeof(g.window_map));
}

/*
 * @routine C0:1024 FlightTextActorSetUp
 * @routine C0:00A5 FlightTextActorStart
 * HOW: The text's sprites are the actor's pieces, all from one place; down it stands far below the picture until they are placed.
 */
void FlightTextActorSetUp(Actor *a)
{
    enum { ACROSS = 0x68, FAR_BELOW = 0x07FF, EIGHT_SPRITES = 0x17A };

    a->state = 0;
    text.owner = a;
    a->screen_y = FAR_BELOW;
    set_whole(&a->boss.place_x, ACROSS);
    set_whole(&a->boss.place_y, 0);
    ActorSetAnimation(a, EIGHT_SPRITES);
    a->plane = 1;
}
