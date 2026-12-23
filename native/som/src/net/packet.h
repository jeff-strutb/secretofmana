/* packet.h: what goes over the network, byte by byte, the lowest first. */
#ifndef SOM_NET_PACKET_H
#define SOM_NET_PACKET_H

#include "nshvc/nshvc.h"
#include "system/step.h"

enum { NET_VERSION = 1 };               /* of what follows: up with any change to it */
enum { NET_PORT = 41640, NET_PORTS = 4 };       /* a host takes the first that is free: more than one game can be hosted on a machine */
extern int net_first_port;              /* NET_PORT; the checks run several games beside each other */

typedef enum PacketKind {
    PACKET_ASK,                         /* is there a game? */
    PACKET_ANSWER,                      /* here is one */
    PACKET_JOIN,                        /* may I come in? */
    PACKET_REFUSE,                      /* no */
    PACKET_HOST,                        /* the host tells a machine how things stand: also the yes */
    PACKET_HERE,                        /* a machine tells the host what it has and wants */
    PACKET_STATE,                       /* a piece of the game's state */
    PACKET_STEPS,                       /* what the players did, both ways */
    PACKET_LEAVE                        /* a machine, or with the host the game */
} PacketKind;

typedef struct Packet {
    int size, at;                       /* the bytes, and the next one that is read */
    bool bad;                           /* it ended too soon, or had something that cannot be */
    u8 bytes[NSHVC_NET_PACKET];
} Packet;

void packet_start(Packet *p, PacketKind kind);
void put8(Packet *p, u32 value);
void put16(Packet *p, u32 value);
void put32(Packet *p, u32 value);
void put64(Packet *p, u64 value);
void put_bytes(Packet *p, const void *from, int count);
bool packet_send(const Packet *p, nshvc_net_address to);
static inline int packet_room(const Packet *p) { return NSHVC_NET_PACKET - p->size; }

/* The next packet of this game's; -1: none has come. `version`: its own, for a newer or older program is told so. */
int packet_receive(Packet *p, nshvc_net_address *from, int *version);
/* Past the end they give 0, and the packet is bad. */
u8 get8(Packet *p);
u16 get16(Packet *p);
u32 get32(Packet *p);
u64 get64(Packet *p);
void get_bytes(Packet *p, void *to, int count);

/* What a player does, by what is other than in the step before. */
enum { TELLING_BYTES_MOST = 21 };
void put_telling(Packet *p, const Telling *t, const Telling *before);
void get_telling(Packet *p, Telling *t, const Telling *before);
void put_seats(Packet *p, const Seats *s);
void get_seats(Packet *p, Seats *s);

#endif
