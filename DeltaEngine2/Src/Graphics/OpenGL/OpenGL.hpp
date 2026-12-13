#pragma once
#include <Windows.h>
#include <array>

namespace Graphics::OpenGL
{
	void Initialize();
	HRESULT Clear(const std::array<float, 4>& color);
	HRESULT Present();
	void Cleanup();
}
