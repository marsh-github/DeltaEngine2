#include "DirectX11.hpp"
#include <stdexcept>
#include <d3d11_1.h>
#include <dxgi.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace
{
	D3D_DRIVER_TYPE g_driver_type = D3D_DRIVER_TYPE_NULL;
	D3D_FEATURE_LEVEL g_feature_level = D3D_FEATURE_LEVEL_11_0;
	ID3D11Device* g_device = nullptr;
	ID3D11Device1* g_device1 = nullptr;
	ID3D11DeviceContext* g_context = nullptr;
	ID3D11DeviceContext1* g_context1 = nullptr;
	IDXGISwapChain* g_swap_chain = nullptr;
	IDXGISwapChain1* g_swap_chain1 = nullptr;
	ID3D11RenderTargetView* g_render_target_view = nullptr;
	Graphics::DirectX11::Settings g_settings;
}

namespace Graphics::DirectX11
{
	void SetSettings(const Settings& settings)
	{
		if (settings.driver_types.empty() || settings.feature_levels.empty() || settings.buffer_count == 0 || settings.sample_count == 0 || settings.refresh_rate_denominator == 0)
		{
			throw std::invalid_argument("DirectX 11 settings contain an invalid empty or zero value.");
		}

		if ((settings.swap_effect == DXGI_SWAP_EFFECT_FLIP_DISCARD || settings.swap_effect == DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL) && (settings.buffer_count < 2 || settings.sample_count != 1))
		{
			throw std::invalid_argument("Flip-model swap chains require at least two buffers and a sample count of one.");
		}

		g_settings = settings;
	}

	void Initialize(HWND hwnd)
	{
		RECT window_rect;
		GetClientRect(hwnd, &window_rect);

		UINT width = window_rect.right - window_rect.left;
		UINT height = window_rect.bottom - window_rect.top;

		HRESULT device_result;

		for (size_t driver_type_index = 0; driver_type_index < g_settings.driver_types.size(); driver_type_index++)
		{
			g_driver_type = g_settings.driver_types[driver_type_index];
			device_result = D3D11CreateDevice(nullptr, g_driver_type, nullptr, g_settings.device_creation_flags, g_settings.feature_levels.data(), static_cast<UINT>(g_settings.feature_levels.size()), D3D11_SDK_VERSION, &g_device, &g_feature_level, &g_context);

			if (device_result == E_INVALIDARG && g_settings.feature_levels.size() > 1)
			{
				device_result = D3D11CreateDevice(nullptr, g_driver_type, nullptr, g_settings.device_creation_flags, g_settings.feature_levels.data() + 1, static_cast<UINT>(g_settings.feature_levels.size() - 1), D3D11_SDK_VERSION, &g_device, &g_feature_level, &g_context);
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

		IDXGIDevice* dxgi_device = nullptr;
		HRESULT dxgi_result = g_device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgi_device));
		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to query the DXGI device.");
		}

