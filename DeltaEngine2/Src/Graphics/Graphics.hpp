#pragma once
#include <Windows.h>
#include <optional>

#include "DirectX11/DirectX11.hpp"
#include "OpenGL/OpenGL.hpp"
#include "Vulkan/Vulkan.hpp"
#include "../Logs/Logs.hpp"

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