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

#include "SceneManager.h"


bool SceneManager::LoadScene(const char* scenePath)
{
    if (scenePath == nullptr)
    {
        return false;
    }

    std::unique_ptr<Scene> newScene(new Scene());

    if (!sceneLoader.LoadScene(scenePath, newScene.get()))
    {
        return false;
    }

    scenes.push_back(std::move(newScene));

    if (activeSceneIndex == -1)
    {
        activeSceneIndex = 0;
    }

    return true;
}


bool SceneManager::SetActiveScene(unsigned int index)
{
    if (index >= scenes.size())
    {
        return false;
    }

    activeSceneIndex = static_cast<int>(index);

    return true;
}


Scene* SceneManager::GetActiveScene()
{
    if (activeSceneIndex < 0 || activeSceneIndex >= static_cast<int>(scenes.size()))
    {
        return nullptr;
    }

    return scenes[activeSceneIndex].get();
}


unsigned int SceneManager::GetSceneCount() const
{
    return static_cast<unsigned int>(scenes.size());
}

Scene* SceneManager::GetScene(unsigned int index)
{
    if (index >= scenes.size())
    {
        return nullptr;
    }

    return scenes[index].get();
}

SceneLoader* SceneManager::GetSceneLoader()
{
    return &sceneLoader;
}

void SceneManager::Deallocate()
{
    for (auto& scene : scenes)
    {
        if (scene)
        {
            scene->Deallocate();
        }
    }

    scenes.clear();

    activeSceneIndex = -1;
}