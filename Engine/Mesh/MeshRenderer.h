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

#ifndef MESH_RENDERER_H
#define MESH_RENDERER_H

#include "LoadShader.h"
#include "Structinfo.h"

class Mesh;
class Renderer;

class MeshRenderer
{

private:

    Renderer* renderer = nullptr;

    bool createLayoutAndBuffers(Mesh *mesh);

    void sortArrays(Mesh *mesh);

public:

    bool PrepareToRender(Mesh *mesh);

    void SetRenderer(Renderer* renderer);

    void Deallocate();
    
};

#endif
