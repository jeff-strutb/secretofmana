/* session.c: see session.h. */
#include "net/session.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "audio/sound.h"
#include "data/data.h"
#include "engine/players.h"
#include "net/names.h"
#include "net/state.h"
#include "net/steps.h"
#include "plus/plus.h"
#include "save/save_slot.h"
#include "system/flow.h"
#include "system/language.h"
#include "system/print.h"
#include "video/video.h"

int net_first_port = NET_PORT;

enum { STEPS_A_SECOND = 60, TELL_EVERY = 6, ASK_EVERY = 20 };   /* updates */
static const double JOIN_TIME = 5, SILENT_GUEST = 4, SILENT_TAKING = 12, SILENT_HOST = 6;       /* seconds */
enum { PIECE = 1100, PIECES_MOST = 4096, PIECES_AT_ONCE = 10 };
static const double PIECE_AGAIN = 0.12;
enum { COMPARE_EVERY = 30, APART_MOST = 5 };
enum { NONE = -1 };

/* The other end: for the host each guest, for a guest the host. */
typedef struct Peer {
    bool there;
    nshvc_net_address at;
    u32 id;                             /* a number the guest has made up */
    double heard;
    u32 stamp;                          /* its clock in the last packet of steps, in milliseconds, */
    double stamp_at;                    /* and when that came; 0: none has */
    double trip;                        /* seconds there and back; NONE */
    s32 has[STREAMS];                   /* the first step of each stream that it does not have */
    s32 next;                           /* the next it runs; NONE: it runs none yet */
    s16 view_x, view_y;

    /* the host: the state that is sent to it */
    u8 offer;                           /* counts them */
    u8 *state;                          /* squeezed; NULL: it has it, or gets none now */
    u32 state_bytes;
    s32 state_step;
    double *piece_sent;                 /* when each piece last was; it has it: less than 0 */
    bool wants_state;
    int apart;                          /* how often it was not the same game */
} Peer;

static SessionState state;
static SessionWhy why;
static double since;                    /* when `state` began */
static u32 updates;
static u32 game, own_id;                /* the host's number for his game; a guest's for himself */
static Peer peers[MACHINES];            /* the host's: by machine, his own is not used; a guest's: [0], the host */
static FoundGame joined;                /* the game that is asked, by each of its addresses in turn */
static u32 joined_way;

/* a guest's */
static int own_machine;
static u8 offer_taken;                  /* the state that was put in place last */
static struct Arriving {
    u8 offer;                           /* 0: none is */
    u32 bytes, print;
    s32 step;
    u8 *state;
    int pieces, there;
    u8 has[PIECES_MOST / 8];
} arriving;
static double ahead;                    /* the host's next step less this machine's clock in steps */
static bool ahead_known;
static u32 rounds_before;               /* flow_rounds of this machine: the title's steps are from then */
static u8 *own_saves;                   /* the saved games of this machine, while the host's are in their place */

static double now_is(void) { return nshvc_seconds(); }

static u32 random_number(void)
{
    static u32 times;
    struct { double seconds; time_t day; const void *place; u32 times, ip; } chance;

    memset(&chance, 0, sizeof chance);
    chance.seconds = now_is();
    chance.day = time(NULL);
    chance.place = &chance;
    chance.times = ++times;
    (void)nshvc_net_network(0, &chance.ip, NULL);
    return print_of(&chance, sizeof chance);
}

static void go_to(SessionState new)
{
    state = new;
    since = now_is();
    updates = 0;
}

/* ---- for the menus ---- */

void session_open(void) { names_open(data_print()); }
SessionState session_state(void) { return state; }
SessionWhy session_why(void) { return why; }
bool session_is_guest(void) { return state >= SESSION_TAKES; }
bool session_holds_game(void) { return state == SESSION_TAKES || state == SESSION_WAITS; }
int session_percent(void) { return arriving.pieces > 0 ? arriving.there * 100 / arriving.pieces : 0; }
bool session_can_host(void) { return game_is_played() && PartySize() > 1; }

int session_guests(void)
{
    int guests = 0;

    for (int i = 1; i < MACHINES && state == SESSION_HOSTS; i++)
        guests += peers[i].there;
    return guests;
}

/* The seats by the last that is known; the host's as he wants them from the next step on. */
static Seats seats_now(void)
{
    Seats s = { 0 };

    if (steps_run() && state == SESSION_HOSTS)
        s = steps_seats_wanted();
    else if (steps_run())
        (void)steps_seats(steps_known(STREAM_SEATS) - 1, &s);
    return s;
}

