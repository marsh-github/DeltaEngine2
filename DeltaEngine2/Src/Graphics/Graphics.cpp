#include "Graphics.hpp"
#include <chrono>
#include <thread>
#include <vector>

#include "DirectX11/DirectX11.hpp"
#include "OpenGL/OpenGL.hpp"
#include "Vulkan/Vulkan.hpp"
#include "../Logs/Logs.hpp"
#include "../Utils/Utils.hpp"
#include "../IO/IO.hpp"

namespace
{
	using Clock = std::chrono::steady_clock;

	Graphics::API g_graphics_api;
	Clock::duration g_frame_interval = Clock::duration::zero();
	Clock::time_point g_next_frame_time = Clock::now();
	bool g_is_fullscreen = false;
	LONG_PTR g_windowed_style = 0;
	WINDOWPLACEMENT g_windowed_placement = { sizeof(WINDOWPLACEMENT) };

	HRESULT LastErrorResult()
	{
		const DWORD error = GetLastError();
		return error == ERROR_SUCCESS ? E_FAIL : HRESULT_FROM_WIN32(error);
	}

	HRESULT SetWindowStyle(HWND hwnd, LONG_PTR style)
	{
		SetLastError(ERROR_SUCCESS);
		if (SetWindowLongPtrW(hwnd, GWL_STYLE, style) == 0)
		{
			const DWORD error = GetLastError();
			if (error != ERROR_SUCCESS)
			{
				return HRESULT_FROM_WIN32(error);
			}
		}
		return S_OK;
	}

	bool IsVulkanPreferred()
	{
		return false;
	}

	bool TryInitializeAPI(Graphics::API api)
	{
		try
		{
			switch (api)
			{
			case Graphics::API::DirectX11:
				Graphics::DirectX11::Initialize(IO::Window::GetHandle());
				g_graphics_api = Graphics::API::DirectX11;
				return true;
			case Graphics::API::OpenGL:
				Graphics::OpenGL::Initialize();
				g_graphics_api = Graphics::API::OpenGL;
				return true;
			case Graphics::API::Vulkan:
				Graphics::Vulkan::Initialize();
				g_graphics_api = Graphics::API::Vulkan;
				return true;
			default:
				Logs::Error(L"Unknown graphics API.");
				return false;
			}
		}
		catch (const std::exception& e)
		{
			Logs::Error(L"Failed to initialize graphics API: " + std::wstring(e.what(), e.what() + strlen(e.what())));
			return false;
		}
	}

	std::vector<Graphics::API> GetFallbackOrder() {
		if (IsVulkanPreferred())
		{
			return { Graphics::API::Vulkan, Graphics::API::DirectX11, Graphics::API::OpenGL };
		}

		return { Graphics::API::DirectX11, Graphics::API::Vulkan, Graphics::API::OpenGL };
	}
}

namespace Graphics
{
	void Initialize(std::optional<API> api)
	{
		if (api.has_value())
		{
			if (!TryInitializeAPI(api.value()))
			{
				Logs::Error(L"Failed to initialize the requested graphics API.");
				Utils::QuickExit();
			}
			return; // should never switch to automatic, developers expected a specific API
		}

		std::vector<API> fallback_order = GetFallbackOrder();
		for (const auto& fallback_api : fallback_order)
		{
			if (api.has_value() && api.value() == fallback_api)
			{
				continue;
			}

			if (TryInitializeAPI(fallback_api))
			{
				return;
			}
		}

		Logs::Error(L"Failed to initialize any graphics API.");
		Utils::QuickExit();
	}

	HRESULT Clear(const std::array<float, 4>& color)
	{
		switch (g_graphics_api)
		{
		case API::DirectX11:
			return DirectX11::Clear(color);
		case API::OpenGL:
			return OpenGL::Clear(color);
		case API::Vulkan:
			return Vulkan::Clear(color);
		default:
			return E_HANDLE;
		}
	}

	HRESULT Present()
	{
		switch (g_graphics_api)
		{
		case API::DirectX11:
			return DirectX11::Present();
		case API::OpenGL:
			return OpenGL::Present();
		case API::Vulkan:
			return Vulkan::Present();
		default:
			return E_HANDLE;
		}
	}

