#include "Graphics.hpp"

namespace Graphics
{
	void Initialize(std::optional<API> api)
	{
		if (api)
		{
			switch (api.value())
			{
			case API::DirectX11:
				Graphics::DirectX11::Initialize();
				return;
			case API::OpenGL:
				Graphics::OpenGL::Initialize();
				return;
			case API::Vulkan:
				Graphics::Vulkan::Initialize();
				return;
			default:
				Logs::Error(L"Unknown graphics API.");
				break;
			}
		}


	}

	void Cleanup()
	{

	}
}