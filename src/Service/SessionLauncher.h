#pragma once

#include <windows.h>

void LaunchGuiInAllUserSessions();
void LaunchGuiInSession(DWORD sessionId);
void TerminateStartedGuiProcesses();