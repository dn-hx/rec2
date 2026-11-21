#include "47-win95net.h"

#include "52-errors.h"
#ifdef _WIN32
#include "win32/win32net.h"
#else
#include <netinet/in.h>
extern struct sockaddr_in gLocal_address;
#endif

#include "c2_string.h"

#ifdef _WIN32
#include <wsipx.h>
#define REC2_SIZEOF_SOCKADDR_IPX sizeof(SOCKADDR_IPX)
#else
#define REC2_SIZEOF_SOCKADDR_IPX 14 /* sizeof(SOCKADDR_IPX) on Windows */
#endif

// StartLookup

// CreateNBPAddress

// The remaining PDNet* entry points (Shutdown, StartProducingJoinList, EndJoinList,
// GetNextJoinGame, JoinGame, LeaveGame, HostFinishGame, ObtainSystemUserName,
// SendMessageToAddress, GetNextMessage, GetHeaderSize) are implemented in
// src/carma2/platform/win32/win32net.c.

// FUNCTION: CARMA2_HW 0x0051a070
void C2_HOOK_FASTCALL PDNetDisposeGameDetails(void) {

    dr_dprintf("PDNetDisposeGameDetails()");
}

// FUNCTION: CARMA2_HW 0x0051a080
int C2_HOOK_FASTCALL PDNetHostGame(tNet_game_details* pDetails, char* pHost_name, void** pHost_address) {
    dr_dprintf("PDNetHostGame()");
    *pHost_address = &gLocal_address;
    return 1;
}

// FUNCTION: CARMA2_HW 0x0051a0d0
tU32 C2_HOOK_FASTCALL PDNetExtractGameID(tNet_game_details* pDetails) {
    dr_dprintf("PDNetExtractGameID()");
    dr_dprintf("...returning %8.8x",
        ((((tU8*)pDetails->pd_net_info.addr)[8] << 8
          | ((tU8*)pDetails->pd_net_info.addr)[9]) << 8
         | ((tU8*)pDetails->pd_net_info.addr)[10]) << 8
        | ((tU8*)pDetails->pd_net_info.addr)[11]);
    return ((((tU8*)pDetails->pd_net_info.addr)[8] << 8
             | ((tU8*)pDetails->pd_net_info.addr)[9]) << 8
            | ((tU8*)pDetails->pd_net_info.addr)[10]) << 8
           | ((tU8*)pDetails->pd_net_info.addr)[11];
}

// SetForRecieve

// FUNCTION: CARMA2_HW 0x0051a5f0
void C2_HOOK_FASTCALL PDNetSetPlayerSystemInfo(tNet_game_player_info* pPlayer, void* pSender_address) {
    C2_HOOK_BUG_ON(REC2_SIZEOF_SOCKADDR_IPX != 14);

    dr_dprintf("PDNetSetPlayerSystemInfo()");
    memcpy(pPlayer->pd_net_info.addr, pSender_address, REC2_SIZEOF_SOCKADDR_IPX);
}

