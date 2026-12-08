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

LONG WINAPI VectoredHandler(PEXCEPTION_POINTERS ExceptionInfo)
{
#ifndef _DEBUG
	MessageBoxW(NULL, L"An unexpected error occurred and DeltaEngine2 needs to quit.", L"DeltaEngine2", MB_OK | MB_ICONERROR);
#endif
	return EXCEPTION_EXECUTE_HANDLER;
}

int main()
{
	PVOID veh = AddVectoredExceptionHandler(1, VectoredHandler);
	if (!veh)
	{
		return 1;
	}

	

	RemoveVectoredExceptionHandler(veh);

	return 0;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, PSTR, int)
{
	main();
	return 0;
}