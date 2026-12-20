/* Doom network for RealOS: single player only (no network game yet). */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "doomdef.h"
#include "doomstat.h"
#include "d_net.h"
#include "i_net.h"
#include "i_system.h"

doomcom_t *doomcom;

void I_InitNetwork(void) {
    doomcom = (doomcom_t *)malloc(sizeof(*doomcom));
    if (!doomcom) I_Error("I_InitNetwork: out of memory");
    memset(doomcom, 0, sizeof(*doomcom));
    doomcom->ticdup = 1;
    doomcom->extratics = 0;
    netgame = false;
    doomcom->id = DOOMCOM_ID;
    doomcom->numplayers = doomcom->numnodes = 1;
    doomcom->deathmatch = false;
    doomcom->consoleplayer = 0;
}

void I_NetCmd(void) {
    if (!doomcom) return;
    if (doomcom->command == CMD_GET) {
        doomcom->remotenode = -1;
        doomcom->datalength = 0;
    }
}