int session_machine_of(int player) { return steps_run() ? seats_now().machine[player] : OWN_MACHINE; }

bool session_seat_is_far(int player)
{
    const Seats s = seats_now();

    return steps_run() && s.machine[player] != (state == SESSION_HOSTS ? OWN_MACHINE : own_machine);
}

/* ---- what is sent ---- */

static void begin_for(Packet *p, PacketKind kind, u32 id)
{
    packet_start(p, kind);
    put32(p, game);
    put32(p, id);
}

static void send_refuse(nshvc_net_address to, u32 id, SessionWhy reason)
{
    Packet p;

    begin_for(&p, PACKET_REFUSE, id);
    put8(&p, reason);
    packet_send(&p, to);
}

static void send_leave(nshvc_net_address to, u32 id)
{
    Packet p;

    begin_for(&p, PACKET_LEAVE, id);
    for (int i = 0; i < 3; i++)
        packet_send(&p, to);
}

static void send_join(void)
{
    Packet p;

    begin_for(&p, PACKET_JOIN, own_id);
    put64(&p, names_game());
    packet_send(&p, joined.at[joined_way++ % (u32)joined.ways]);
}

/* The host: how things stand for one guest. */
static void send_host(int machine)
{
    const Peer *peer = &peers[machine];
    Packet p;

    begin_for(&p, PACKET_HOST, peer->id);
    put8(&p, steps_run());
    put8(&p, machine);
    put8(&p, peer->state != NULL || peer->next != NONE ? peer->offer : 0);
    put32(&p, peer->state_bytes);
    put32(&p, (u32)peer->state_step);
    put32(&p, peer->state != NULL ? print_of(peer->state, peer->state_bytes) : 0);
    packet_send(&p, peer->at);
}

static void send_pieces(Peer *peer)
{
    const int pieces = (int)((peer->state_bytes + PIECE - 1) / PIECE);
    const double now = now_is();
    int sent = 0;

    for (int i = 0; i < pieces && sent < PIECES_AT_ONCE; i++) {
        const u32 from = (u32)i * PIECE;
        Packet p;

        if (peer->piece_sent[i] < 0 || (peer->piece_sent[i] > 0 && now - peer->piece_sent[i] < PIECE_AGAIN + (peer->trip > 0 ? peer->trip * 2 : 0)))
            continue;
        begin_for(&p, PACKET_STATE, peer->id);
        put8(&p, peer->offer);
        put16(&p, (u32)i);
        put_bytes(&p, peer->state + from, (int)(peer->state_bytes - from < PIECE ? peer->state_bytes - from : PIECE));
        packet_send(&p, peer->at);
        peer->piece_sent[i] = now;
        sent++;
    }
}

/* A guest: what he has of the game that comes, and how much of it his window shows. */
static void send_here(void)
{
    Packet p;

    begin_for(&p, PACKET_HERE, own_id);
    put16(&p, (u32)view.x);
    put16(&p, (u32)view.y);
    put8(&p, offer_taken);
    put8(&p, arriving.offer);
    put16(&p, (u32)((arriving.pieces + 7) / 8));
    put_bytes(&p, arriving.has, (arriving.pieces + 7) / 8);
    packet_send(&p, peers[0].at);
}

/* A stream from the first step the other side does not have, as much of it as goes in. */
static void put_stream(Packet *p, int stream, s32 from)
{
    enum { COUNT_MOST = 200, KEEPS_FREE = 16 };
    const int count_at = p->size + 1 + 4;
    int count = 0;
    Telling before = { 0 };

    put8(p, (u32)stream);
    put32(p, (u32)from);
    put8(p, 0);
    for (s32 step = from; count < COUNT_MOST && packet_room(p) > TELLING_BYTES_MOST + KEEPS_FREE; step++, count++) {
        Telling t;
        Seats s;

        if (stream == STREAM_SEATS) {
            if (!steps_seats(step, &s))
                break;
            put_seats(p, &s);
        } else {
            if (!steps_telling(stream, step, &t))
                break;
            put_telling(p, &t, &before);
            before = t;
        }
    }
    p->bytes[count_at] = (u8)count;
}

static bool has_seat(int machine, int player) { return seats_now().machine[player] == machine; }

