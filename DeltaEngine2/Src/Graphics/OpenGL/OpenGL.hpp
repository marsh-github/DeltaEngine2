#pragma once
#include <Windows.h>
#include <array>

namespace Graphics::OpenGL
{
	void Initialize();
	HRESULT Use3DShaders();
	HRESULT Use2DShaders();
	HRESULT Clear(const std::array<float, 4>& color);
	HRESULT Present();
	void Cleanup();
}
