/* port.c: plays a script (play.h) on the port, in the place of input/controls.c. CHECK_SCRIPT is the script, CHECK_OUT the folder for the log
 * and the pictures. */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nshvc/nshvc.h>

#include "audio/sound.h"
#include "data/data.h"
#include "input/controls.h"
#include "input/touch.h"
#include "play.h"
#include "engine/views.h"
#include "engine/event_orders.h"
#include "engine/events.h"
#include "engine/map_return.h"
#include "net/packet.h"
#include "sprite/unpacker.h"
#include "net/names.h"
#include "net/session.h"
#include "net/squeeze.h"
#include "net/state.h"
#include "net/steps.h"
#include "engine/object_walk.h"
#include "engine/spell_levels.h"
#include "engine/spells.h"
#include "menu/actor_values.h"
#include "menu/bag_add.h"
#include "menu/item_effect.h"
#include "pause/canvas.h"
#include "plus/plus.h"
#include "plus/quick.h"
#include "save/quick_save.h"
#include "system/kept.h"
#include "system/print.h"
#include "system/language.h"
#include "system/state.h"

enum { QUICK_FILE_MOST = 8 << 20 };

static unsigned now;

/* The first field that a weapon of kind `kind` changes (engine/weapon_touch.c): its place in dots, 10000 for each across; -1: none. */
static long field_that_changes(int kind)
{
    enum { CHANGES = 0xC0, FIELD = 16 };

    for (int line = 0; line < g.map_wrap_height / FIELD; line++)
        for (int column = 0; column < g.map_wrap_width / FIELD; column++)
            if (ground_of_tile(0, g.map_fields[line][column])->edge == (CHANGES | kind))
                return (column * FIELD + 8) * 10000L + line * FIELD + 8;
    return -1;
}

long side_get(const char *name, int i)
{
    if (!strcmp(name, "map")) return g.map_number;
    if (!strcmp(name, "door")) return g.door_number;
    if (!strcmp(name, "event")) {       /* by the original's numbers */
        static const u8 of[] = { 0, 1, 0x80, 0x81, 0x82, 0x83, 0x85, 0x86 };
        return of[g.event_state];
    }
    if (!strcmp(name, "leave")) return g.leave_state;
    if (!strcmp(name, "bright")) return g.screen_brightness;
    if (!strcmp(name, "turn")) return g.frame_turn;
    if (!strcmp(name, "count")) return g.frame_counter;
    if (!strcmp(name, "led")) return g.led_hero ? g.led_hero - g.actors : 0;
    if (!strcmp(name, "money")) return g.party_money;
    if (!strcmp(name, "flag")) return g.event_flags[i];
    if (!strcmp(name, "s")) return g.actors[i].state == 0 ? 0 : g.actors[i].state & 0x80 ? 2 : 1;
    if (!strcmp(name, "x")) return (u16)g.actors[i].x;
    if (!strcmp(name, "y")) return (u16)g.actors[i].y;
    if (!strcmp(name, "d")) return g.actors[i].facing;
    if (!strcmp(name, "hp")) return g.actors[i].hit_points;
    if (!strcmp(name, "anim")) return g.actors[i].animation;
    if (!strcmp(name, "deed")) return g.actors[i].deed;
    if (!strcmp(name, "frame")) return g.actors[i].frame;
    if (!strcmp(name, "kind")) return g.actors[i].kind;
    if (!strcmp(name, "level")) return g.actors[i].level;
    if (!strcmp(name, "near")) return g.actors[i].near_marks;
    if (!strcmp(name, "type")) return g.actors[i].weapon_type;
    if (!strcmp(name, "recharge")) return g.actors[i].recharge;
    if (!strcmp(name, "charge")) return g.actors[i].charge_level * 100 + g.actors[i].charge_step;
    if (!strcmp(name, "condition")) return g.actors[i].condition;
    if (!strcmp(name, "mp")) return g.actors[i].magic_points;
    if (!strcmp(name, "magic")) return g.actors[i].magic;
    if (!strcmp(name, "shields")) return g.actors[i].shields;
    if (!strcmp(name, "saber")) return g.actors[i].weapon_magic * 100 + g.actors[i].weapon_magic_left;
    if (!strcmp(name, "wait")) return g.actors[i].spell_wait;
    if (!strcmp(name, "pack")) return g.pack[i].thing * 100 + g.pack[i].count;
    if (!strcmp(name, "changes")) return field_that_changes(i);
    if (!strcmp(name, "rnd")) return 0;
    if (!strcmp(name, "guests")) return session_guests();
    if (!strcmp(name, "found")) return session_state() == SESSION_SEARCHES ? search_count() : 0;
    if (!strcmp(name, "link")) return session_state();
    if (!strcmp(name, "why")) return session_why();
    if (!strcmp(name, "plays")) return session_state() == SESSION_PLAYS;
    if (!strcmp(name, "hosts")) return session_state() == SESSION_HOSTS;
    if (!strcmp(name, "leads")) return g.player_hero_bits[i];
    if (!strcmp(name, "fights")) return g.map_has_fights;
    if (!strcmp(name, "width")) return g.map_wrap_width;
    if (!strcmp(name, "height")) return g.map_wrap_height;
    if (!strcmp(name, "objects")) return g.place_count;
    if (!strcmp(name, "apart")) return ViewsApart();
    if (!strcmp(name, "held")) return g.pads_held[i];
    if (!strcmp(name, "pressed")) return g.pads_pressed[i];
    if (!strcmp(name, "deed")) return (long)g.actors[i].deed;
    if (!strcmp(name, "condition")) return g.actors[i].condition;
    if (!strcmp(name, "player")) return g.actors[i].player;
    if (!strcmp(name, "seat")) return player_here();
    if (!strcmp(name, "plus")) return plus_game();
    if (!strcmp(name, "switch")) return plus_switch_on(i);
    if (!strcmp(name, "japanese")) return japanese;
    if (!strcmp(name, "quick")) return plus_quick(i) != NULL ? plus_quick(i)->stage : 0;
    fprintf(stderr, "port: no value %s\n", name);
    exit(2);
}

