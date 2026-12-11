#include "Utils.hpp"

namespace Utils
{
	void Cleanup()
	{
		Graphics::Cleanup();
		Exceptions::Cleanup();
		Logs::Cleanup();
	}

	void QuickCleanup()
	{
		Exceptions::Cleanup();
		Logs::Cleanup();
	}

	__declspec(noreturn) void QuickExit()
	{
		QuickCleanup();
		ExitProcess(0);
	}
}