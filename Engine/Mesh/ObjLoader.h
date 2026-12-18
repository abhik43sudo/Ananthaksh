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

#ifndef OBJLOADER_H
#define OBJLOADER_H

#include "IMeshFormatLoader.h"
#include <string>
#include <vector>
#include "Structinfo.h"
#include "Mesh.h"
#include "PathManager.h"

class ObjLoader : public IMeshFormatLoader
{
private:

    PathManager* pathManager = nullptr;

    float maxX = 0.0f;
    float minX = 0.0f;
    float maxY = 0.0f;
    float minY = 0.0f;
    float maxZ = 0.0f;
    float minZ = 0.0f;

    ID3D11SamplerState* trilinearSampler = nullptr;

public:
    bool Load(const std::string file, Mesh* mesh) override;

    void PrintMeshInfo(Mesh *mesh);
    Texture *LoadTextureFromFile(const char *filePath, ID3D11SamplerState *sampler);
    unsigned int FindOrLoadTexture(std::string file, std::vector<Texture *> &mTextures, ID3D11SamplerState *sampler);
    unsigned int FindOrCreateMaterial(const std::string &name, std::vector<Materials> &mMaterials);
    unsigned int CreateGroup(const std::string &name, std::vector<Group> &mGroups);
    unsigned int CreateSubGroup(const std::string &name, int index, std::vector<Group> &mGroups);
    std::string GetDirectoryPath(std::string path);
    void LoadMaterialLibrary(std::string file, std::vector<Materials> &mMaterials, std::string &mPathModel, 
                            std::vector<Texture *> &mTextures, bool &m_bNeedTangents, ID3D11SamplerState *sampler);

    float GetMaxX() const { return maxX; }
    float GetMinX() const { return minX; }
    float GetMaxY() const { return maxY; }
    float GetMinY() const { return minY; }
    float GetMaxZ() const { return maxZ; }
    float GetMinZ() const { return minZ; }

    void SetPathManager(PathManager* manager);

    void Deallocate();
};

#endif