static void send_steps(Peer *peer, u8 offer)
{
    const double now = now_is();
    const s32 certain = steps_certain() / COMPARE_EVERY * COMPARE_EVERY;
    const bool guest = state != SESSION_HOSTS;
    int streams = 0, count_at;
    u32 print = 0;
    Packet p;

    begin_for(&p, PACKET_STEPS, guest ? own_id : peer->id);
    put8(&p, offer);
    put32(&p, (u32)steps_next());
    put32(&p, (u32)(now * 1000));
    put32(&p, peer->stamp);
    put32(&p, peer->stamp_at > 0 ? (u32)((now - peer->stamp_at) * 1000) : 0xFFFFFFFF);
    put32(&p, steps_print(certain, &print) ? (u32)certain : 0xFFFFFFFF);
    put32(&p, print);
    for (int stream = 0; stream < STREAMS; stream++)
        put32(&p, (u32)steps_known(stream));
    count_at = p.size;
    put8(&p, 0);
    for (int stream = STREAMS - 1; stream >= 0; stream--) {     /* the seats first: they say whose the others are */
        if (peer->has[stream] >= steps_known(stream) || packet_room(&p) < 2 * TELLING_BYTES_MOST
            || (guest && (stream == STREAM_SEATS || !has_seat(own_machine, stream))))
            continue;
        put_stream(&p, stream, peer->has[stream]);
        streams++;
    }
    p.bytes[count_at] = (u8)streams;
    packet_send(&p, peer->at);
}

/* ---- the host's guests ---- */

static void give_up_state(Peer *peer)
{
    free(peer->state);
    free(peer->piece_sent);
    peer->state = NULL;
    peer->piece_sent = NULL;
}

/* The largest view of all, who sits where, and the language that the host has chosen for all. */
static void set_seats(Seats s)
{
    s.in_japanese = language_wanted();
    s.view_x = (s16)view.x;
    s.view_y = (s16)view.y;
    for (int i = 1; i < MACHINES; i++) {
        if (!peers[i].there)
            continue;
        s.view_x = peers[i].view_x > s.view_x ? peers[i].view_x : s.view_x;
        s.view_y = peers[i].view_y > s.view_y ? peers[i].view_y : s.view_y;
    }
    steps_set_seats(&s);
}

static void take_seat(int machine)
{
    Seats s = seats_now();

    if (!steps_run())
        return;
    for (int player = 0; player < PLAYERS; player++) {
        if (s.machine[player] != machine)
            continue;
        s.machine[player] = OWN_MACHINE;
        steps_fill(player);
    }
    set_seats(s);
}

/* The first seat behind the host's own that none of his controllers plays in. */
static void give_seat(int machine)
{
    Seats s = seats_now();

    for (int player = 1; player < PLAYERS; player++) {
        if (s.machine[player] != OWN_MACHINE || g.player_hero_bits[player] != 0)
            continue;
        s.machine[player] = (u8)machine;
        set_seats(s);
        return;
    }
}

static void guest_goes(int machine)
{
    take_seat(machine);
    give_up_state(&peers[machine]);
    memset(&peers[machine], 0, sizeof peers[machine]);
}

/* How many machines can be let in: one for each hero that the host's own players leave. */
static int room_for_guests(void)
{
    int own = 0;

    if (!game_is_played())
        return MACHINES - 1;
    for (int player = 0; player < PLAYERS; player++)
        own += g.player_hero_bits[player] != 0 && !session_seat_is_far(player);
    return PartySize() - (own > 1 ? own : 1);
}

/* The state as it was before the last certain step, for a guest who goes on from there. */
static void offer_state(Peer *peer)
{
    size_t bytes;

    give_up_state(peer);
    state_put(steps_certain_state(&peer->state_step));
    peer->state = state_pack(&bytes);
    steps_put_present();
    if (peer->state == NULL || bytes > PIECE * PIECES_MOST) {
        fprintf(stderr, "net: the state cannot be sent\n");
        give_up_state(peer);
        return;
    }
    peer->state_bytes = (u32)bytes;
    peer->piece_sent = calloc(bytes / PIECE + 1, sizeof *peer->piece_sent);
    if (peer->piece_sent == NULL)
        exit(EXIT_FAILURE);
    peer->offer = peer->offer == 255 ? 1 : peer->offer + 1;
    peer->wants_state = false;
    peer->next = NONE;
    peer->stamp_at = 0;
    peer->trip = NONE;
    peer->heard = now_is();
    for (int i = 0; i < STREAMS; i++)
        peer->has[i] = peer->state_step;
}

