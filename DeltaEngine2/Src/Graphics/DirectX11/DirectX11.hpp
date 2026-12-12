#pragma once
#include <dxgi.h>
#pragma comment(lib, "dxgi.lib")

namespace Graphics::DirectX11
{
	void Initialize();
	void Cleanup();
}