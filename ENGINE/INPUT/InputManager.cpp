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


#include "InputManager.h"
#include <Windows.h>
#include <math.h>
#include "stdafx.h"
#include "Vector3D.h"


POINT GetMousePos(void)
{
    POINT pos;
    GetCursorPos(&pos);
    return pos;
}

void CenterMousePos(void)
{
    SetCursorPos(SCREEN_WIDTH, SCREEN_HEIGHT);
}


void InputManager::HandleInput(Camera* camera, int windowWidth, int windowHeight)
{
    if (!camera)
    {
        return;
    }

    static bool f1WasPressed = false;

    bool f1Pressed = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;

    if (f1Pressed && !f1WasPressed)
    {
        inputEnabled = !inputEnabled;
    }

    f1WasPressed = f1Pressed;


    if (!inputEnabled)
    {
        return;
    }

    // Update Camera Rotation

    Vector3D cameraRotation = camera->GetRotation();

    POINT mPos = GetMousePos();

    cameraRotation.x -= (mPos.x - SCREEN_WIDTH)  * MOUSE_SPEED;

    cameraRotation.y += (mPos.y - SCREEN_HEIGHT) * MOUSE_SPEED;

    CLAMP(cameraRotation.y, -80.0f, 80.0f);

    CenterMousePos();


    // Keyboard Movement

    Vector3D velocity = {};

    if (::GetAsyncKeyState('W') & 0x8000)
    {
        velocity.x += -sin(DEG2RAD(cameraRotation.x));
        velocity.y += -tan(DEG2RAD(cameraRotation.y));
        velocity.z += -cos(DEG2RAD(cameraRotation.x));
    }

    if (::GetAsyncKeyState('S') & 0x8000)
    {
        velocity.x += sin(DEG2RAD(cameraRotation.x));
        velocity.y += tan(DEG2RAD(cameraRotation.y));
        velocity.z += cos(DEG2RAD(cameraRotation.x));
    }

    if (::GetAsyncKeyState('A') & 0x8000)
    {
        velocity.x += sin(DEG2RAD(cameraRotation.x - 90));
        velocity.z += cos(DEG2RAD(cameraRotation.x - 90));
    }

    if (::GetAsyncKeyState('D') & 0x8000)
    {
        velocity.x += -sin(DEG2RAD(cameraRotation.x - 90));
        velocity.z += -cos(DEG2RAD(cameraRotation.x - 90));
    }


    // Update Camera Position

    Vector3D cameraPosition = camera->GetPosition();

    cameraPosition += velocity.GetNormalized() * 0.05f;


    // Update Camera

    camera->Update(windowWidth, windowHeight, cameraPosition, cameraRotation);
}

bool InputManager::IsInputEnabled() const
{
    return inputEnabled;
}