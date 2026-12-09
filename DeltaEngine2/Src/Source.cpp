#include "Source.hpp"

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

	Utils::Cleanup();
	return 0;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param)
{
	switch (msg)
	{
	case WM_CLOSE:
		DestroyWindow(hwnd);
		return 0;

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;

	default:
		return DefWindowProcW(hwnd, msg, w_param, l_param);
	}
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, PSTR, int)
{
	main();
	return 0;
}