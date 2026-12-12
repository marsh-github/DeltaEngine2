#include "Logs.hpp"
#include "../Utils/Utils.hpp"

namespace
{
	static constexpr LPCWSTR kLogsFolderName = L"Logs";
	static constexpr LPCWSTR kCompactTimestampPattern = L"{:%Y%m%dT%H%M%SZ}";
	static constexpr LPCWSTR kDumpExt = L".dmp";
	static constexpr LPCWSTR kLogExt = L".log";
	static constexpr LPCWSTR kInitMessage = L"DeltaEngine2 Log Initialized\n";
	static constexpr LPCWSTR kFullTimestampPattern = L"{:%Y-%m-%d %H:%M:%S}";
	static constexpr LPCWSTR kLogEntryFormat = L"[{}] [{}] [{}:{}] [{}] {}\n";
	static constexpr LPCWSTR kInfoIdentifier = L"INFO";
	static constexpr LPCWSTR kErrorIdentifier = L"ERROR";
	static constexpr LPCWSTR kErrorCodeFormat = L"Error Code: {} - {}\n";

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
		std::wstring timestamp_string = std::format(kCompactTimestampPattern, now);
		std::wstring log_file_name = timestamp_string + (is_dump ? kDumpExt : kLogExt);

		if (!PathCombineW(log_file_path, logs_folder, log_file_name.c_str()))
		{
			return nullptr;
		}

		return log_file_path;
	}

	std::wstring GetWindowsErrorMessage(DWORD error_code)
	{
		LPWSTR message_buffer = nullptr;
		DWORD size = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error_code, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), reinterpret_cast<LPWSTR>(&message_buffer), 0, nullptr);

		if (size == 0)
		{
			return L"Unknown error";
		}

		std::wstring message(message_buffer, size);
		LocalFree(message_buffer);
		return message;
	}

	std::wstring ToWideString(const char* value)
	{
		constexpr DWORD kFlags = 0;
		constexpr int kStringByteSize = -1;
		constexpr int kStringCharSize = 0;

		int size = MultiByteToWideChar(CP_UTF8, kFlags, value, kStringByteSize, nullptr, kStringCharSize);
		if (size <= 0)
		{
			return L"";
		}

		std::wstring result(size, L'\0');
		MultiByteToWideChar(CP_UTF8, kFlags, value, kStringByteSize, result.data(), size);
		result.pop_back();
		return result;
	}
}

namespace Logs
{
	void GenerateMiniDump(PEXCEPTION_POINTERS exception_info)
	{
		constexpr bool kIsDump = true;

		LPCWSTR log_file_path = GenerateLogFilePath(kIsDump);
		if (!log_file_path)
		{
			return;
		}

		constexpr DWORD kShareMode = 0;

		HANDLE file_handle = CreateFileW(log_file_path, GENERIC_WRITE, kShareMode, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file_handle == INVALID_HANDLE_VALUE)
		{
			return;
		}

		MINIDUMP_EXCEPTION_INFORMATION exception_param;
		exception_param.ThreadId = GetCurrentThreadId();
		exception_param.ExceptionPointers = exception_info;
		exception_param.ClientPointers = TRUE;

#ifdef _DEBUG
		MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file_handle, MiniDumpWithFullMemory, &exception_param, nullptr, nullptr);
#else
		MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file_handle, MiniDumpNormal, &exception_param, nullptr, nullptr);
#endif

		CloseHandle(file_handle);
	}

	void Initialize()
	{
		constexpr bool kIsDump = false;

		LPCWSTR log_file_path = GenerateLogFilePath(kIsDump);
		if (!log_file_path)
		{
			Utils::QuickExit();
		}

		g_log_handle = CreateFileW(log_file_path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (g_log_handle == INVALID_HANDLE_VALUE)
		{
			Utils::QuickExit();
		}

		DWORD bytes_written = 0;
		WriteFile(g_log_handle, kInitMessage, static_cast<DWORD>((sizeof(kInitMessage) / sizeof(wchar_t) - 1) * sizeof(wchar_t)), &bytes_written, nullptr);
	}

	void Cleanup()
	{
		if (g_log_handle != INVALID_HANDLE_VALUE)
		{
			CloseHandle(g_log_handle);
			g_log_handle = INVALID_HANDLE_VALUE;
		}
	}

	void Log(std::wstring_view message, std::source_location location)
	{
		if (g_log_handle == INVALID_HANDLE_VALUE)
		{
			return;
		}

		auto now = std::chrono::system_clock::now();
		std::wstring timestamp_string = std::format(kFullTimestampPattern, now);
		std::wstring log_entry = std::format(kLogEntryFormat, timestamp_string, kInfoIdentifier, ToWideString(location.file_name()), location.line(), ToWideString(location.function_name()), message);

		DWORD bytes_written = 0;
		WriteFile(g_log_handle, log_entry.data(), static_cast<DWORD>(log_entry.size() * sizeof(wchar_t)), &bytes_written, nullptr);
#ifdef _DEBUG
		OutputDebugStringW(log_entry.c_str());
		std::wcout << log_entry << '\n';
#endif
	}

	void Error(std::wstring_view message, std::optional<DWORD> error_code, std::source_location location)
	{
		if (g_log_handle == INVALID_HANDLE_VALUE)
		{
			return;
		}

		auto now = std::chrono::system_clock::now();
		std::wstring timestamp_string = std::format(kFullTimestampPattern, now);
		std::wstring log_entry = std::format(kLogEntryFormat, timestamp_string, kErrorIdentifier, ToWideString(location.file_name()), location.line(), ToWideString(location.function_name()), message);

		DWORD bytes_written = 0;
		WriteFile(g_log_handle, log_entry.data(), static_cast<DWORD>(log_entry.size() * sizeof(wchar_t)), &bytes_written, nullptr);
#ifdef _DEBUG
		OutputDebugStringW(log_entry.c_str());
		std::wcerr << log_entry << '\n';
#endif

		if (error_code.has_value())
		{
			std::wstring error_message = GetWindowsErrorMessage(error_code.value());
			std::wstring error_entry = std::format(kErrorCodeFormat, error_code.value(), error_message);
			WriteFile(g_log_handle, error_entry.data(), static_cast<DWORD>(error_entry.size() * sizeof(wchar_t)), &bytes_written, nullptr);
#ifdef _DEBUG
			OutputDebugStringW(error_entry.c_str());
			std::wcerr << error_entry << '\n';
#endif
		}
	}
}