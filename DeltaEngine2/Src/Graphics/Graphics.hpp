#pragma once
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
	void Cleanup();
}