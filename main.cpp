#include "stdafx.h"
#include "Engine.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    Engine engine;

	// debug
	std::ofstream cout("GILog.txt");
	std::cout.rdbuf(cout.rdbuf());
	std::cout << std::fixed << std::setprecision(6);

    std::cout << "C++ standard: " << _MSVC_LANG << std::endl;
    
    if (!engine.Initialize(hInstance, nCmdShow))
    {
        return -1;
    }

    engine.Run();
    
    engine.Shutdown();

    std::cout << "\nEnd" << std::endl;

    return 0;
}