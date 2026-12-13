#include "Source.hpp"
#include <Windows.h>

#include "Exceptions/Exceptions.hpp"
#include "Graphics/Graphics.hpp"
#include "IO/IO.hpp"
#include "Logs/Logs.hpp"
#include "Utils/Utils.hpp"
#include "../resource.h"

/*
*
* This was made by marsh on GitHub
* https://github.com/marsh-github
*
* This was a continuation to my older project, DeltaEngine, which was made in 2024 while I was still learning about C++.
* Instead of OpenGL, this project uses DirectX 11 and is made for Windows only.
* Feel free to fork it or tweak it
* 
* DeltaEngine:
* https://github.com/marsh-github/DeltaEngine/
*
*/

int main()
{
	Logs::Initialize();
	Exceptions::Initialize();

	Logs::Log(L"Creating window...");

	if (IO::Window::Create(GetModuleHandleW(nullptr), L"DeltaEngine2WindowClass", LoadIcon(GetModuleHandleW(nullptr), MAKEINTRESOURCE(IDI_ICON1)), L"DeltaEngine2", 800, 600, true) != S_OK)
	{
		Logs::Error(L"Failed to create the window.", GetLastError());
		Utils::Cleanup();
		return 1;
	}

	Logs::Log(L"Initializing graphics engine...");

	Graphics::Initialize();

	const int exit_code = Graphics::Run();
	Utils::Cleanup();
	return exit_code;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, PSTR, int)
{
	return main();
}
