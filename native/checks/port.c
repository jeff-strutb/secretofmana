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
#include "play.h"
#include "engine/event_orders.h"
#include "engine/events.h"
#include "engine/map_return.h"
#include "save/quick_save.h"
#include "system/state.h"

enum { QUICK_FILE_MOST = 8 << 20 };

static unsigned now;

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
    if (!strcmp(name, "rnd")) return 0;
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

void side_put(const char *name, int i, long value)
{
    if (!strcmp(name, "event")) {
        EventStart((u16)value);
        g.event_object = g.actors[HEROES].state == 1 ? &g.actors[HEROES] : NULL;    /* the first one on the map besides the heroes */
        return;
    }
    if (!strcmp(name, "door")) { go_through((int)value); return; }
    if (!strcmp(name, "quit")) { EventEnd(); return; }
    if (!strcmp(name, "s")) g.actors[i].state = (u8)value;
    else if (!strcmp(name, "x")) g.actors[i].x = (s16)value;
    else if (!strcmp(name, "y")) g.actors[i].y = (s16)value;
    else if (!strcmp(name, "hp")) g.actors[i].hit_points = (u16)value;
    else if (!strcmp(name, "mp")) g.actors[i].magic_points = (u8)value;
    else if (!strcmp(name, "level")) g.actors[i].level = (u8)value;
    else if (!strcmp(name, "spells")) memset(g.actors[i].spells_known, (int)value, sizeof g.actors[i].spells_known);
    else if (!strcmp(name, "skills")) {
        memset(g.actors[i].weapon_skills, (int)value, sizeof g.actors[i].weapon_skills);
        memset(g.actors[i].magic_skills, (int)value, sizeof g.actors[i].magic_skills);
    }
    else if (!strcmp(name, "leave")) g.leave_state = (u8)value;
    else if (!strcmp(name, "money")) g.party_money = (u32)value;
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

void side_quick_hold(int held) { sound_hold(held); }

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
        play_open(getenv("CHECK_SCRIPT"), path);
    }
    orders_end();
    now = play_step();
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