/* As the event reader's use_door. */
static void go_through(int number)
{
    const u8 *door = &data.doors[number * 4];

    MapNoteReturnAndKeep();
    g.door_number = (u16)number;
    g.map_number = (u16)(door[0] | (door[1] & 1) << 8);
    g.map_next_x = door[1] >> 1;
    g.map_next_y = door[2];
    g.leave_way = door[3] & 0x1F;
    g.arrive_facing = door[3] & 0x80 ? door[3] >> 5 & 3 : ARRIVE_AS_BEFORE;
    g.leave_state = LEAVING_MAP;
    g.map_arrival_kind = 0;
}

/* A spell, as from the ring: by whom, its number, at what level, and at which actor. */
static void cast(Actor *caster, int spell, int level, int target)
{
    caster->spell = (u8)spell;
    caster->spell_spirit = (u8)(spell / 6);
    caster->spell_targets[0] = (u8)(target + 1);
    caster->spell_targets[1] = caster->spell_targets[2] = 0;
    caster->spell_target_count = 1;
    if (MagicSpellCast(caster)) {
        caster->spell_level = (u8)level;
        MagicSpellGather(caster);
    }
}

/* A part of the data as the game sees it now. */
static void keep_part(int part)
{
    char path[1024];
    u32 size;
    const u8 *bytes = data_copy(false, part, &size);

    snprintf(path, sizeof path, "%s/%d.part", getenv("CHECK_OUT"), part);
    FILE *f = fopen(path, "wb");
    fwrite(bytes, 1, size + (part < DATA_TABLES ? DATA_TABLE_ROOM : DATA_SET_ROOM), f);
    fclose(f);
}

static void put(const char *name, int i, long value);

/* The other machines of a network game get the state anew: nobody told them of this. */
void side_put(const char *name, int i, long value)
{
    if (!strcmp(name, "switch")) {      /* as in the pause menu, which does tell them */
        session_switch(i, value != 0);
        return;
    }
    put(name, i, value);
    if (steps_run())
        session_game_is_other();
}