static s32 first_step;                  /* each time a host begins it is with higher numbers, so that nothing is taken for something of before */

static void begin_steps(void)
{
    Seats alone = { .view_x = (s16)view.x, .view_y = (s16)view.y, .in_japanese = language_wanted() };

    plus_switches_tell(alone.switches);
    nshvc_ahead_set(0);
    save_wait_to_write(true);
    sound_hold(false);                          /* the pause menu can be open */
    steps_begin(OWN_MACHINE, first_step, &alone);
    set_seats(alone);
    for (int i = 1; i < MACHINES; i++)
        peers[i].wants_state = peers[i].there;
}

static void end_steps(void)
{
    first_step = steps_next() + 2 * STEPS_KEPT;
    steps_end();
    player_here_set(0);
    save_wait_to_write(false);
    if (state == SESSION_HOSTS) {
        size_t bytes;

        save_write_new(save_memory(&bytes));
    }
    nshvc_ahead_set(RUN_AHEAD);
}

/* ---- the guest ---- */

static void stop_arriving(void)
{
    free(arriving.state);
    memset(&arriving, 0, sizeof arriving);
}

/* Out of the host's game, with this machine's own things in their places again. */
static void leave_game(void)
{
    const bool was_in = session_is_guest();
    size_t bytes;

    if (steps_run())
        end_steps();
    stop_arriving();
    player_here_set(0);
    if (own_saves != NULL) {
        memcpy(save_memory(&bytes), own_saves, bytes);
        free(own_saves);
        own_saves = NULL;
    }
    flow_rounds = flow_rounds > rounds_before ? flow_rounds : rounds_before;
    rounds_before = 0;
    if (was_in) {
        game_go_on();
        if (game_ends_in_sky())
            return;
        game_to_title();
    }
}

static void close_for(SessionWhy reason)
{
    leave_game();
    nshvc_net_close();
    why = reason;
    go_to(SESSION_OFF);
}

/* All of it has come. */
static void put_state_in_place(void)
{
    const Seats nobody = { 0 };
    const u32 rounds = flow_rounds;

    if (print_of(arriving.state, arriving.bytes) != arriving.print || !state_unpack(arriving.state, arriving.bytes)) {
        close_for(WHY_OTHER_GAME);
        return;
    }
    rounds_before = rounds > rounds_before ? rounds : rounds_before;
    video_show_all();
    sound_go_on_from(NULL);
    nshvc_ahead_set(0);
    save_wait_to_write(true);
    steps_begin(own_machine, arriving.step, &nobody);
    offer_taken = arriving.offer;
    for (int i = 0; i < STREAMS; i++)
        peers[0].has[i] = arriving.step;
    peers[0].stamp_at = 0;
    peers[0].trip = NONE;
    ahead_known = false;
    stop_arriving();
    go_to(SESSION_PLAYS);
}

/* ---- what comes ---- */

static int machine_of(u32 id)
{
    for (int i = 1; i < MACHINES; i++)
        if (peers[i].there && peers[i].id == id)
            return i;
    return NONE;
}

static HostedGame hosted(void)
{
    static HostedGame last;                     /* while the host is at the title it is the one he had */
    const int room = room_for_guests();

    if (game_is_played())
        last.shown = save_shown_now();
    last.in_japanese = language_of_game();
    last.seats = (u8)(room < 0 ? 0 : room);
    last.taken = (u8)session_guests();
    return last;
}

static void take_ask(nshvc_net_address from)
{
    const HostedGame h = hosted();
    Packet p;

    packet_start(&p, PACKET_ANSWER);
    put64(&p, names_game());
    put32(&p, game);
    put_hosted(&p, &h);
    packet_send(&p, from);
}

static void take_join(Packet *p, u32 id, nshvc_net_address from, int version)
{
    const u64 print = get64(p);
    int machine = machine_of(id);

    if (p->bad)
        return;
    if (version != NET_VERSION || print != names_game()) {
        send_refuse(from, id, WHY_OTHER_GAME);
        return;
    }
    for (int i = 1; i < MACHINES && machine == NONE && session_guests() < room_for_guests(); i++) {
        if (peers[i].there)
            continue;
        machine = i;
        peers[i] = (Peer){ .there = true, .id = id, .trip = NONE, .next = NONE, .wants_state = true };
    }
    if (machine == NONE) {
        send_refuse(from, id, WHY_FULL);
        return;
    }
    peers[machine].at = from;
    peers[machine].heard = now_is();
    send_host(machine);
}

