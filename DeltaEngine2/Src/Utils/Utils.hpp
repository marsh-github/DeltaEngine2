#pragma once
#include <Windows.h>
#include "../Exceptions/Exceptions.hpp"
#include "../Logs/Logs.hpp"

namespace Utils
{
	void Cleanup();
	void QuickCleanup();
	__declspec(noreturn) void QuickExit();
}