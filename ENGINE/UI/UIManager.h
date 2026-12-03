#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include <Windows.h>
#include <d3d11.h>

class Engine;

class UIManager
{
    private:

        Engine *engine = nullptr;

        int selectedScene = 0;

    public:

        bool Initialize(HWND hwnd, Engine *engine);

        void BeginFrame();
        
        void Render();

        void Shutdown();
};

#endif