static void put(const char *name, int i, long value)
{
    if (!strcmp(name, "event")) {
        EventStart((u16)value);
        g.event_object = g.actors[HEROES].state == 1 ? &g.actors[HEROES] : NULL;    /* the first one on the map besides the heroes */
        return;
    }
    if (!strcmp(name, "door")) { go_through((int)value); return; }
    if (!strcmp(name, "title")) { if (value) BootTitleFirst(); else BootTitleSecond(); return; }
    if (!strcmp(name, "world")) {
        g.world_x = (u16)(value % 1000 * 8);
        g.world_y = (u16)(value / 1000 * 8);
        return;
    }
    if (!strcmp(name, "quit")) { EventEnd(); return; }
    if (!strcmp(name, "s")) g.actors[i].state = (u8)value;
    else if (!strcmp(name, "x")) g.actors[i].x = (s16)value;
    else if (!strcmp(name, "y")) g.actors[i].y = (s16)value;
    else if (!strcmp(name, "hp")) g.actors[i].hit_points = (u16)value;
    else if (!strcmp(name, "condition")) g.actors[i].condition = (u16)value;
    else if (!strcmp(name, "mp")) g.actors[i].magic_points = (u8)value;
    else if (!strcmp(name, "level")) g.actors[i].level = (u8)value;
    else if (!strcmp(name, "spells")) memset(g.actors[i].spells_known, (int)value, sizeof g.actors[i].spells_known);
    else if (!strcmp(name, "skills")) {
        memset(g.actors[i].weapon_skills, (int)value, sizeof g.actors[i].weapon_skills);
        memset(g.actors[i].magic_skills, (int)value, sizeof g.actors[i].magic_skills);
    }
    else if (!strcmp(name, "weapon")) {
        g.actors[i].weapon_in_hand = g.actors[i].first_weapon = (u8)value;
        g.actors[i].changes |= CHANGED_LOOK;
        StatusActorUpdate(&g.actors[i]);
    }
    else if (!strcmp(name, "cast")) cast(&g.actors[i], (int)value & 0xFF, (int)value >> 8 & 0xF, (int)value >> 12);
    else if (!strcmp(name, "thing")) SaveBagAdd((int)value);
    else if (!strcmp(name, "item")) StatusItemUse((int)value, &g.actors[i]);
    else if (!strcmp(name, "chest")) {              /* it is beaten, and leaves a chest that holds what enemy `value` leaves */
        g.actors[i].chest_chance = 0x40;
        g.actors[i].name = (u8)value;
        g.actors[i].damage = g.actors[i].hit_points;
        g.actors[i].killer = 0;
    }
    else if (!strcmp(name, "part")) keep_part(i);
    else if (!strcmp(name, "family")) g.actors[i].family = (u8)value;
    else if (!strcmp(name, "blow")) g.actors[value].hit_by |= (u8)(1 << i % HEROES);
    else if (!strcmp(name, "leave")) g.leave_state = (u8)value;
    else if (!strcmp(name, "money")) g.party_money = (u32)value;
    else if (!strcmp(name, "pack")) g.pack[i].count = (u8)value;
    else if (!strcmp(name, "flag")) g.event_flags[i] = (u8)value;
    else { fprintf(stderr, "port: cannot put %s\n", name); exit(2); }
}

/* The game's own events are read only out of its data, so for as long as they run these lie where its longest event does. */
static u8 *orders_at, orders_before[128];
static int orders_bytes;

static void orders_end(void)
{
    if (orders_bytes && g.event_state == EVENT_NONE) {
        memcpy(orders_at, orders_before, (size_t)orders_bytes);
        orders_bytes = 0;
    }
}

void side_orders(const unsigned char *orders, int bytes)
{
    enum { LONGEST = 0x10C };

    orders_end();
    if (orders_bytes || g.event_state != EVENT_NONE) { fprintf(stderr, "port: orders while an event runs\n"); exit(2); }
    orders_at = (u8 *)data_at(SET_EVENTS_FIRST, data.event_starts_low[LONGEST]);
    orders_bytes = bytes;
    memcpy(orders_before, orders_at, (size_t)bytes);
    memcpy(orders_at, orders, (size_t)bytes);
    if (session_is_guest())         /* he has them at hand, and the host starts them */
        orders_bytes = 0;
    else
        side_put("event", 0, LONGEST);
}

int side_kept(void) { return 0; }
void side_keep(void) {}

