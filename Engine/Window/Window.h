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


#ifndef WINDOW_H
#define WINDOW_H

#include "stdafx.h"

class Engine;

class Window
{

    private:

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    void ToggleFullscreen();
    bool CreateDevice();



    HWND hwnd = nullptr;
    HINSTANCE hInstance = nullptr;
    Engine* engine = nullptr;

    bool activeWindow = false;
    bool escapeKeyPressed = false;
    bool fullscreen = false;

    DWORD windowStyle = 0;
    WINDOWPLACEMENT previousWindowPlacement = { sizeof(WINDOWPLACEMENT) };

    public:

    bool Initialize(HINSTANCE hInstance, int nCmdShow, Engine* engine);
    void Run(Engine& engine);
    void Shutdown();

    HWND GetHandle() const;

    bool IsActive() const;
};

#endif // WINDOW_H
