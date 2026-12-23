/* packet.c: see packet.h. What comes from the network may be anything, so nothing is read past its end, and nothing taken that cannot be. */
#include "net/packet.h"

#include <string.h>

enum { MARK = 0x4E4D4F53 };             /* SOMN */

void packet_start(Packet *p, PacketKind kind)
{
    p->size = 0;
    put32(p, MARK);
    put8(p, NET_VERSION);
    put8(p, kind);
}

void put_bytes(Packet *p, const void *from, int count)
{
    if (count > packet_room(p))
        return;
    memcpy(&p->bytes[p->size], from, (size_t)count);
    p->size += count;
}

void put8(Packet *p, u32 value)
{
    const u8 byte = (u8)value;

    put_bytes(p, &byte, 1);
}

void put16(Packet *p, u32 value) { put8(p, value); put8(p, value >> 8); }
void put32(Packet *p, u32 value) { put16(p, value); put16(p, value >> 16); }
void put64(Packet *p, u64 value) { put32(p, (u32)value); put32(p, (u32)(value >> 32)); }

bool packet_send(const Packet *p, nshvc_net_address to) { return nshvc_net_send(to, p->bytes, (u32)p->size) != 0; }

void get_bytes(Packet *p, void *to, int count)
{
    if (count < 0 || count > p->size - p->at) {
        p->bad = true;
        p->at = p->size;
        return;
    }
    memcpy(to, &p->bytes[p->at], (size_t)count);
    p->at += count;
}

u8 get8(Packet *p)
{
    u8 value = 0;

    get_bytes(p, &value, 1);
    return value;
}

u16 get16(Packet *p) { const u16 low = get8(p); return (u16)(low | get8(p) << 8); }
u32 get32(Packet *p) { const u32 low = get16(p); return low | (u32)get16(p) << 16; }
u64 get64(Packet *p) { const u64 low = get32(p); return low | (u64)get32(p) << 32; }

int packet_receive(Packet *p, nshvc_net_address *from, int *version)
{
    while ((p->size = (int)nshvc_net_receive(from, p->bytes, sizeof p->bytes)) > 0) {
        int kind;

        p->at = 0;
        p->bad = false;
        if (get32(p) != MARK)
            continue;
        *version = get8(p);
        kind = get8(p);
        if (!p->bad)
            return kind;
    }
    return -1;
}

/* ---- what the players do ---- */

enum { HAS_HELD = 1, HAS_FLAGS = 2, HAS_FINGER = 4, HAS_FROM = 8, HAS_AT = 16, HAS_LANDED = 32, HAS_WISH = 64, HAS_TYPED = 128 };

void put_telling(Packet *p, const Telling *t, const Telling *before)
{
    const u8 has = (u8)((t->held != before->held ? HAS_HELD : 0) | (t->flags != before->flags ? HAS_FLAGS : 0)
                        | (t->finger != before->finger ? HAS_FINGER : 0)
                        | (t->from_x != before->from_x || t->from_y != before->from_y ? HAS_FROM : 0)
                        | (t->x != before->x || t->y != before->y ? HAS_AT : 0) | (t->landed != 0 ? HAS_LANDED : 0)
                        | (t->wish != 0 ? HAS_WISH : 0) | (t->typed != 0 ? HAS_TYPED : 0));

    put8(p, has);
    if (has & HAS_HELD)
        put16(p, t->held);
    if (has & HAS_FLAGS)
        put8(p, t->flags);
    if (has & HAS_FINGER)
        put8(p, t->finger);
    if (has & HAS_FROM) {
        put16(p, (u16)t->from_x);
        put16(p, (u16)t->from_y);
    }
    if (has & HAS_AT) {
        put16(p, (u16)t->x);
        put16(p, (u16)t->y);
    }
    if (has & HAS_LANDED) {
        put32(p, t->landed);
        put8(p, t->on_x);
        put8(p, t->on_y);
    }
    if (has & HAS_WISH)
        put8(p, t->wish << 4 | t->wish_hero);
    if (has & HAS_TYPED)
        put8(p, t->typed);
}

void get_telling(Packet *p, Telling *t, const Telling *before)
{
    const u8 has = get8(p);

    *t = *before;
    t->landed = 0;
    t->wish = t->wish_hero = t->typed = t->on_x = t->on_y = 0;
    if (has & HAS_HELD)
        t->held = get16(p) & 0xFFF0;
    if (has & HAS_FLAGS)
        t->flags = get8(p);
    if (has & HAS_FINGER)
        t->finger = get8(p);
    if (has & HAS_FROM) {
        t->from_x = (s16)get16(p);
        t->from_y = (s16)get16(p);
    }
    if (has & HAS_AT) {
        t->x = (s16)get16(p);
        t->y = (s16)get16(p);
    }
    if (has & HAS_LANDED) {
        t->landed = get32(p);
        t->on_x = get8(p);
        t->on_y = get8(p);
    }
    if (has & HAS_WISH) {
        const u8 wish = get8(p);

        t->wish = wish >> 4;
        t->wish_hero = wish & 0x0F;
    }
    if (has & HAS_TYPED)
        t->typed = get8(p);
}

void put_seats(Packet *p, const Seats *s)
{
    put8(p, s->machine[0] | s->machine[1] << 2 | s->machine[2] << 4 | s->in_japanese << 6);
    put16(p, (u16)s->view_x);
    put16(p, (u16)s->view_y);
    put_bytes(p, s->switches, sizeof s->switches);
}

void get_seats(Packet *p, Seats *s)
{
    const u8 machines = get8(p);

    *s = (Seats){ .machine = { machines & 3, machines >> 2 & 3, machines >> 4 & 3 }, .in_japanese = machines >> 6 & 1 };
    s->view_x = (s16)get16(p);
    s->view_y = (s16)get16(p);
    get_bytes(p, s->switches, sizeof s->switches);
    if (s->view_x < 0 || s->view_x > VIEW_X_MOST || s->view_y < 0 || s->view_y > VIEW_Y_MOST)
        p->bad = true;
}