void side_shot(const char *name)
{
    int width, height;
    const uint32_t *dots = nshvc_picture_read(&width, &height);
    char path[1024];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s.ppm", getenv("CHECK_OUT"), name);
    if (!dots || !(f = fopen(path, "wb")))
        return;
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; i++) {
        const unsigned char light[3] = { (unsigned char)(dots[i] >> 16), (unsigned char)(dots[i] >> 8), (unsigned char)dots[i] };

        fwrite(light, 1, 3, f);
    }
    fclose(f);
}

void side_quick_save(const char *name)
{
    char path[1024];
    FILE *f;
    void *file = malloc(QUICK_FILE_MOST);
    int bytes;

    if (!quick_save_write()) { fprintf(stderr, "port: the quick save was not written\n"); exit(2); }
    bytes = nshvc_save_read("quick.sav", file, QUICK_FILE_MOST);
    snprintf(path, sizeof path, "%s/%s.quick", getenv("CHECK_OUT"), name);
    if (bytes <= 0 || !(f = fopen(path, "wb")))
        exit(2);
    fwrite(file, 1, (size_t)bytes, f);
    fclose(f);
    free(file);
}

void side_quick_load(void)
{
    if (!quick_save_load()) { fprintf(stderr, "port: the quick save was not loaded\n"); exit(2); }
}

void side_language(int japanese) { language_want(japanese); }
void side_quick_hold(int held) { sound_hold(held); }

/* The state for another machine and back: every byte has to be there again. */
static void check_state(void)
{
    const size_t whole = state_bytes();
    u8 *before = malloc(whole), *after = malloc(whole);
    size_t bytes, kept;
    u8 *state;
    const u8 *from = kept_memory(&kept);

    state_take(before);
    state = state_pack(&bytes);
    if (state == NULL || !state_unpack(state, bytes)) { fprintf(stderr, "port: the state is not taken\n"); exit(2); }
    state_take(after);
    fprintf(stderr, "state: %zu bytes, %zu squeezed\n", whole, bytes);
    for (size_t i = 0; i < whole; i++) {
        const Name *name = NULL;
        size_t last = i;
        u32 behind = 0;

        if (before[i] == after[i])
            continue;
        while (last + 1 < whole && before[last + 1] != after[last + 1])
            last++;
        for (int k = 0; i < kept && k < names_kept(); k++)
            if ((u8 *)name_place(name_kept(k)) <= from + i && (name == NULL || name_place(name_kept(k)) > name_place(name))) {
                name = name_kept(k);
                behind = (u32)(from + i - (u8 *)name_place(name));
            }
        fprintf(stderr, "state: byte %zu to %zu another, %u behind the beginning of %010llX, which has %u\n", i, last, behind,
                name != NULL ? (unsigned long long)name->number : 0, name != NULL ? name->bytes : 0);
        i = last;
    }
    free(before);
    free(after);
    free(state);
}

void side_net(const char *what)
{
    if (!strcmp(what, "check")) { check_state(); return; }
    if (!strcmp(what, "host") ? !session_host(true) : !strcmp(what, "search") && !session_search()) {
        fprintf(stderr, "port: no network\n");
        exit(2);
    }
    if (!strcmp(what, "join")) session_join(search_found(0));
    if (!strcmp(what, "leave")) session_leave();
    if (!strcmp(what, "close")) session_host(false);
}

/* CHECK_NET=1: at every step that is certain and has a copy a number of each variable that is kept, for tools/net_compare.py. */
static void log_net(void)
{
    enum { WHOLE = 8 << 20 };
    static FILE *f;
    static s32 last = -1;
    static u8 *row;
    const u8 *at;
    char path[1024];
    size_t bytes;
    s32 step;
    u8 *state;

    if (!steps_run() || !names_there() || getenv("CHECK_NET") == NULL)
        return;
    at = steps_certain_state(&step);
    if (step == last)
        return;
    last = step;
    if (f == NULL) {
        snprintf(path, sizeof path, "%s/net.bin", getenv("CHECK_OUT"));
        f = fopen(path, "wb");
        row = malloc(WHOLE);
        for (int i = 0; i <= names_kept(); i++) {
            const u64 number = i == 0 ? (u64)names_kept() : name_kept(i - 1)->number;

            fwrite(&number, 8, 1, f);
        }
    }
    state_put(at);
    state = state_pack(&bytes);
    steps_put_present();
    if (state == NULL || !unsqueeze(state, bytes, row, state_row_bytes()))
        exit(2);
    fwrite(&step, 4, 1, f);
    at = row;
    for (int i = 0; i < names_kept(); i++) {
        const u32 size = name_kept(i)->bytes;
        const u32 print = print_of(at + 12, size);

        fwrite(&print, 4, 1, f);
        at += 12 + size;
    }
    fflush(f);
    free(state);
}

