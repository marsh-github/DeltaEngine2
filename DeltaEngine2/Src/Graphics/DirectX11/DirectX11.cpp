#include "DirectX11.hpp"
#include <stdexcept>
#include <d3d11_1.h>
#include <dxgi.h>
#pragma comment(lib, "dxgi.lib")

namespace
{
	D3D_DRIVER_TYPE g_driver_type = D3D_DRIVER_TYPE_NULL;
	D3D_FEATURE_LEVEL g_feature_level = D3D_FEATURE_LEVEL_11_0;
	ID3D11Device* g_device = nullptr;
	ID3D11DeviceContext* g_context = nullptr;
}

namespace Graphics::DirectX11
{
	void Initialize(HWND hwnd)
	{
		RECT window_rect;
		GetClientRect(hwnd, &window_rect);

		UINT width = window_rect.right - window_rect.left;
		UINT height = window_rect.bottom - window_rect.top;

#ifdef _DEBUG
		constexpr UINT kCreateDeviceFlags = D3D11_CREATE_DEVICE_DEBUG;
#else
		constexpr UINT kCreateDeviceFlags = 0;
#endif

		D3D_DRIVER_TYPE driver_types[] =
		{
			D3D_DRIVER_TYPE_HARDWARE,
			D3D_DRIVER_TYPE_WARP,
			D3D_DRIVER_TYPE_REFERENCE,
		};

		D3D_FEATURE_LEVEL feature_levels[] =
		{
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
			D3D_FEATURE_LEVEL_10_1,
			D3D_FEATURE_LEVEL_10_0,
		};

		constexpr UINT kNumDriverTypes = ARRAYSIZE(driver_types);
		constexpr UINT kNumFeatureLevels = ARRAYSIZE(feature_levels);

		HRESULT device_result;

		for (UINT driver_type_index = 0; driver_type_index < kNumDriverTypes; driver_type_index++)
		{
			g_driver_type = driver_types[driver_type_index];
			device_result = D3D11CreateDevice(nullptr, g_driver_type, nullptr, kCreateDeviceFlags, feature_levels, kNumFeatureLevels, D3D11_SDK_VERSION, &g_device, &g_feature_level, &g_context);

			if (device_result == E_INVALIDARG)
			{
				device_result = D3D11CreateDevice(nullptr, g_driver_type, nullptr, kCreateDeviceFlags, &feature_levels[1], kNumFeatureLevels - 1, D3D11_SDK_VERSION, &g_device, &g_feature_level, &g_context);
			}

			if (SUCCEEDED(device_result))
			{
				break;
			}
		}

		if (FAILED(device_result))
		{
			throw std::runtime_error("Failed to create DirectX 11 device.");
		}
	}

	void Cleanup()
	{
		if (g_context)
		{
			g_context->Release();
			g_context = nullptr;
		}

		if (g_device)
		{
			g_device->Release();
			g_device = nullptr;
		}
	}
}