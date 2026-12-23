/*
 * search.c: see search.h.
 *
 * A host only answers; whoever looks for games asks. He asks all at once, where the network lets him, and also every address of his network one
 * by one, for a phone may not always ask all, nor always hear it. So nothing has to be set up on any system.
 */
#include "net/search.h"

#include <string.h>

#include "net/names.h"

static const double ROUND = 2.5;        /* seconds from one search to the next */
static const double FORGET = 7;         /* a game that has not answered for so long is gone */
static const u32 LOOP = 0x7F000001, EVERYBODY = 0xFFFFFFFF;
enum { AT_ONCE = 12, HOSTS_MOST = 1024 };       /* addresses asked in an update; of a larger network only the part round this machine */

static FoundGame found[FOUND_MOST];
static int count;
static double round_began;
static u32 network;                     /* the one that is gone through, */
static u32 next, last, own;             /* and the next address in it */

static void ask(u32 ip, int port)
{
    Packet p;

    packet_start(&p, PACKET_ASK);
    packet_send(&p, (nshvc_net_address){ ip, (u16)port });
}

/* The addresses of the next of this machine's networks; false after the last. */
static bool search_network(void)
{
    u32 ip, mask;

    if (!nshvc_net_network(network++, &ip, &mask))
        return false;
    for (int i = 0; i < NET_PORTS; i++)
        ask(ip | ~mask, net_first_port + i);
    if (~mask >= HOSTS_MOST)
        mask = ~(u32)(HOSTS_MOST / 4 - 1);
    own = ip;
    next = (ip & mask) + 1;
    last = (ip | ~mask) - 1;
    return true;
}

static void begin_round(double now)
{
    round_began = now;
    network = 0;
    next = 1;
    last = 0;
    for (int i = 0; i < NET_PORTS; i++) {
        ask(LOOP, net_first_port + i);
        ask(EVERYBODY, net_first_port + i);
    }
    search_network();
}

void search_start(void)
{
    count = 0;
    begin_round(nshvc_seconds());
}

static void forget_silent(double now)
{
    int left = 0;

    for (int i = 0; i < count; i++)
        if (now - found[i].heard <= FORGET)
            found[left++] = found[i];
    count = left;
}

void search_update(void)
{
    const double now = nshvc_seconds();

    if (now - round_began > ROUND)
        begin_round(now);
    for (int i = 0; i < AT_ONCE; i++) {
        while (next > last)
            if (!search_network()) {
                forget_silent(now);
                return;
            }
        if (next != own)
            ask(next, net_first_port);
        next++;
    }
    forget_silent(now);
}

/* ---- what a host answers ---- */

void put_hosted(Packet *p, const HostedGame *h)
{
    for (int i = 0; i < HEROES; i++) {
        const SavedMember *m = &h->shown.members[i];

        put8(p, m->in_party);
        put_bytes(p, m->name, sizeof m->name);
        put8(p, m->level);
        put16(p, m->hp);
        put16(p, m->hp_most);
        put8(p, m->mp);
        put8(p, m->mp_most);
    }
    put32(p, h->shown.money);
    put8(p, h->shown.place);
    put8(p, h->shown.mana);
    put8(p, h->shown.plus | h->in_japanese << 1);
    put8(p, h->seats);
    put8(p, h->taken);
}

void get_hosted(Packet *p, HostedGame *h)
{
    u8 marks;

    memset(h, 0, sizeof *h);
    for (int i = 0; i < HEROES; i++) {
        SavedMember *m = &h->shown.members[i];

        m->in_party = get8(p) != 0;
        get_bytes(p, m->name, sizeof m->name);
        m->level = get8(p);
        m->hp = get16(p);
        m->hp_most = get16(p);
        m->mp = get8(p);
        m->mp_most = get8(p);
    }
    h->shown.money = get32(p);
    h->shown.place = get8(p);
    h->shown.mana = get8(p);
    marks = get8(p);
    h->shown.plus = marks & 1;
    h->in_japanese = marks >> 1 & 1;
    h->seats = get8(p);
    h->taken = get8(p);
    if (h->seats >= MACHINES || h->taken >= MACHINES)
        p->bad = true;
}

static void add_way(FoundGame *to, nshvc_net_address from)
{
    for (int i = 0; i < to->ways; i++)
        if (to->at[i].ip == from.ip && to->at[i].port == from.port)
            return;
    if (to->ways < WAYS)
        to->at[to->ways++] = from;
}

void search_take(Packet *p, nshvc_net_address from, int version)
{
    FoundGame new = { .heard = nshvc_seconds() };

    new.fits = get64(p) == names_game() && version == NET_VERSION;
    new.number = get32(p);
    if (new.fits)
        get_hosted(p, &new.game);
    if (p->bad)
        return;
    for (int i = 0; i < count; i++) {
        if (found[i].number != new.number)
            continue;
        memcpy(new.at, found[i].at, sizeof new.at);
        new.ways = found[i].ways;
        add_way(&new, from);
        found[i] = new;
        return;
    }
    add_way(&new, from);
    if (count < FOUND_MOST)
        found[count++] = new;
}

int search_count(void) { return count; }
const FoundGame *search_found(int i) { return i >= 0 && i < count ? &found[i] : NULL; }
