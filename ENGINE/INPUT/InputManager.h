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


#ifndef INPUT_MANAGER_H
#define INPUT_MANAGER_H

#include "Camera.h"

class InputManager
{
    private:

        bool inputEnabled = true;

    public:

        void HandleInput(Camera* camera, int windowWidth, int windowHeight);

        bool IsInputEnabled() const;
};

#endif