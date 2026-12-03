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

#ifndef SCENEMANAGER_H
#define SCENEMANAGER_H

#include <memory>
#include <vector>

#include "Scene.h"
#include "SceneLoader.h"

class SceneManager
{
private:

    std::vector<std::unique_ptr<Scene>> scenes;

    int activeSceneIndex = -1;

    SceneLoader sceneLoader;

public:

    bool LoadScene(const char* scenePath);

    bool SetActiveScene(unsigned int index);

    Scene* GetActiveScene();

    unsigned int GetSceneCount() const;

    Scene* GetScene(unsigned int index);
    
    SceneLoader* GetSceneLoader();
    
    void Deallocate();
};

#endif