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


#ifndef STDAFX_H
#define STDAFX_H

// Windows
#include <Windows.h>
#include <Windowsx.h>
#include <stdio.h>
#include <assert.h>
#include <direct.h>
#include <sys/stat.h>
#include <mmsystem.h>
#include <memory.h>
#include <float.h>
#include <math.h>

// C++ standard library
#include <fstream>
#include <string>
#include <sstream>
#include <iostream>
#include <vector>
#include <iomanip>
#include <algorithm>

// DirectX 11
#include <d3d11.h>
#include <DXGI.h>
#include <d3dx11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <DirectXCollision.h>
#include <maths.h>

using namespace DirectX;
using namespace std;

#pragma warning(disable : 4800) // disable int to bool warnings
#pragma warning(disable : 4996) // disable security warnings

// Memory helpers
#define SAFE_DELETE(x)       { if (x) { delete (x); (x) = nullptr; } }
#define SAFE_DELETE_ARRAY(x) { if (x) { delete[] (x); (x) = nullptr; } }
#define SAFE_RELEASE(x)      { if (x) { (x)->Release(); (x) = nullptr; } }

// Safe delete LIST of pointers
#define SAFE_DELETE_PLIST(x) { for (int i = 0; i < (x).GetSize(); i++) { SAFE_DELETE((x)[i]); } (x).Erase(); }

#define SAFE_RETURN_IF_NULL(p) \
    if (!(p)) { OutputDebugStringA(#p " is nullptr\n"); return; }

// General limits
#define DEMO_MAX_STRING   256
#define DEMO_MAX_FILENAME 512
#define DEMO_MAX_FILEPATH 4096

// Window / rendering settings
#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define VSYNC_ENABLED 0

// Shader loading
#define USE_SHADER_BIN

// Texture settings
#define NUM_CUSTOM_TEXURES 6

// Renderer defaults
#define CLEAR_COLOR   Color(0.0f, 0.0f, 0.0f, 0.0f)
#define CLEAR_COLOR_BLUE   Color(0.0f, 0.0f, 1.0f, 0.0f)
#define CLEAR_DEPTH   1.0f
#define CLEAR_STENCIL 0

// Scene / instance settings
#define MAX_INSTANCE_OBJECTS 50

#define GLOBAL_X     0.0
#define GLOBAL_Y     0.0
#define GLOBAL_Z     0.0
#define GLOBAL_SCALE 0.0

// Forward declaration
class Renderer;

// Global DirectX objects
extern ID3D11Device* Device;
extern ID3D11DeviceContext* DeviceContext;
extern IDXGISwapChain* SwapChain;

extern unsigned int windowWidth;
extern unsigned int windowHeight;

#define MOUSE_SPEED 0.05f
#define CAMERA_MOVE_SPEED 0.02f

#define START_TIMER(name) \
    auto name = std::chrono::high_resolution_clock::now();

#define END_TIMER(name, label) \
    { \
        auto endTime = std::chrono::high_resolution_clock::now(); \
        double elapsedTime = std::chrono::duration<double, std::milli>(endTime - name).count(); \
        std::cout << label << ": " << elapsedTime << " ms" << std::endl; \
    }


#endif // STDAFX_H
