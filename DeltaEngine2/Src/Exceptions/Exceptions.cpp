#include "Exceptions.hpp"

namespace
{
	PVOID g_handler = nullptr;

	LONG WINAPI CatchAllHandler(PEXCEPTION_POINTERS exception_info)
	{
		Logs::GenerateMiniDump(exception_info);
#ifdef _DEBUG
		// Need to add logs here for debug, for now just exit.
#else
		MessageBoxW(NULL, L"An unexpected error occurred and DeltaEngine2 needs to quit.", L"DeltaEngine2", MB_OK | MB_ICONERROR);
#endif
		Utils::QuickExit();
		return EXCEPTION_EXECUTE_HANDLER;
	}
}

namespace Exceptions
{
	void Initialize()
	{
		SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);

		g_handler = AddVectoredExceptionHandler(0, CatchAllHandler);
		if (!g_handler)
		{
#ifdef _DEBUG
			// Need to add logs here for debug, for now just exit.
#endif
			Utils::QuickExit();
		}
	}

	void Cleanup()
	{
		if (g_handler)
		{
			RemoveVectoredExceptionHandler(g_handler);
			g_handler = nullptr;
		}
	}
}