static const double LAST_STEPS = 0.5;
static double steps_heard;              /* a guest: when steps came last */

/* A guest: from the host, how things stand. A new state is begun with when it is told of here. */
static void take_host(Packet *p, nshvc_net_address from)
{
    const bool runs = get8(p) != 0;
    const int machine = get8(p);
    const u8 offer = get8(p);
    const u32 bytes = get32(p);
    const s32 step = (s32)get32(p);
    const u32 print = get32(p);

    if (p->bad || machine < 1 || machine >= MACHINES)
        return;
    peers[0].at = from;
    peers[0].heard = now_is();
    own_machine = machine;
    if (state == SESSION_JOINS) {
        size_t own_bytes;
        const void *saves = save_memory(&own_bytes);

        own_saves = malloc(own_bytes);
        if (own_saves == NULL)
            exit(EXIT_FAILURE);
        memcpy(own_saves, saves, own_bytes);
        offer_taken = 0;
        go_to(SESSION_WAITS);
    }
    if (!runs) {
        if (state == SESSION_PLAYS && !game_stands() && now_is() - steps_heard < LAST_STEPS)
            return;                             /* it is heard of before the last steps, which can also be lost */
        if (steps_run())
            end_steps();
        stop_arriving();
        if (state != SESSION_WAITS)
            go_to(SESSION_WAITS);
        return;
    }
    if (offer == 0 || offer == offer_taken || offer == arriving.offer || bytes == 0 || bytes > PIECE * PIECES_MOST || step < 0)
        return;
    if (steps_run())
        end_steps();
    stop_arriving();
    arriving.offer = offer;
    arriving.bytes = bytes;
    arriving.print = print;
    arriving.step = step;
    arriving.pieces = (int)((bytes + PIECE - 1) / PIECE);
    arriving.state = malloc(bytes);
    if (arriving.state == NULL)
        exit(EXIT_FAILURE);
    go_to(SESSION_TAKES);
}

static void take_state(Packet *p)
{
    const u8 offer = get8(p);
    const int piece = get16(p);
    const u32 at = (u32)piece * PIECE;

    if (p->bad || state != SESSION_TAKES || offer != arriving.offer || piece >= arriving.pieces || arriving.has[piece / 8] >> piece % 8 & 1)
        return;
    get_bytes(p, arriving.state + at, (int)(arriving.bytes - at < PIECE ? arriving.bytes - at : PIECE));
    if (p->bad)
        return;
    peers[0].heard = now_is();
    arriving.has[piece / 8] |= (u8)(1 << piece % 8);
    if (++arriving.there == arriving.pieces)
        put_state_in_place();
}

static void take_here(Packet *p, int machine, nshvc_net_address from)
{
    Peer *peer = &peers[machine];
    const u16 view_x = get16(p), view_y = get16(p);
    const u8 taken = get8(p), offer = get8(p);
    const int bytes = get16(p);
    u8 has[PIECES_MOST / 8];

    if (p->bad || view_x > VIEW_X_MOST || view_y > VIEW_Y_MOST || bytes > (int)sizeof has)
        return;
    get_bytes(p, has, bytes);
    if (p->bad)
        return;
    peer->at = from;
    peer->heard = now_is();
    peer->view_x = (s16)view_x;
    peer->view_y = (s16)view_y;
    if (peer->state == NULL)
        return;
    if (taken == peer->offer) {
        give_up_state(peer);
        return;
    }
    for (int i = 0; offer == peer->offer && i < bytes * 8 && (u32)i * PIECE < peer->state_bytes; i++)
        if (has[i / 8] >> i % 8 & 1)
            peer->piece_sent[i] = -1;
}

