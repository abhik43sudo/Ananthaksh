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

#ifndef SCENE_LOADER_H
#define SCENE_LOADER_H

#include <string>
#include "PathManager.h"
#include "render_states.h"


class Scene;

class SceneLoader
{
    
private:

    PathManager* pathManager = nullptr;

    bool ReadScalar(const std::string& line, const char* expectedKeyword, float& value);

    bool ReadInteger(const std::string& line, const char* expectedKeyword, int& value);

    bool ReadTriple(const std::string& line, const char* expectedKeyword, float& x, float& y, float& z);

    bool ReadColor(const std::string& line, float& r, float& g, float& b);

    bool ReadModelPath(const std::string &line, std::string &path, ModelFormat &modelFormat);

    bool AddCurrentObject(
        Scene* scene,
        int objectIndex,
        int modelIndex,
        float translationX,
        float translationY,
        float translationZ,
        float objectScale,
        float rotationX,
        float rotationY,
        float rotationZ,
        const std::string& modelPath,
        ModelFormat modelFormat,
        bool hasM,
        bool hasT,
        bool hasS,
        bool hasR,
        bool hasModel,
        PhysicsType physicsType,
        bool hasPhysics);

    bool SceneLoader::ReadPhysicsType(const std::string& line, PhysicsType& type);

public:

    bool LoadScene(const char* szFilename, Scene* scene);

    void SetPathManager(PathManager* manager);
};

#endif
