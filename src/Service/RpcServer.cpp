#include "RpcServer.h"

#include <windows.h>
#include <rpc.h>

#include "AntiShmirusRpc_h.h"

#pragma comment(lib, "Rpcrt4.lib")

namespace
{
    constexpr wchar_t kRpcEndpoint[] = L"AntiShmirusRpcEndpoint";
    bool g_rpcRegistered{};
}

extern "C" HANDLE g_rpcStopEvent{};

extern "C" void* __RPC_USER midl_user_allocate(size_t size)
{
    return ::HeapAlloc(::GetProcessHeap(), 0, size);
}

extern "C" void __RPC_USER midl_user_free(void* ptr)
{
    ::HeapFree(::GetProcessHeap(), 0, ptr);
}

bool StartRpcServer(HANDLE stopEvent)
{
    g_rpcStopEvent = stopEvent;

    RPC_STATUS status = RpcServerUseProtseqEpW(
        reinterpret_cast<RPC_WSTR>(const_cast<wchar_t*>(L"ncalrpc")),
        RPC_C_PROTSEQ_MAX_REQS_DEFAULT,
        reinterpret_cast<RPC_WSTR>(const_cast<wchar_t*>(kRpcEndpoint)),
        nullptr);

    if (status != RPC_S_OK && status != RPC_S_DUPLICATE_ENDPOINT)
    {
        return false;
    }

    status = RpcServerRegisterIf(
        AntiShmirusRpc_v1_0_s_ifspec,
        nullptr,
        nullptr);

    if (status != RPC_S_OK)
    {
        return false;
    }

    g_rpcRegistered = true;

    status = RpcServerListen(
        1,
        RPC_C_LISTEN_MAX_CALLS_DEFAULT,
        FALSE);

    return status == RPC_S_OK || status == RPC_S_ALREADY_LISTENING;
}

void StopRpcServer()
{
    ::RpcMgmtStopServerListening(nullptr);

    if (g_rpcRegistered)
    {
        ::RpcServerUnregisterIf(
            AntiShmirusRpc_v1_0_s_ifspec,
            nullptr,
            FALSE);

        g_rpcRegistered = false;
    }
}