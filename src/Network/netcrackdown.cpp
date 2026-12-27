// src/Network/netcrackdown.cpp
//
// RuffKing's netcrackdown.obj (Libraries/Shared/Network/netcrackdown.cpp): the game's side of the network session. The
// address range and its evidence are in config/splits.txt. The open functions:
//     py -I tools/cd2.py tasks src/Network/netcrackdown.cpp

#include "network/NetP2P.h"
#include "network/SNetGlobalData.h"
#include "Session/Session.h"

namespace Network
{
    // CD2 keeps one copy of this function and NetP2P's inline of the same name, 0x82812AF8.
    unsigned char RetLocalNodeID()
    {
        return g_NetP2P.RetLocalNodeID();
    }

    bool IsNetworkGame()
    {
        return !IsSinglePlayerGame();
    }

    bool IsSinglePlayerGame()
    {
        if (g_NetP2P.IsLocalSession() || !Session::IsSignedInGold())
            return true;
        return false;
    }

    bool IsNetworkOnlyPlayerInGame()
    {
        if (!IsNetworkGame() || g_NetP2P.RetNumConnectedNodes() == 0)
            return true;
        return false;
    }

    bool IsLocalNodeInGame()
    {
        return g_NetP2P.IsNodeInGame(g_NetP2P.RetLocalNodeID());
    }

    bool CanSendGameMessages()
    {
        return IsLocalNodeInGame() && !IsNetworkOnlyPlayerInGame();
    }

    unsigned char RetHostNodeID()
    {
        return g_NetP2P.RetHostNodeID();
    }

    unsigned char RetNumNodes()
    {
        if (IsNetworkGame())
            return g_NetP2P.RetNumNodes();
        return 1;
    }

    unsigned char RetNumConnectedNodes()
    {
        if (IsNetworkGame())
            return g_NetP2P.RetNumConnectedNodes();
        return 0;
    }
}
