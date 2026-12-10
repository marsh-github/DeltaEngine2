#include "Exceptions.hpp"

namespace
{
	static constexpr DWORD kCatchAllPriority = 0;
	PVOID g_handler = nullptr;

	LONG WINAPI CatchAllHandler(PEXCEPTION_POINTERS exception_info)
	{
		Logs::GenerateMiniDump(exception_info);
#ifdef _DEBUG
		DWORD exception_code = exception_info && exception_info->ExceptionRecord ? exception_info->ExceptionRecord->ExceptionCode : GetLastError();
		Logs::Error(L"Unhandled vectored exception caught.", exception_code);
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

		g_handler = AddVectoredExceptionHandler(kCatchAllPriority, CatchAllHandler);
		if (!g_handler)
		{
#ifdef _DEBUG
			Logs::Error(L"Failed to register the vectored exception handler.", GetLastError());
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