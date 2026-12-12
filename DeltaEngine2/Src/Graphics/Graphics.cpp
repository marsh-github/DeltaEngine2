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