#pragma once
#include <Windows.h>
#include <optional>

namespace Graphics
{
	enum class API
	{
		DirectX11,
		OpenGL,
		Vulkan
	};

	void Initialize(std::optional<API> api = std::nullopt);
	HRESULT SetFullscreen(bool fullscreen);
	void SetFpsCap(unsigned int fps_cap);
	void WaitForFpsCap();
	void Cleanup();
}