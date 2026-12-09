#include "Utils.hpp"

namespace Utils
{
	void Cleanup()
	{
		Exceptions::Cleanup();
	}

	void QuickCleanup()
	{
		Exceptions::Cleanup();
	}

	__declspec(noreturn) void QuickExit()
	{
		QuickCleanup();
		ExitProcess(0);
	}
}