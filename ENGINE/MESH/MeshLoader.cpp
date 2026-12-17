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

#include "MeshLoader.h"


void MeshLoader::RegisterLoader(ModelFormat modelFormat, IMeshFormatLoader* loader)
{
    if (modelFormat == ModelFormat::UNKNOWN || !loader)
    {
        return;
    }

    formatLoaders[modelFormat] = loader;

    if (pathManager)
    {
        loader->SetPathManager(pathManager);
    }
}


bool MeshLoader::LoadMesh(const std::string& file, ModelFormat modelFormat, Mesh* mesh)
{
    if (!mesh || file.empty() || modelFormat == ModelFormat::UNKNOWN)
    {
        return false;
    }

    auto it = formatLoaders.find(modelFormat);

    if (it == formatLoaders.end() || !it->second)
    {
        return false;
    }

    return it->second->Load(file, mesh);
}


void MeshLoader::SetPathManager(PathManager* manager)
{
    pathManager = manager;

    for (auto& entry : formatLoaders)
    {
        if (entry.second)
        {
            entry.second->SetPathManager(manager);
        }
    }
}


void MeshLoader::Deallocate()
{
    for (auto& entry : formatLoaders)
    {
        if (entry.second)
        {
            entry.second->Deallocate();
        }
    }
}