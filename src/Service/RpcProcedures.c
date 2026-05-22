#include <windows.h>
#include <rpc.h>

#include "AntiShmirusRpc_h.h"

extern HANDLE g_rpcStopEvent;

void StopService(void)
{
    if (g_rpcStopEvent)
    {
        SetEvent(g_rpcStopEvent);
    }

    RpcMgmtStopServerListening(NULL);
}