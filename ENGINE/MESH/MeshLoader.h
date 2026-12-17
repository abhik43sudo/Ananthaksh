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

#ifndef MESH_LOADER_H
#define MESH_LOADER_H

#include <map>
#include <string>

#include "render_states.h"
#include "IMeshFormatLoader.h"
#include "PathManager.h"

class Mesh;

class MeshLoader
{

private:

    std::map<ModelFormat, IMeshFormatLoader*> formatLoaders;

    PathManager* pathManager = nullptr;

public:

    void RegisterLoader(ModelFormat modelFormat, IMeshFormatLoader* loader);

    bool LoadMesh(const std::string& file, ModelFormat modelFormat, Mesh* mesh);

    void SetPathManager(PathManager* manager);

    void Deallocate();
};

#endif