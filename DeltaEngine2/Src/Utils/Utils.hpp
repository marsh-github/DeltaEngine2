#pragma once
#include <Windows.h>
#include "../Exceptions/Exceptions.hpp"

namespace Utils
{
	void Cleanup();
	void QuickCleanup();
	__declspec(noreturn) void QuickExit();
}