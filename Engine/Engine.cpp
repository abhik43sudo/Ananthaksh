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

#include "Engine.h"
#include "stdafx.h"

bool Engine::Initialize(HINSTANCE hInstance, int nCmdShow)
{
    int status = 0;

    // Initialize window and DirectX device.

    if (!window.Initialize(hInstance, nCmdShow, this))
    {
        Shutdown();

        return false;
    }

    // Initialize UI Manager

    if (!uiManager.Initialize(window.GetHandle(), this))
    {
        Shutdown();
        
        return false;
    }

        
    // Path Manager

    pathManager.Initialize();


    // Load initial scenes.

    sceneManager.GetSceneLoader()->SetPathManager(&pathManager);
    

    if (!sceneManager.LoadScene("./Engine/Scene/Scene1/scenedata.txt"))
    {
        Shutdown();
        
        return false;
    }

    if (!sceneManager.LoadScene("./Engine/Scene/Scene2/scenedata.txt"))
    {
        Shutdown();
        
        return false;
    }


    // Select initial scene.

    if (!sceneManager.SetActiveScene(0))
    {
        Shutdown();
        
        return false;
    }

    renderer.SetPathManager(&pathManager);


    // Assign active scene to Renderer.

    Scene* activeScene = sceneManager.GetActiveScene();

    if (activeScene == nullptr)
    {
        Shutdown();
        
        return false;
    }

    renderer.SetScene(activeScene);


    // Prepare rendering pipeline.

    if (!renderer.Prepare())
    {
        Shutdown();
        
        return false;
    }

    return true;
}


void Engine::Run(void)
{
    window.Run(*this);
}


void Engine::Render(void)
{
    if (window.IsActive())
    {
        inputManager.HandleInput(renderer.GetScene()->GetCamera(), windowWidth, windowHeight);
    }

    renderer.Render();

    uiManager.BeginFrame();

    uiManager.Render();
}


bool Engine::SetActiveScene(unsigned int index)
{
    Scene* scene = sceneManager.GetScene(index);

    if (!scene)
    {
        return false;
    }

    if (!renderer.ActivateScene(scene))
    {
        return false;
    }

    if (!sceneManager.SetActiveScene(index))
    {
        return false;
    }

    return true;
}


SceneManager* Engine::GetSceneManager()
{
    return &sceneManager;
}


void Engine::SetRenderMode(RenderMode mode)
{
    renderer.SetRenderMode(mode);
}

RenderMode Engine::GetRenderMode() const
{
    return renderer.GetRenderMode();
}

void Engine::SetLightingMode(LightingMode mode)
{
    renderer.SetLightingMode(mode);
}

LightingMode Engine::GetLightingMode() const
{
    return renderer.GetLightingMode();
}

void Engine::Shutdown(void)
{
    pathManager.Deallocate();

    uiManager.Shutdown();

    renderer.Deallocate();

    sceneManager.Deallocate();

    window.Shutdown();
}

int Engine::Pick(float mouseX, float mouseY)
{
    return renderer.Pick(mouseX, mouseY);
}

void Engine::Resize(int width, int height)
{
    renderer.Resize(width, height);
   
}