	int Run(const LoopSettings& settings)
	{
		if (!IO::Window::GetHandle() || !IsWindow(IO::Window::GetHandle()))
		{
			Logs::Error(L"Cannot run the graphics loop without a valid window.");
			return 1;
		}

		SetFpsCap(settings.fps_cap);
		Clock::time_point previous_frame_time = Clock::now();
		int exit_code = 0;

		while (IO::Window::ProcessMessages(&exit_code))
		{
			const Clock::time_point frame_start = Clock::now();
			const double delta_time = std::chrono::duration<double>(frame_start - previous_frame_time).count();
			previous_frame_time = frame_start;

			settings.on_update.Invoke(delta_time);
			if (!IO::Window::ProcessMessages(&exit_code))
			{
				return exit_code;
			}

			HRESULT result = Clear(settings.clear_color);
			if (FAILED(result))
			{
				Logs::Error(L"Failed to clear the graphics frame.", static_cast<DWORD>(result));
				return 1;
			}

			settings.on_render.Invoke(delta_time);

			result = Present();
			if (FAILED(result))
			{
				Logs::Error(L"Failed to present the graphics frame.", static_cast<DWORD>(result));
				return 1;
			}

			WaitForFpsCap();
		}

		return exit_code;
	}

	void SetFpsCap(unsigned int fps_cap)
	{
		Clock::duration frame_interval = Clock::duration::zero();
		if (fps_cap > 0)
		{
			frame_interval = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / fps_cap));
			if (frame_interval == Clock::duration::zero())
			{
				frame_interval = Clock::duration(1);
			}
		}

		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
		case Graphics::API::OpenGL:
		case Graphics::API::Vulkan:
			g_frame_interval = frame_interval;
			g_next_frame_time = Clock::now() + g_frame_interval;
			return;
		default:
			Logs::Error(L"Unknown graphics API.");
			return;
		}
	}

	void WaitForFpsCap()
	{
		if (g_frame_interval == Clock::duration::zero())
		{
			return;
		}

		std::this_thread::sleep_until(g_next_frame_time);
		g_next_frame_time += g_frame_interval;

		const Clock::time_point now = Clock::now();
		if (g_next_frame_time <= now)
		{
			g_next_frame_time = now + g_frame_interval;
		}
	}

	HRESULT SetFullscreen(bool fullscreen)
	{
		const HWND hwnd = IO::Window::GetHandle();
		if (!hwnd || !IsWindow(hwnd))
		{
			return E_HANDLE;
		}

		if (fullscreen == g_is_fullscreen)
		{
			return S_OK;
		}

		if (fullscreen)
		{
			WINDOWPLACEMENT placement = { sizeof(WINDOWPLACEMENT) };
			if (!GetWindowPlacement(hwnd, &placement))
			{
				return LastErrorResult();
			}

			const HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
			MONITORINFO monitor_info = { sizeof(MONITORINFO) };
			if (!GetMonitorInfoW(monitor, &monitor_info))
			{
				return LastErrorResult();
			}

			const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
			g_windowed_style = style;
			g_windowed_placement = placement;

			HRESULT result = SetWindowStyle(hwnd, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
			if (FAILED(result))
			{
				return result;
			}

			if (!SetWindowPos(hwnd, HWND_TOP, monitor_info.rcMonitor.left, monitor_info.rcMonitor.top,
				monitor_info.rcMonitor.right - monitor_info.rcMonitor.left,
				monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top,
				SWP_FRAMECHANGED | SWP_NOOWNERZORDER))
			{
				const HRESULT position_result = LastErrorResult();
				SetWindowStyle(hwnd, style);
				return position_result;
			}

			g_is_fullscreen = true;
			return S_OK;
		}

		HRESULT result = SetWindowStyle(hwnd, g_windowed_style);
		if (FAILED(result))
		{
			return result;
		}

		if (!SetWindowPlacement(hwnd, &g_windowed_placement))
		{
			return LastErrorResult();
		}

		if (!SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED))
		{
			return LastErrorResult();
		}

		g_is_fullscreen = false;
		return S_OK;
	}

	void Cleanup()
	{
		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
			Graphics::DirectX11::Cleanup();
			return;
		case Graphics::API::OpenGL:
			Graphics::OpenGL::Cleanup();
			return;
		case Graphics::API::Vulkan:
			Graphics::Vulkan::Cleanup();
			return;
		default:
			Logs::Error(L"Unknown graphics API.");
			return;
		}
	}
}