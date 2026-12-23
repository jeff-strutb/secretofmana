/* search.h: finds the games that are hosted on the local network. */
#ifndef SOM_NET_SEARCH_H
#define SOM_NET_SEARCH_H

#include "net/packet.h"
#include "save/save.h"

enum { FOUND_MOST = 6, WAYS = 4 };

/* What a host says of its game. */
typedef struct HostedGame {
    SavedGame shown;                    /* as a list of saved games shows one */
    bool in_japanese;                   /* the names in it */
    u8 seats, taken;                    /* players of other machines it has room for, and those there are */
} HostedGame;
void put_hosted(Packet *p, const HostedGame *h);
void get_hosted(Packet *p, HostedGame *h);

typedef struct FoundGame {
    nshvc_net_address at[WAYS];         /* a machine in two networks answers from both */
    int ways;
    u32 number;
    double heard;                       /* seconds */
    bool fits;                          /* the same version of the program */
    HostedGame game;
} FoundGame;

void search_start(void);
void search_update(void);               /* a sixtieth of a second of it */
void search_take(Packet *p, nshvc_net_address from, int version);       /* a PACKET_ANSWER */
int search_count(void);
const FoundGame *search_found(int i);   /* in the order in which they were found */

#endif
