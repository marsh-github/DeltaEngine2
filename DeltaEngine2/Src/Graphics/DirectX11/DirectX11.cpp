#include "DirectX11.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <d3d11_1.h>
#include <dxgi.h>
#include <wrl/client.h>
#include "../Shaders/ShaderArchive.hpp"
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
	ID3D11DepthStencilView* g_depth_stencil_view = nullptr;
	ID3D11VertexShader* g_vertex_shader_2d = nullptr;
	ID3D11PixelShader* g_pixel_shader_2d = nullptr;
	ID3D11VertexShader* g_vertex_shader_3d = nullptr;
	ID3D11PixelShader* g_pixel_shader_3d = nullptr;
	ID3D11DepthStencilState* g_depth_enabled_state = nullptr;
	ID3D11DepthStencilState* g_depth_disabled_state = nullptr;
	ID3D11BlendState* g_ui_blend_state = nullptr;
	Graphics::DirectX11::Settings g_settings;

	void InitializeSceneResources(const UINT width, const UINT height)
	{
		Microsoft::WRL::ComPtr<ID3D11Texture2D> depth_texture;
		D3D11_TEXTURE2D_DESC depth_texture_desc = {};
		depth_texture_desc.Width = width;
		depth_texture_desc.Height = height;
		depth_texture_desc.MipLevels = 1;
		depth_texture_desc.ArraySize = 1;
		depth_texture_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depth_texture_desc.SampleDesc.Count = g_settings.sample_count;
		depth_texture_desc.SampleDesc.Quality = g_settings.sample_quality;
		depth_texture_desc.Usage = D3D11_USAGE_DEFAULT;
		depth_texture_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		HRESULT result = g_device->CreateTexture2D(&depth_texture_desc, nullptr, &depth_texture);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the scene depth buffer.");
		}

		Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depth_stencil_view;
		D3D11_DEPTH_STENCIL_VIEW_DESC depth_view_desc = {};
		depth_view_desc.Format = depth_texture_desc.Format;
		depth_view_desc.ViewDimension = g_settings.sample_count > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
		result = g_device->CreateDepthStencilView(depth_texture.Get(), &depth_view_desc, &depth_stencil_view);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the scene depth-stencil view.");
		}

		std::wstring executable_path(32768, L'\0');
		const DWORD path_size = GetModuleFileNameW(nullptr, executable_path.data(), static_cast<DWORD>(executable_path.size()));
		if (path_size == 0 || path_size >= executable_path.size())
		{
			throw std::runtime_error("Failed to locate the executable for loading the DirectX 11 shader archive.");
		}
		executable_path.resize(path_size);
		const std::filesystem::path archive_path = std::filesystem::path(executable_path).parent_path() / L"Assets" / L"Shaders" / L"shaders_d3d11.pack";
		std::vector<std::byte> archive_contents;
		Graphics::Shaders::ShaderIndex shader_index;
		Graphics::Shaders::LoadShaderArchive(archive_path, archive_contents, shader_index);

		Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader_2d;
		Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader_2d;
		Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader_3d;
		Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader_3d;
		const auto shader_2d_vertex = Graphics::Shaders::GetShader(archive_contents, shader_index, "2DVertex_vs");
		const auto shader_2d_pixel = Graphics::Shaders::GetShader(archive_contents, shader_index, "2DFragment_ps");
		const auto shader_3d_vertex = Graphics::Shaders::GetShader(archive_contents, shader_index, "3DVertex_vs");
		const auto shader_3d_pixel = Graphics::Shaders::GetShader(archive_contents, shader_index, "3DFragment_ps");

		result = g_device->CreateVertexShader(shader_2d_vertex.data(), shader_2d_vertex.size(), nullptr, &vertex_shader_2d);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the DirectX 11 2D vertex shader.");
		}
		result = g_device->CreatePixelShader(shader_2d_pixel.data(), shader_2d_pixel.size(), nullptr, &pixel_shader_2d);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the DirectX 11 2D pixel shader.");
		}
		result = g_device->CreateVertexShader(shader_3d_vertex.data(), shader_3d_vertex.size(), nullptr, &vertex_shader_3d);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the DirectX 11 3D vertex shader.");
		}
		result = g_device->CreatePixelShader(shader_3d_pixel.data(), shader_3d_pixel.size(), nullptr, &pixel_shader_3d);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the DirectX 11 3D pixel shader.");
		}

		Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_enabled_state;
		D3D11_DEPTH_STENCIL_DESC depth_enabled_desc = {};
		depth_enabled_desc.DepthEnable = TRUE;
		depth_enabled_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
		depth_enabled_desc.DepthFunc = D3D11_COMPARISON_LESS;
		depth_enabled_desc.StencilEnable = FALSE;
		result = g_device->CreateDepthStencilState(&depth_enabled_desc, &depth_enabled_state);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the 3D depth-stencil state.");
		}

		Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_disabled_state;
		D3D11_DEPTH_STENCIL_DESC depth_disabled_desc = {};
		depth_disabled_desc.DepthEnable = FALSE;
		depth_disabled_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		depth_disabled_desc.DepthFunc = D3D11_COMPARISON_ALWAYS;
		depth_disabled_desc.StencilEnable = FALSE;
		result = g_device->CreateDepthStencilState(&depth_disabled_desc, &depth_disabled_state);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the 2D depth-stencil state.");
		}

		Microsoft::WRL::ComPtr<ID3D11BlendState> ui_blend_state;
		D3D11_BLEND_DESC blend_desc = {};
		blend_desc.RenderTarget[0].BlendEnable = TRUE;
		blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
		blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
		blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
		blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
		blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
		blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		result = g_device->CreateBlendState(&blend_desc, &ui_blend_state);
		if (FAILED(result))
		{
			throw std::runtime_error("Failed to create the 2D alpha-blend state.");
		}

		g_depth_stencil_view = depth_stencil_view.Detach();
		g_vertex_shader_2d = vertex_shader_2d.Detach();
		g_pixel_shader_2d = pixel_shader_2d.Detach();
		g_vertex_shader_3d = vertex_shader_3d.Detach();
		g_pixel_shader_3d = pixel_shader_3d.Detach();
		g_depth_enabled_state = depth_enabled_state.Detach();
		g_depth_disabled_state = depth_disabled_state.Detach();
		g_ui_blend_state = ui_blend_state.Detach();
		g_context->OMSetRenderTargets(1, &g_render_target_view, g_depth_stencil_view);
		g_context->VSSetShader(g_vertex_shader_3d, nullptr, 0);
		g_context->PSSetShader(g_pixel_shader_3d, nullptr, 0);
		g_context->OMSetDepthStencilState(g_depth_enabled_state, 0);
	}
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

		InitializeSceneResources(width, height);
	}

	HRESULT Resize(uint32_t width, uint32_t height)
	{
		if (!g_context || !g_swap_chain || !g_device)
		{
			return E_HANDLE;
		}

		if (width == 0 || height == 0)
		{
			return S_OK;
		}

		g_context->OMSetRenderTargets(0, nullptr, nullptr);

		if (g_render_target_view)
		{
			g_render_target_view->Release();
			g_render_target_view = nullptr;
		}

		if (g_depth_stencil_view)
		{
			g_depth_stencil_view->Release();
			g_depth_stencil_view = nullptr;
		}

		HRESULT result = g_swap_chain->ResizeBuffers(g_settings.buffer_count, width, height, DXGI_FORMAT_UNKNOWN, g_settings.swap_chain_flags);
		if (FAILED(result))
		{
			return result;
		}

		ID3D11Texture2D* back_buffer = nullptr;
		result = g_swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back_buffer));
		if (FAILED(result))
		{
			return result;
		}

		result = g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target_view);
		back_buffer->Release();
		if (FAILED(result))
		{
			return result;
		}

		D3D11_TEXTURE2D_DESC depth_texture_desc = {};
		depth_texture_desc.Width = width;
		depth_texture_desc.Height = height;
		depth_texture_desc.MipLevels = 1;
		depth_texture_desc.ArraySize = 1;
		depth_texture_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depth_texture_desc.SampleDesc.Count = g_settings.sample_count;
		depth_texture_desc.SampleDesc.Quality = g_settings.sample_quality;
		depth_texture_desc.Usage = D3D11_USAGE_DEFAULT;
		depth_texture_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		ID3D11Texture2D* depth_texture = nullptr;
		result = g_device->CreateTexture2D(&depth_texture_desc, nullptr, &depth_texture);
		if (FAILED(result))
		{
			return result;
		}

		D3D11_DEPTH_STENCIL_VIEW_DESC depth_view_desc = {};
		depth_view_desc.Format = depth_texture_desc.Format;
		depth_view_desc.ViewDimension = g_settings.sample_count > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
		result = g_device->CreateDepthStencilView(depth_texture, &depth_view_desc, &g_depth_stencil_view);
		depth_texture->Release();
		if (FAILED(result))
		{
			return result;
		}

		g_context->OMSetRenderTargets(1, &g_render_target_view, g_depth_stencil_view);

		D3D11_VIEWPORT viewport = {};
		viewport.Width = static_cast<FLOAT>(width);
		viewport.Height = static_cast<FLOAT>(height);
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		g_context->RSSetViewports(1, &viewport);

		return S_OK;
	}

	HRESULT Use3DShaders()
	{
		if (!g_context || !g_vertex_shader_3d || !g_pixel_shader_3d || !g_depth_enabled_state)
		{
			return E_HANDLE;
		}

		g_context->VSSetShader(g_vertex_shader_3d, nullptr, 0);
		g_context->PSSetShader(g_pixel_shader_3d, nullptr, 0);
		g_context->OMSetDepthStencilState(g_depth_enabled_state, 0);
		g_context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
		return S_OK;
	}

	HRESULT Use2DShaders()
	{
		if (!g_context || !g_vertex_shader_2d || !g_pixel_shader_2d || !g_depth_disabled_state || !g_ui_blend_state)
		{
			return E_HANDLE;
		}

		g_context->VSSetShader(g_vertex_shader_2d, nullptr, 0);
		g_context->PSSetShader(g_pixel_shader_2d, nullptr, 0);
		g_context->OMSetDepthStencilState(g_depth_disabled_state, 0);
		g_context->OMSetBlendState(g_ui_blend_state, nullptr, 0xffffffff);
		return S_OK;
	}

	HRESULT Clear(const std::array<float, 4>& color)
	{
		if (!g_context || !g_render_target_view)
		{
			return E_HANDLE;
		}

		g_context->ClearRenderTargetView(g_render_target_view, color.data());
		if (g_depth_stencil_view)
		{
			g_context->ClearDepthStencilView(g_depth_stencil_view, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
		}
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

		if (g_depth_stencil_view)
		{
			g_depth_stencil_view->Release();
			g_depth_stencil_view = nullptr;
		}

		if (g_vertex_shader_2d)
		{
			g_vertex_shader_2d->Release();
			g_vertex_shader_2d = nullptr;
		}

		if (g_pixel_shader_2d)
		{
			g_pixel_shader_2d->Release();
			g_pixel_shader_2d = nullptr;
		}

		if (g_vertex_shader_3d)
		{
			g_vertex_shader_3d->Release();
			g_vertex_shader_3d = nullptr;
		}

		if (g_pixel_shader_3d)
		{
			g_pixel_shader_3d->Release();
			g_pixel_shader_3d = nullptr;
		}

		if (g_depth_enabled_state)
		{
			g_depth_enabled_state->Release();
			g_depth_enabled_state = nullptr;
		}

		if (g_depth_disabled_state)
		{
			g_depth_disabled_state->Release();
			g_depth_disabled_state = nullptr;
		}

		if (g_ui_blend_state)
		{
			g_ui_blend_state->Release();
			g_ui_blend_state = nullptr;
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