		IDXGIAdapter* dxgi_adapter = nullptr;
		dxgi_result = dxgi_device->GetAdapter(&dxgi_adapter);
		dxgi_device->Release();
		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to get the DXGI adapter.");
		}

		IDXGIFactory1* dxgi_factory = nullptr;
		dxgi_result = dxgi_adapter->GetParent(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&dxgi_factory));
		dxgi_adapter->Release();
		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to get the DXGI factory.");
		}

		IDXGIFactory2* dxgi_factory2 = nullptr;
		dxgi_result = dxgi_factory->QueryInterface(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(&dxgi_factory2));

		if (SUCCEEDED(dxgi_result) && dxgi_factory2)
		{
			dxgi_result = g_device->QueryInterface(__uuidof(ID3D11Device1), reinterpret_cast<void**>(&g_device1));
			if (SUCCEEDED(dxgi_result))
			{
				g_context->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&g_context1));
			}

			DXGI_SWAP_CHAIN_DESC1 swap_chain_desc = {};
			swap_chain_desc.Width = width;
			swap_chain_desc.Height = height;
			swap_chain_desc.Format = g_settings.back_buffer_format;
			swap_chain_desc.Stereo = g_settings.stereo;
			swap_chain_desc.SampleDesc.Count = g_settings.sample_count;
			swap_chain_desc.SampleDesc.Quality = g_settings.sample_quality;
			swap_chain_desc.BufferUsage = g_settings.buffer_usage;
			swap_chain_desc.BufferCount = g_settings.buffer_count;
			swap_chain_desc.Scaling = g_settings.scaling;
			swap_chain_desc.SwapEffect = g_settings.swap_effect;
			swap_chain_desc.AlphaMode = g_settings.alpha_mode;
			swap_chain_desc.Flags = g_settings.swap_chain_flags;

			dxgi_result = dxgi_factory2->CreateSwapChainForHwnd(g_device, hwnd, &swap_chain_desc, nullptr, nullptr, &g_swap_chain1);
			if (SUCCEEDED(dxgi_result))
			{
				dxgi_result = g_swap_chain1->QueryInterface(__uuidof(IDXGISwapChain), reinterpret_cast<void**>(&g_swap_chain));
			}

			dxgi_factory2->Release();
		}
		else
		{
			DXGI_SWAP_CHAIN_DESC swap_chain_desc = {};
			swap_chain_desc.BufferCount = g_settings.buffer_count;
			swap_chain_desc.BufferDesc.Width = width;
			swap_chain_desc.BufferDesc.Height = height;
			swap_chain_desc.BufferDesc.Format = g_settings.back_buffer_format;
			swap_chain_desc.BufferDesc.RefreshRate.Numerator = g_settings.refresh_rate_numerator;
			swap_chain_desc.BufferDesc.RefreshRate.Denominator = g_settings.refresh_rate_denominator;
			swap_chain_desc.BufferUsage = g_settings.buffer_usage;
			swap_chain_desc.OutputWindow = hwnd;
			swap_chain_desc.SampleDesc.Count = g_settings.sample_count;
			swap_chain_desc.SampleDesc.Quality = g_settings.sample_quality;
			swap_chain_desc.Windowed = g_settings.windowed;
			swap_chain_desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
			swap_chain_desc.Flags = g_settings.swap_chain_flags;

			dxgi_result = dxgi_factory->CreateSwapChain(g_device, &swap_chain_desc, &g_swap_chain);
		}

		dxgi_factory->MakeWindowAssociation(hwnd, g_settings.window_association_flags);
		dxgi_factory->Release();

		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to create the swap chain.");
		}

		ID3D11Texture2D* back_buffer = nullptr;
		dxgi_result = g_swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back_buffer));
		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to get the back buffer.");
		}

		dxgi_result = g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target_view);
		back_buffer->Release();
		if (FAILED(dxgi_result))
		{
			throw std::runtime_error("Failed to create the render target view.");
		}

		g_context->OMSetRenderTargets(1, &g_render_target_view, nullptr);

		D3D11_VIEWPORT viewport = {};
		viewport.Width = static_cast<FLOAT>(width);
		viewport.Height = static_cast<FLOAT>(height);
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		g_context->RSSetViewports(1, &viewport);
	}

	HRESULT Clear(const std::array<float, 4>& color)
	{
		if (!g_context || !g_render_target_view)
		{
			return E_HANDLE;
		}

		g_context->ClearRenderTargetView(g_render_target_view, color.data());
		return S_OK;
	}

	HRESULT Present()
	{
		return g_swap_chain ? g_swap_chain->Present(0, 0) : E_HANDLE;
	}

	void Cleanup()
	{
		if (g_context)
		{
			g_context->ClearState();
		}

		if (g_render_target_view)
		{
			g_render_target_view->Release();
			g_render_target_view = nullptr;
		}

		if (g_swap_chain1)
		{
			g_swap_chain1->Release();
			g_swap_chain1 = nullptr;
		}

		if (g_swap_chain)
		{
			g_swap_chain->Release();
			g_swap_chain = nullptr;
		}

		if (g_context1)
		{
			g_context1->Release();
			g_context1 = nullptr;
		}

		if (g_context)
		{
			g_context->Release();
			g_context = nullptr;
		}

		if (g_device1)
		{
			g_device1->Release();
			g_device1 = nullptr;
		}

		if (g_device)
		{
			g_device->Release();
			g_device = nullptr;
		}
	}
}