/* How long the way is, and for a guest how far the host is by now. A packet that was overtaken says nothing new. */
static void take_time(Peer *peer, s32 next, u32 stamp, u32 echo, u32 held)
{
    const double now = now_is();

    if (peer->stamp_at > 0 && (s32)(stamp - peer->stamp) <= 0)
        return;
    peer->stamp = stamp;
    peer->stamp_at = now;
    if (held != 0xFFFFFFFF) {
        const s32 trip = (s32)((u32)(now * 1000) - echo - held);

        if (trip >= 0 && trip < 2000)
            peer->trip = peer->trip < 0 ? trip / 1000.0 : peer->trip + (trip / 1000.0 - peer->trip) / 8;
    }
    if (state == SESSION_HOSTS)
        return;

    const double is = next + ((peer->trip < 0 ? 0 : peer->trip) / 2 - now) * STEPS_A_SECOND;

    if (!ahead_known || is - ahead > STEPS_A_SECOND || ahead - is > STEPS_A_SECOND)
        ahead = is;
    else                                        /* a packet may come late, but not early */
        ahead += (is - ahead) * (is > ahead ? 0.2 : 0.05);
    ahead_known = true;
}

/* The two machines did not come to the same state. The host sends the guest his own, once more. */
static void is_apart(int machine, s32 step, u32 print, u32 own)
{
    static s32 last_told = NONE;
    Peer *peer = &peers[machine];

    if (step == last_told && state != SESSION_HOSTS)
        return;
    last_told = step;
    fprintf(stderr, "net: the game is not the same there: step %d, %08X and %08X\n", (int)step, (unsigned)own, (unsigned)print);
    if (state != SESSION_HOSTS)
        return;
    if (++peer->apart > APART_MOST) {
        send_refuse(peer->at, peer->id, WHY_APART);
        guest_goes(machine);
        return;
    }
    take_seat(machine);
    peer->wants_state = true;
}

static void take_streams(Packet *p, int machine)
{
    for (int streams = get8(p); streams > 0 && !p->bad; streams--) {
        const int stream = get8(p);
        const s32 first = (s32)get32(p);
        const int count = get8(p);
        Telling before = { 0 };

        if (p->bad || stream >= STREAMS || first < 0 || (state == SESSION_HOSTS && stream == STREAM_SEATS))
            return;
        for (s32 step = first; step < first + count; step++) {
            Telling t;
            Seats s;

            if (stream == STREAM_SEATS) {
                get_seats(p, &s);
                if (p->bad)
                    return;
                steps_take_seats(step, &s);
                continue;
            }
            get_telling(p, &t, &before);
            if (p->bad)
                return;
            before = t;
            if (state != SESSION_HOSTS || (steps_seats(step, &s) && s.machine[stream] == machine))
                steps_take_telling(stream, step, &t);
        }
    }
}

static void take_steps(Packet *p, int machine, nshvc_net_address from)
{
    Peer *peer = &peers[machine];
    const u8 offer = get8(p);
    const s32 next = (s32)get32(p);
    const u32 stamp = get32(p), echo = get32(p), held = get32(p);
    const s32 certain = (s32)get32(p);
    const u32 print = get32(p);
    s32 has[STREAMS];
    u32 own;

    for (int i = 0; i < STREAMS; i++)
        has[i] = (s32)get32(p);
    if (p->bad || !steps_run() || next < 0 || offer != (state == SESSION_HOSTS ? peer->offer : offer_taken) || peer->wants_state)
        return;
    peer->at = from;
    peer->heard = now_is();
    peer->next = next;
    take_time(peer, next, stamp, echo, held);
    for (int i = 0; i < STREAMS; i++)
        if (has[i] > peer->has[i] && has[i] <= steps_known(i))
            peer->has[i] = has[i];
    take_streams(p, machine);
    if (certain >= 0 && steps_print(certain, &own) && own != print)
        is_apart(machine, certain, print, own);
}