static struct { bool down; char where[32]; } fingers[2];

void side_touch(int finger, const char *where)
{
    fingers[finger].down = where != NULL;
    if (where != NULL)
        snprintf(fingers[finger].where, sizeof fingers[finger].where, "%s", where);
}

/* The fingers as the engine tells of them: a finger is where it landed until it is lifted, though the control may be gone by then. */
static void read_fingers(void)
{
    static struct { bool down; float x, y; } landed[2];
    nshvc_input in = { 0 };

    for (int i = 0; i < 2; i++) {
        float x = 50, y = 50;
        int piece = 0;

        if (fingers[i].down && !landed[i].down) {
            if (sscanf(fingers[i].where, "at:%f:%f", &x, &y) == 2) {
                place_in_window(x, y, &landed[i].x, &landed[i].y);
            } else if (sscanf(fingers[i].where, "%d:%f:%f", &piece, &x, &y) >= 1) {
                TouchOffers o = touch_offers();
                TouchLayout l = touch_layout(&o);

                if (!touch_offered(&o, piece))
                    fprintf(stderr, "port: frame %ld: control %d is not there\n", play_frame, piece);
                landed[i].x = l.piece[piece].x + (x - 50) / 50 * l.piece[piece].w;
                landed[i].y = l.piece[piece].y + (y - 50) / 50 * l.piece[piece].h;
            }
        }
        landed[i].down = fingers[i].down;
        if (landed[i].down) {
            in.touch[in.touches].id = i;
            in.touch[in.touches].x = landed[i].x;
            in.touch[in.touches++].y = landed[i].y;
        }
    }
    touch_read(&in);
    now |= touch_held();
}

/* When the game stops by a fault: who is on the map. */
static void tell_actors(int signal_number)
{
    fprintf(stderr, "map %d door %d event %d frame %ld\n", g.map_number, g.door_number, (int)g.event_state, play_frame);
    for (int i = 0; i < 12; i++) {
        const Actor *a = &g.actors[i];

        fprintf(stderr, "actor %d state %02X kind %d script %s %d,%d facing %02X animation %02X deed %d order %d frame %d\n", i, a->state, a->kind,
                a->script_at ? "yes" : "NO", a->x, a->y, a->facing, a->animation, a->deed, a->order, a->frame);
    }
    signal(signal_number, SIG_DFL);
    raise(signal_number);
}

void controls_read(const struct nshvc_input *in)
{
    static bool open;
    char path[1024];

    (void)in;
    if (nshvc_ahead())          /* the script goes on with the real updates; until then the same buttons are held */
        return;
    if (!open) {
        open = true;
        signal(SIGABRT, tell_actors);
        snprintf(path, sizeof path, "%s/log.csv", getenv("CHECK_OUT"));
        if (getenv("CHECK_PORT") != NULL)
            net_first_port = atoi(getenv("CHECK_PORT"));
        play_open(getenv("CHECK_SCRIPT"), path);
    }
    log_net();
    orders_end();
    now = play_step();
    read_fingers();
}

u16 controls_held(int player) { return player == 0 ? (u16)now : 0; }
bool controls_connected(int player) { return player == 0; }
bool controls_direction_returns(int player) { (void)player; return false; }

/* for the pause menu, which a script does not open */
bool controls_can_be_set(int player) { (void)player; return true; }
int controls_controller(int player) { (void)player; return -1; }
u16 controls_on_controller(int player) { (void)player; return 0; }
u16 controls_pressed_on_controller(int player) { (void)player; return 0; }
bool controls_last_by_keyboard(void) { return true; }
void controls_let_go_first(void) {}
void controls_start_while_held(int player) { (void)player; }
