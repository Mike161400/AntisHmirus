#pragma once

#include <windows.h>

bool StartRpcServer(HANDLE stopEvent);
void StopRpcServer();