static void take_all(void)
{
    enum { MOST = 600 };                        /* in an update: more than any game sends */
    nshvc_net_address from;
    int version, kind;
    Packet p;

    for (int i = 0; i < MOST && state != SESSION_OFF && (kind = packet_receive(&p, &from, &version)) >= 0; i++) {
        u32 id;
        int machine;

        if (kind == PACKET_ANSWER) {
            if (state == SESSION_SEARCHES)
                search_take(&p, from, version);
            continue;
        }
        if (kind == PACKET_ASK) {
            if (state == SESSION_HOSTS)
                take_ask(from);
            continue;
        }
        if (state == SESSION_SEARCHES || get32(&p) != game)
            continue;
        id = get32(&p);
        if (state == SESSION_HOSTS) {
            machine = machine_of(id);
            if (kind == PACKET_JOIN)
                take_join(&p, id, from, version);
            else if (version != NET_VERSION || machine == NONE)
                continue;
            else if (kind == PACKET_HERE)
                take_here(&p, machine, from);
            else if (kind == PACKET_STEPS)
                take_steps(&p, machine, from);
            else if (kind == PACKET_LEAVE)
                guest_goes(machine);
            continue;
        }
        if (id != own_id && !(kind == PACKET_LEAVE && id == 0))
            continue;
        if (kind == PACKET_REFUSE) {
            why = (SessionWhy)get8(&p);
            close_for(why > WHY_APART ? WHY_OTHER_GAME : why);
        } else if (version != NET_VERSION) {
            continue;
        } else if (kind == PACKET_HOST) {
            take_host(&p, from);
        } else if (kind == PACKET_STATE) {
            take_state(&p);
        } else if (kind == PACKET_STEPS) {
            steps_heard = now_is();
            take_steps(&p, 0, from);
        } else if (kind == PACKET_LEAVE) {
            close_for(steps_run() && game_ends_in_sky() ? WHY_NOTHING : WHY_CLOSED);
        }
    }
}

/* ---- hosting, joining, leaving ---- */

void session_game_is_other(void)
{
    Seats s = seats_now();

    if (state != SESSION_HOSTS || !steps_run())
        return;
    plus_switches_tell(s.switches);             /* it has its own */
    set_seats(s);
    steps_state_is_new();
    for (int i = 1; i < MACHINES; i++) {
        take_seat(i);
        peers[i].wants_state = peers[i].there;
    }
}

void session_switch(int number, bool on)
{
    Seats s = seats_now();

    if (!steps_run()) {
        plus_switch_set(number, on);
        return;
    }
    s.switches[number / 8] = (u8)((s.switches[number / 8] & ~(1u << number % 8)) | (u32)on << number % 8);
    set_seats(s);
}

bool session_host(bool on)
{
    int i = 0;

    if (on == (state == SESSION_HOSTS))
        return true;
    if (!on) {
        session_leave();
        return true;
    }
    session_leave();
    while (i < NET_PORTS && !nshvc_net_open((u16)(net_first_port + i)))
        i++;
    if (i == NET_PORTS) {
        why = WHY_NO_NETWORK;
        return false;
    }
    memset(peers, 0, sizeof peers);
    game = random_number();
    why = WHY_NOTHING;
    go_to(SESSION_HOSTS);
    return true;
}

bool session_search(void)
{
    session_leave();
    if (!nshvc_net_open(0)) {
        why = WHY_NO_NETWORK;
        return false;
    }
    why = WHY_NOTHING;
    search_start();
    go_to(SESSION_SEARCHES);
    return true;
}

void session_join(const FoundGame *found)
{
    joined = *found;
    joined_way = 0;
    memset(peers, 0, sizeof peers);
    game = joined.number;
    own_id = random_number() | 1;
    peers[0].at = joined.at[0];
    peers[0].trip = NONE;
    why = WHY_NOTHING;
    go_to(SESSION_JOINS);
}

/* A host who has ended the game says so for a while longer: were it lost on the way, his guests would stand there until they give him up. */
static struct { Peer to[MACHINES]; int left; } farewell;        /* updates */

static void say_farewell(void)
{
    enum { EVERY = 4 };

    if (farewell.left == 0)
        return;
    for (int i = 1; i < MACHINES && farewell.left % EVERY == 0; i++)
        if (farewell.to[i].there)
            send_leave(farewell.to[i].at, farewell.to[i].id);
    if (--farewell.left == 0)
        nshvc_net_close();
}

void session_leave(void)
{
    enum { FAREWELL = 60 };

    if (state == SESSION_OFF)
        return;
    if (state == SESSION_HOSTS) {
        const bool alone = session_guests() == 0;

        for (int i = 1; i < MACHINES; i++) {
            if (peers[i].there)
                send_leave(peers[i].at, peers[i].id);
            give_up_state(&peers[i]);
        }
        if (steps_run())
            end_steps();
        memcpy(farewell.to, peers, sizeof farewell.to);
        farewell.left = alone ? 0 : FAREWELL;
        memset(peers, 0, sizeof peers);
        if (alone)
            nshvc_net_close();
        why = WHY_NOTHING;
        go_to(SESSION_OFF);
        return;
    }
    if (state >= SESSION_JOINS)
        send_leave(peers[0].at, own_id);
    close_for(WHY_NOTHING);
}

/* ---- every update ---- */

