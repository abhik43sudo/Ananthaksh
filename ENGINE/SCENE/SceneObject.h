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

#ifndef SCENE_OBJECT_H
#define SCENE_OBJECT_H

#include <string>
#include "Structinfo.h"
#include "Mesh.h"
#include "Vector3D.h"
#include "render_states.h"

class MeshLoader;
class MeshRenderer;

class SceneObject
{
private:

    PhysicsType physicsType = PhysicsType::NONE;

    std::string modelPath;
    ModelFormat modelFormat;
    Mesh mesh;

    Vector3D translation;
    float scale;
    Vector3D rotation;

public:

    SceneObject();

    void SetModelPath(const std::string& path);
    const std::string& GetModelPath() const;

    void SetTranslation(const Vector3D& value);
    const Vector3D& GetTranslation() const;

    void SetScale(float value);
    float GetScale() const;

    void SetRotation(const Vector3D& value);
    const Vector3D& GetRotation() const;

    Mesh* GetMesh();

    bool Load(MeshLoader* meshLoader);
    bool Prepare(MeshRenderer* meshRenderer);

    void SetPhysicsType(PhysicsType type);
    PhysicsType GetPhysicsType() const;

    void SetModelFormat(ModelFormat format);
    ModelFormat GetModelFormat() const;

    void Deallocate();
};

#endif