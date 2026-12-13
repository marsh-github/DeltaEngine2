#pragma once
#include <Windows.h>
#include <array>
#include <optional>

#include "../Utils/Delegate.hpp"

namespace Graphics
{
	enum class API
	{
		DirectX11,
		OpenGL,
		Vulkan
	};

	struct LoopSettings
	{
		unsigned int fps_cap = 0;
		std::array<float, 4> clear_color = { 0.0f, 0.0f, 0.0f, 1.0f };
		Utils::Delegate<void(double)> on_update = {};
		Utils::Delegate<void(double)> on_render = {};
	};

	void Initialize(std::optional<API> api = std::nullopt);
	int Run(const LoopSettings& settings = {});
	HRESULT Clear(const std::array<float, 4>& color);
	HRESULT Present();
	HRESULT SetFullscreen(bool fullscreen);
	void SetFpsCap(unsigned int fps_cap);
	void WaitForFpsCap();
	void Cleanup();
}
