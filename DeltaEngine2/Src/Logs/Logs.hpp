#pragma once
#include <Windows.h>
#include <iostream>
#include <string>
#include <chrono>
#include <format>
#include <source_location>
#include <optional>

#include <Shlwapi.h>
#pragma comment(lib, "Shlwapi.lib")

#include <DbgHelp.h>
#pragma comment(lib, "Dbghelp.lib")

#include "../Utils/Utils.hpp"

namespace Logs
{
	void GenerateMiniDump(PEXCEPTION_POINTERS exception_info);
	void Initialize();
	void Cleanup();
	void Log(std::wstring_view message, std::source_location location = std::source_location::current());
	void Error(std::wstring_view message, std::optional<DWORD> error_code = std::nullopt, std::source_location location = std::source_location::current());
}