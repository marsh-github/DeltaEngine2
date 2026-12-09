#include "Logs.hpp"

namespace
{
	static constexpr LPCWSTR kLogsFolderName = L"Logs";
	static constexpr LPCWSTR kInitMessage = L"DeltaEngine2 Log Initialized\n";
	static HANDLE g_log_handle = INVALID_HANDLE_VALUE;

	LPCWSTR GetLogsFolder()
	{
		static wchar_t folder_path[MAX_PATH];

		if (!GetModuleFileNameW(nullptr, folder_path, MAX_PATH))
		{
			return nullptr;
		}

		if (!PathRemoveFileSpecW(folder_path))
		{
			return nullptr;
		}

		if (!PathAppendW(folder_path, kLogsFolderName))
		{
			return nullptr;
		}

		if (!CreateDirectoryW(folder_path, nullptr))
		{
			if (GetLastError() != ERROR_ALREADY_EXISTS)
			{
				return nullptr;
			}
		}

		return folder_path;
	}

	LPCWSTR GenerateLogFilePath(bool is_dump)
	{
		static wchar_t log_file_path[MAX_PATH];
		LPCWSTR logs_folder = GetLogsFolder();

		if (!logs_folder)
		{
			return nullptr;
		}

		auto now = std::chrono::system_clock::now();
		std::wstring timestamp_string = std::format(L"{:%Y%m%dT%H%M%SZ}", now);
		std::wstring log_file_name = timestamp_string + (is_dump ? L".dmp" : L".log");

		if (!PathCombineW(log_file_path, logs_folder, log_file_name.c_str()))
		{
			return nullptr;
		}

		return log_file_path;
	}
}

namespace Logs
{
	void GenerateMiniDump(PEXCEPTION_POINTERS exception_info)
	{
		LPCWSTR log_file_path = GenerateLogFilePath(true);
		if (!log_file_path)
		{
			return;
		}

		HANDLE file_handle = CreateFileW(log_file_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file_handle == INVALID_HANDLE_VALUE)
		{
			return;
		}

		MINIDUMP_EXCEPTION_INFORMATION exception_param;
		exception_param.ThreadId = GetCurrentThreadId();
		exception_param.ExceptionPointers = exception_info;
		exception_param.ClientPointers = TRUE;

#ifdef _DEBUG
		BOOL wrote_dump = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file_handle, MiniDumpWithFullMemory, &exception_param, nullptr, nullptr);
#else
		BOOL wrote_dump = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file_handle, MiniDumpNormal, &exception_param, nullptr, nullptr);
#endif

		CloseHandle(file_handle);
		(void)wrote_dump;
	}

	void Initialize()
	{
		LPCWSTR log_file_path = GenerateLogFilePath(false);
		if (!log_file_path)
		{
			return;
		}

		g_log_handle = CreateFileW(log_file_path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (g_log_handle == INVALID_HANDLE_VALUE)
		{
			return;
		}

		DWORD bytes_written = 0;
		WriteFile(g_log_handle, kInitMessage, sizeof(kInitMessage) - 1, &bytes_written, nullptr);
	}

	void Cleanup()
	{
		if (g_log_handle != INVALID_HANDLE_VALUE)
		{
			CloseHandle(g_log_handle);
			g_log_handle = INVALID_HANDLE_VALUE;
		}
	}
}