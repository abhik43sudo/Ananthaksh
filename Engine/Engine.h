/*
 * Ananthaksh - C++ Game Engine
 * Copyright (C) 2026 Abhijit Pramod Kulkarni
 *
 * This program is free software: you can redistribute it
 * and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software
 * Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will
 * be useful, but WITHOUT ANY WARRANTY.
 *
 * See the LICENSE file for details.
 */


#ifndef ENGINE_H
#define ENGINE_H

#include <Windows.h>
#include "SceneManager.h"
#include "Renderer.h"
#include "Window.h"
#include "UIManager.h"
#include "InputManager.h"
#include "PathManager.h"
#include "render_states.h"

class Engine
{

private:
    
    Window window;

    SceneManager sceneManager;

    Renderer renderer;

    UIManager uiManager;

    InputManager inputManager;

    PathManager pathManager;

public:

    bool Initialize(HINSTANCE hInstance, int nCmdShow);

    void Run(void);

    void Render(void);

    void Shutdown(void);

    int Pick(float mouseX, float mouseY);
    
    void Resize(int width, int height);

    bool SetActiveScene(unsigned int index);

    void SetRenderMode(RenderMode mode);

    RenderMode GetRenderMode() const;

    void SetLightingMode(LightingMode mode);

    LightingMode GetLightingMode() const;

    SceneManager* GetSceneManager();

};  

#endif // ENGINE_H
