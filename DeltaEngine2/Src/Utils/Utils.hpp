#pragma once
#include <Windows.h>

#include "Delegate.hpp"

namespace Utils
{
	void Cleanup();
	void QuickCleanup();
	__declspec(noreturn) void QuickExit();
}