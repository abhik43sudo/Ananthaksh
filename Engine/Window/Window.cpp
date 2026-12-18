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


#include "Window.h"
#include "Engine.h"
#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "resource.h"

ID3D11Device* Device = nullptr;
ID3D11DeviceContext* DeviceContext = nullptr;
IDXGISwapChain* SwapChain = nullptr;

unsigned int windowWidth = SCREEN_WIDTH;
unsigned int windowHeight = SCREEN_HEIGHT;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

bool Window::Initialize(HINSTANCE instance, int nCmdShow, Engine* engineInstance)
{
    hInstance = instance;
    engine = engineInstance;

    const TCHAR className[] = TEXT("Direct3D11");

    WNDCLASSEX windowClass = {};
    windowClass.cbSize = sizeof(WNDCLASSEX);
    windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = hInstance;
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.lpszClassName = className;
    windowClass.hIconSm = windowClass.hIcon;

    if (!RegisterClassEx(&windowClass))
        return false;

    hwnd = CreateWindow(
        className,
        TEXT("Ananthaksh..."),
        WS_OVERLAPPEDWINDOW,
        10,
        10,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        nullptr,
        nullptr,
        hInstance,
        this);

    if (!hwnd)
        return false;

    RECT windowRect;
    GetWindowRect(hwnd, &windowRect);

    int windowWidth = windowRect.right - windowRect.left;
    int windowHeight = windowRect.bottom - windowRect.top;

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int x = (screenWidth - windowWidth) / 2;
    int y = (screenHeight - windowHeight) / 2;

    SetWindowPos(
        hwnd,
        NULL,
        x,
        y,
        0,
        0,
        SWP_NOSIZE | SWP_NOZORDER
    );

    ShowCursor(true);
    ShowWindow(hwnd, nCmdShow);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);

    if (!CreateDevice())
    {
        Shutdown();
        return false;
    }

    return true;
}

bool Window::CreateDevice()
{
    DXGI_SWAP_CHAIN_DESC desc = {};
    desc.BufferDesc.Width = SCREEN_WIDTH;
    desc.BufferDesc.Height = SCREEN_HEIGHT;
    desc.BufferDesc.RefreshRate.Numerator = 60;
    desc.BufferDesc.RefreshRate.Denominator = 1;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
    desc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.OutputWindow = hwnd;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    UINT createDeviceFlags = D3D11_CREATE_DEVICE_SINGLETHREADED;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        &desc,
        &SwapChain,
        &Device,
        nullptr,
        &DeviceContext);

    if (FAILED(hr))
    {
        MessageBox(hwnd, TEXT("Failed to create a DX11 Device!"), TEXT("ERROR"), MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    if (Device->GetFeatureLevel() != D3D_FEATURE_LEVEL_11_0)
    {
        MessageBox(hwnd, TEXT("Feature Level 11.0 not supported!"), TEXT("ERROR"), MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    return true;
}


void Window::Run(Engine &engine)
{
    MSG message = {};

    bool done = false;

    // Game Loop

    while (!done)
    {
        if (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
            {
                done = true;
            }
            else
            {
                TranslateMessage(&message);

                DispatchMessage(&message);
            }
        }
        else
        {
            if (activeWindow && escapeKeyPressed)
            {
                done = true;

                continue;
            }

            engine.Render();

            if (SwapChain)
            {
                SwapChain->Present(VSYNC_ENABLED, 0);
            }
        }
    }
}


void Window::ToggleFullscreen()
{
    MONITORINFO monitorInfo = {};
    monitorInfo.cbSize = sizeof(MONITORINFO);

    if (!fullscreen)
    {
        windowStyle = GetWindowLong(hwnd, GWL_STYLE);

        if (windowStyle & WS_OVERLAPPEDWINDOW)
        {
            if (GetWindowPlacement(hwnd, &previousWindowPlacement) &&
                GetMonitorInfo(MonitorFromWindow(hwnd, MONITORINFOF_PRIMARY), &monitorInfo))
            {
                SetWindowLong(hwnd, GWL_STYLE, windowStyle & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(
                    hwnd,
                    HWND_TOP,
                    monitorInfo.rcMonitor.left,
                    monitorInfo.rcMonitor.top,
                    monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                    monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                    SWP_NOZORDER | SWP_FRAMECHANGED);
            }
        }

        ShowCursor(FALSE);
        fullscreen = true;
    }
    else
    {
        SetWindowLong(hwnd, GWL_STYLE, windowStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &previousWindowPlacement);
        SetWindowPos(
            hwnd,
            HWND_TOP,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOOWNERZORDER | SWP_NOZORDER | SWP_FRAMECHANGED);

        ShowCursor(TRUE);
        fullscreen = false;
    }
}

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    Window* window = reinterpret_cast<Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    if (ImGui_ImplWin32_WndProcHandler(hwnd, message, wParam, lParam))
    {
        return true;
    }

    if (message == WM_NCCREATE)
    {
        CREATESTRUCT* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = static_cast<Window*>(createStruct->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        window->hwnd = hwnd;
    }

    if (!window)
        return DefWindowProc(hwnd, message, wParam, lParam);

    switch (message)
    {
    case WM_ACTIVATE:
        window->activeWindow = (HIWORD(wParam) == 0);
        break;

    case WM_SIZE:


        if (wParam != SIZE_MINIMIZED)
        {
            windowWidth = LOWORD(lParam);
            windowHeight = HIWORD(lParam);

            if (DeviceContext && window->engine && windowWidth > 0 && windowHeight > 0) window->engine->Resize(windowWidth, windowHeight);
        }
        
        return 0;

        break;

    case WM_KEYDOWN:
        switch (wParam)
        {
        case VK_ESCAPE:
            window->escapeKeyPressed = true;
            break;

        case 'F':
            window->ToggleFullscreen();
            break;
        }
        break;

    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;

    case WM_LBUTTONDOWN:
    
        if (window->engine)
        {
            if (!ImGui::GetIO().WantCaptureMouse)
            {
                float mouseX = static_cast<float>(GET_X_LPARAM(lParam));
                float mouseY = static_cast<float>(GET_Y_LPARAM(lParam));
                window->engine->Pick(mouseX, mouseY);
            }
        }

        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

bool Window::IsActive() const
{
    return activeWindow;
}

void Window::Shutdown()
{
    if (DeviceContext)
    {
        DeviceContext->ClearState();
        DeviceContext->Flush();
        DeviceContext->Release();
        DeviceContext = nullptr;
    }

    if (SwapChain)
    {
        SwapChain->Release();
        SwapChain = nullptr;
    }

    if (Device)
    {
        Device->Release();
        Device = nullptr;
    }

    if (hwnd)
    {
        DestroyWindow(hwnd);
        hwnd = nullptr;
    }

    engine = nullptr;
}

HWND Window::GetHandle() const
{
    return hwnd;
}
