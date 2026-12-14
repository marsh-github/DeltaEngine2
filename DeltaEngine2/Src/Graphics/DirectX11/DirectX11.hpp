#pragma once
#include <Windows.h>
#include <array>
#include <d3d11_1.h>
#include <dxgi.h>
#include <vector>

namespace Graphics::DirectX11
{
	struct Settings
	{
#ifdef _DEBUG
		UINT device_creation_flags = D3D11_CREATE_DEVICE_DEBUG;
#else
		UINT device_creation_flags = 0;
#endif

		std::vector<D3D_DRIVER_TYPE> driver_types =
		{
			D3D_DRIVER_TYPE_HARDWARE,
			D3D_DRIVER_TYPE_WARP,
			D3D_DRIVER_TYPE_REFERENCE,
		};

		std::vector<D3D_FEATURE_LEVEL> feature_levels =
		{
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
			D3D_FEATURE_LEVEL_10_1,
			D3D_FEATURE_LEVEL_10_0,
		};

		DXGI_FORMAT back_buffer_format = DXGI_FORMAT_R8G8B8A8_UNORM;
		UINT buffer_count = 2;
		DXGI_USAGE buffer_usage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		UINT sample_count = 1;
		UINT sample_quality = 0;
		UINT refresh_rate_numerator = 60;
		UINT refresh_rate_denominator = 1;
		BOOL windowed = TRUE;
		BOOL stereo = FALSE;
		DXGI_SCALING scaling = DXGI_SCALING_STRETCH;
		DXGI_SWAP_EFFECT swap_effect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		DXGI_ALPHA_MODE alpha_mode = DXGI_ALPHA_MODE_UNSPECIFIED;
		UINT swap_chain_flags = 0;
		UINT window_association_flags = DXGI_MWA_NO_ALT_ENTER;
	};

	void SetSettings(const Settings& settings);
	void Initialize(HWND hwnd);
	HRESULT Resize(uint32_t width, uint32_t height);
	HRESULT Use3DShaders();
	HRESULT Use2DShaders();
	HRESULT Clear(const std::array<float, 4>& color);
	HRESULT Present();
	void Cleanup();
}
