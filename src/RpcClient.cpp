#include "pch.h"
#include "RpcClient.h"

#include <windows.h>
#include <rpc.h>

#include "AntiShmirusRpc_h.h"

#pragma comment(lib, "Rpcrt4.lib")

extern "C" void* __RPC_USER midl_user_allocate(size_t size)
{
    return ::HeapAlloc(::GetProcessHeap(), 0, size);
}

extern "C" void __RPC_USER midl_user_free(void* ptr)
{
    ::HeapFree(::GetProcessHeap(), 0, ptr);
}

bool StopServiceViaRpc()
{
    RPC_WSTR stringBinding = nullptr;
    handle_t binding = nullptr;

    RPC_STATUS status = RpcStringBindingComposeW(
        nullptr,
        reinterpret_cast<RPC_WSTR>(const_cast<wchar_t*>(L"ncalrpc")),
        nullptr,
        reinterpret_cast<RPC_WSTR>(const_cast<wchar_t*>(L"AntiShmirusRpcEndpoint")),
        nullptr,
        &stringBinding);

    if (status != RPC_S_OK)
    {
        return false;
    }

    status = RpcBindingFromStringBindingW(stringBinding, &binding);
    RpcStringFreeW(&stringBinding);

    if (status != RPC_S_OK)
    {
        return false;
    }

    bool ok = true;

    RpcTryExcept
    {
        StopService(binding);
    }
    RpcExcept(1)
    {
        ok = false;
    }
    RpcEndExcept

    RpcBindingFree(&binding);

    return ok;
}