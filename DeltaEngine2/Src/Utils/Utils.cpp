#include "Utils.hpp"
#include <Windows.h>

#include "../Exceptions/Exceptions.hpp"
#include "../Logs/Logs.hpp"
#include "../Graphics/Graphics.hpp"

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