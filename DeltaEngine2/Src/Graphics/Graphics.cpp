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
	Graphics::QualitySettings g_quality_settings;
	Clock::duration g_frame_interval = Clock::duration::zero();
	Clock::time_point g_next_frame_time = Clock::now();
	Clock::time_point g_quality_sample_start = Clock::now();
	Clock::time_point g_last_quality_change = Clock::now();
	double g_quality_frame_time_sum = 0.0;
	unsigned int g_quality_frame_count = 0;
	bool g_is_fullscreen = false;
	LONG_PTR g_windowed_style = 0;
	WINDOWPLACEMENT g_windowed_placement = { sizeof(WINDOWPLACEMENT) };

	HRESULT LastErrorResult()
	{
		const DWORD kError = GetLastError();
		return kError == ERROR_SUCCESS ? E_FAIL : HRESULT_FROM_WIN32(kError);
	}

	HRESULT SetWindowStyle(HWND hwnd, LONG_PTR style)
	{
		SetLastError(ERROR_SUCCESS);
		if (SetWindowLongPtrW(hwnd, GWL_STYLE, style) == 0)
		{
			const DWORD kError = GetLastError();
			if (kError != ERROR_SUCCESS)
			{
				return HRESULT_FROM_WIN32(kError);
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
				IO::Window::SetResizeCallback({ nullptr, [](void*, uint32_t width, uint32_t height) -> void {
					const HRESULT kResult = Graphics::DirectX11::Resize(width, height);
					if (FAILED(kResult))
					{
						Logs::Error(L"Failed to resize the DirectX 11 back buffer.", static_cast<DWORD>(kResult));
					}
				} });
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
		catch (const std::exception& kException)
		{
			Logs::Error(L"Failed to initialize graphics API: " + std::wstring(kException.what(), kException.what() + strlen(kException.what())));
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

	void ResetQualitySampling()
	{
		g_quality_sample_start = Clock::now();
		g_last_quality_change = g_quality_sample_start;
		g_quality_frame_time_sum = 0.0;
		g_quality_frame_count = 0;
	}

	void UpdateAutomaticQuality(Clock::time_point frame_start, Clock::duration frame_work_time)
	{
		if (g_quality_settings.mode != Graphics::QualityMode::Automatic)
		{
			return;
		}

		g_quality_frame_time_sum += std::chrono::duration<double>(frame_work_time).count();
		++g_quality_frame_count;

		const Clock::time_point kNow = Clock::now();
		if (kNow - g_quality_sample_start < std::chrono::seconds(1))
		{
			return;
		}

		const double kAverageFrameTime = g_quality_frame_count > 0 ? g_quality_frame_time_sum / g_quality_frame_count : 0.0;
		g_quality_sample_start = frame_start;
		g_quality_frame_time_sum = 0.0;
		g_quality_frame_count = 0;

		if (kNow - g_last_quality_change < std::chrono::seconds(1))
		{
			return;
		}

		const double kTargetFrameTime = 1.0 / g_quality_settings.target_fps;
		unsigned int new_level = g_quality_settings.level;
		if (kAverageFrameTime > kTargetFrameTime * 1.05 && new_level > Graphics::kMinimumGraphicsLevel)
		{
			--new_level;
		}
		else if (kAverageFrameTime < kTargetFrameTime * 0.75 && new_level < Graphics::kMaximumGraphicsLevel)
		{
			++new_level;
		}

		if (new_level != g_quality_settings.level)
		{
			g_quality_settings.level = new_level;
			g_last_quality_change = kNow;
			g_quality_settings.on_level_changed.Invoke(new_level);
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

		const Clock::time_point kNow = Clock::now();
		if (g_next_frame_time <= kNow)
		{
			g_next_frame_time = kNow + g_frame_interval;
		}
	}

	HRESULT Use3DShaders()
	{
		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
			return Graphics::DirectX11::Use3DShaders();
		case Graphics::API::OpenGL:
			return Graphics::OpenGL::Use3DShaders();
		case Graphics::API::Vulkan:
			return Graphics::Vulkan::Use3DShaders();
		default:
			return E_HANDLE;
		}
	}

	HRESULT Use2DShaders()
	{
		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
			return Graphics::DirectX11::Use2DShaders();
		case Graphics::API::OpenGL:
			return Graphics::OpenGL::Use2DShaders();
		case Graphics::API::Vulkan:
			return Graphics::Vulkan::Use2DShaders();
		default:
			return E_HANDLE;
		}
	}

	HRESULT Clear(const std::array<float, 4>& kColor)
	{
		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
			return Graphics::DirectX11::Clear(kColor);
		case Graphics::API::OpenGL:
			return Graphics::OpenGL::Clear(kColor);
		case Graphics::API::Vulkan:
			return Graphics::Vulkan::Clear(kColor);
		default:
			return E_HANDLE;
		}
	}

	HRESULT Present()
	{
		switch (g_graphics_api)
		{
		case Graphics::API::DirectX11:
			return Graphics::DirectX11::Present();
		case Graphics::API::OpenGL:
			return Graphics::OpenGL::Present();
		case Graphics::API::Vulkan:
			return Graphics::Vulkan::Present();
		default:
			return E_HANDLE;
		}
	}
}

namespace Graphics
{
	void Initialize(const std::optional<API> kAPI)
	{
		if (kAPI.has_value())
		{
			if (!TryInitializeAPI(kAPI.value()))
			{
				Logs::Error(L"Failed to initialize the requested graphics API.");
				Utils::QuickExit();
			}
			return; // should never switch to automatic, developers expected a specific API
		}

		std::vector<API> fallback_order = GetFallbackOrder();
		for (const auto& kFallbackApi : fallback_order)
		{
			if (kAPI.has_value() && kAPI.value() == kFallbackApi)
			{
				continue;
			}

			if (TryInitializeAPI(kFallbackApi))
			{
				return;
			}
		}

		Logs::Error(L"Failed to initialize any graphics API.");
		Utils::QuickExit();
	}

	int Run(const LoopSettings& kSettings)
	{
		if (!IO::Window::GetHandle() || !IsWindow(IO::Window::GetHandle()))
		{
			Logs::Error(L"Cannot run the graphics loop without a valid window.");
			return 1;
		}

		if (kSettings.quality.mode != QualityMode::Manual && kSettings.quality.mode != QualityMode::Automatic)
		{
			Logs::Error(L"Graphics quality mode is invalid.");
			return 1;
		}

		if (kSettings.quality.level < kMinimumGraphicsLevel || kSettings.quality.level > kMaximumGraphicsLevel)
		{
			Logs::Error(L"Graphics quality level must be between 1 and 10.");
			return 1;
		}

		if (kSettings.quality.target_fps == 0)
		{
			Logs::Error(L"Automatic graphics quality requires a target FPS greater than zero.");
			return 1;
		}

		g_quality_settings = kSettings.quality;
		ResetQualitySampling();
		g_quality_settings.on_level_changed.Invoke(g_quality_settings.level);
		SetFpsCap(kSettings.fps_cap);

		Clock::time_point previous_frame_time = Clock::now();
		int exit_code = 0;

		while (IO::Window::ProcessMessages(&exit_code))
		{
			const Clock::time_point kFrameStart = Clock::now();
			const double kDeltaTime = std::chrono::duration<double>(kFrameStart - previous_frame_time).count();
			previous_frame_time = kFrameStart;

			kSettings.on_update.Invoke(kDeltaTime);
			if (!IO::Window::ProcessMessages(&exit_code))
			{
				return exit_code;
			}

			HRESULT result = Clear(kSettings.clear_color);
			if (FAILED(result))
			{
				Logs::Error(L"Failed to clear the graphics frame.", static_cast<DWORD>(result));
				return 1;
			}

			result = Use3DShaders();
			if (FAILED(result))
			{
				Logs::Error(L"Failed to set the 3D render state.", static_cast<DWORD>(result));
				return 1;
			}
			kSettings.on_render.Invoke(kDeltaTime);

			if (kSettings.on_render_2d.fn)
			{
				result = Use2DShaders();
				if (FAILED(result))
				{
					Logs::Error(L"Failed to set the 2D UI render state.", static_cast<DWORD>(result));
					return 1;
				}
				kSettings.on_render_2d.Invoke(kDeltaTime);
			}

			result = Present();
			if (FAILED(result))
			{
				Logs::Error(L"Failed to present the graphics frame.", static_cast<DWORD>(result));
				return 1;
			}

			UpdateAutomaticQuality(kFrameStart, Clock::now() - kFrameStart);
			WaitForFpsCap();
		}

		return exit_code;
	}

	void SetFpsCap(const unsigned int kFpsCap)
	{
		Clock::duration frame_interval = Clock::duration::zero();
		if (kFpsCap > 0)
		{
			frame_interval = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / kFpsCap));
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

	bool SetQualityMode(const QualityMode kMode)
	{
		if (kMode != QualityMode::Manual && kMode != QualityMode::Automatic)
		{
			return false;
		}

		if (g_quality_settings.mode != kMode)
		{
			g_quality_settings.mode = kMode;
			ResetQualitySampling();
		}
		return true;
	}

	bool SetGraphicsLevel(const unsigned int kLevel)
	{
		if (kLevel < kMinimumGraphicsLevel || kLevel > kMaximumGraphicsLevel)
		{
			return false;
		}

		g_quality_settings.mode = QualityMode::Manual;
		if (g_quality_settings.level != kLevel)
		{
			g_quality_settings.level = kLevel;
			ResetQualitySampling();
			g_quality_settings.on_level_changed.Invoke(kLevel);
		}
		return true;
	}

	bool SetQualityTargetFps(const unsigned int kTargetFps)
	{
		if (kTargetFps == 0)
		{
			return false;
		}

		g_quality_settings.target_fps = kTargetFps;
		ResetQualitySampling();
		return true;
	}

	QualityMode GetQualityMode()
	{
		return g_quality_settings.mode;
	}

	unsigned int GetGraphicsLevel()
	{
		return g_quality_settings.level;
	}

	HRESULT SetFullscreen(const bool kFullscreen)
	{
		const HWND kHWND = IO::Window::GetHandle();
		if (!kHWND || !IsWindow(kHWND))
		{
			return E_HANDLE;
		}

		if (kFullscreen == g_is_fullscreen)
		{
			return S_OK;
		}

		if (kFullscreen)
		{
			WINDOWPLACEMENT placement = { sizeof(WINDOWPLACEMENT) };
			if (!GetWindowPlacement(kHWND, &placement))
			{
				return LastErrorResult();
			}

			const HMONITOR kMonitor = MonitorFromWindow(kHWND, MONITOR_DEFAULTTONEAREST);
			MONITORINFO monitor_info = { sizeof(MONITORINFO) };
			if (!GetMonitorInfoW(kMonitor, &monitor_info))
			{
				return LastErrorResult();
			}

			const LONG_PTR kStyle = GetWindowLongPtrW(kHWND, GWL_STYLE);
			g_windowed_style = kStyle;
			g_windowed_placement = placement;

			HRESULT result = SetWindowStyle(kHWND, (kStyle & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
			if (FAILED(result))
			{
				return result;
			}

			if (!SetWindowPos(kHWND, HWND_TOP, monitor_info.rcMonitor.left, monitor_info.rcMonitor.top, monitor_info.rcMonitor.right - monitor_info.rcMonitor.left, monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER))
			{
				const HRESULT kPositionResult = LastErrorResult();
				SetWindowStyle(kHWND, kStyle);
				return kPositionResult;
			}

			g_is_fullscreen = true;
			return S_OK;
		}

		HRESULT result = SetWindowStyle(kHWND, g_windowed_style);
		if (FAILED(result))
		{
			return result;
		}

		if (!SetWindowPlacement(kHWND, &g_windowed_placement))
		{
			return LastErrorResult();
		}

		if (!SetWindowPos(kHWND, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED))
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