static void host_update(void)
{
    const double now = now_is();

    for (int i = 1; i < MACHINES; i++)
        if (peers[i].there && now - peers[i].heard > (peers[i].next == NONE ? SILENT_TAKING : SILENT_GUEST))
            guest_goes(i);
    if (steps_run() && game_stands() && steps_certain() == steps_next()) {
        const bool all_go_on = game_ends_in_sky();

        end_steps();
        game_go_on();
        for (int i = 1; i < MACHINES; i++) {
            give_up_state(&peers[i]);
            peers[i].next = NONE;
        }
        if (all_go_on)
            session_leave();
        return;
    }
    if (steps_run() && session_guests() == 0)
        end_steps();
    if (!steps_run() && session_guests() > 0 && game_is_played())
        begin_steps();
    for (int i = 1; i < MACHINES; i++) {
        Peer *peer = &peers[i];

        if (!peer->there)
            continue;
        if (steps_run()) {
            /* one who takes too long to get it would not find the steps since any more */
            if (peer->wants_state || (peer->state != NULL && steps_next() - peer->state_step > STEPS_KEPT / 4))
                offer_state(peer);
            if (peer->state != NULL)
                send_pieces(peer);
        }
        if (updates % TELL_EVERY == 0)
            send_host(i);
    }
}

/* The guests that have caught up get their seats, and what is certain is saved. */
static void host_after_steps(void)
{
    enum { NEAR = 20 };
    size_t bytes;
    s32 step;

    (void)save_memory(&bytes);
    save_write_new(steps_certain_state(&step) + state_bytes() - bytes);
    for (int i = 1; i < MACHINES; i++) {
        if (!peers[i].there || peers[i].next == NONE || peers[i].wants_state)
            continue;
        if (steps_next() - peers[i].next < NEAR && !has_seat(i, 1) && !has_seat(i, 2))
            give_seat(i);
        send_steps(&peers[i], peers[i].offer);
    }
    set_seats(seats_now());             /* the views can have changed */
}

static void guest_update(void)
{
    const double now = now_is();

    if (state == SESSION_JOINS) {
        if (updates % ASK_EVERY == 0)
            send_join();
        if (now - since > JOIN_TIME)
            close_for(WHY_LOST);
        return;
    }
    if (steps_run() && game_ends_in_sky() && steps_certain() == steps_next()) {
        close_for(WHY_NOTHING);                 /* the end of the story is seen on each machine for itself */
        return;
    }
    if (now - peers[0].heard > SILENT_HOST) {
        close_for(WHY_LOST);
        return;
    }
    if (updates % (state == SESSION_TAKES ? 2 : TELL_EVERY) == 0)
        send_here();
}

void session_update(void)
{
    if (state == SESSION_OFF) {
        say_farewell();
        return;
    }
    farewell.left = 0;                          /* another socket is open now */
    take_all();
    if (state == SESSION_SEARCHES)
        search_update();
    else if (state == SESSION_HOSTS)
        host_update();
    else if (state != SESSION_OFF)
        guest_update();
    updates++;
}

/* So that all machines are at the same step at the same time, a guest runs none or two now and then. */
static int steps_due(void)
{
    enum { CATCHES_UP = 24, SELDOM = 6 };
    double off;

    if (state == SESSION_HOSTS || !ahead_known)
        return state == SESSION_HOSTS;
    off = steps_next() - (now_is() * STEPS_A_SECOND + ahead);
    if (off < -4)
        return off < -CATCHES_UP ? CATCHES_UP : (int)-off;
    if (updates % SELDOM == 0)
        return off > 0.75 ? 0 : off < -0.75 ? 2 : 1;
    return off > 4 ? 0 : 1;
}

/* The player of this machine's first controls; without a seat he only watches. */
static int seat_here(void)
{
    const Seats s = seats_now();

    for (int player = 0; player < PLAYERS; player++)
        if (state != SESSION_HOSTS && s.machine[player] == own_machine)
            return player;
    return state == SESSION_HOSTS ? 0 : own_machine;
}

void session_run(const Telling controls[PLAYERS])
{
    Telling own[PLAYERS];

    player_here_set(seat_here());
    memcpy(own, controls, sizeof own);
    if (state != SESSION_HOSTS)
        own[player_here()] = controls[0];
    steps_go(steps_due(), own);
    if (state == SESSION_HOSTS)
        host_after_steps();
    else
        send_steps(&peers[0], offer_taken);
}
