#pragma once
#include <Windows.h>
#include <string>
#include <chrono>
#include <format>

#include <Shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

#include <DbgHelp.h>
#pragma comment(lib, "Dbghelp.lib")

namespace Logs
{
	void GenerateMiniDump(PEXCEPTION_POINTERS exception_info);
	void Initialize();
	void Cleanup();
}