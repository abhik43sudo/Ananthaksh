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

#include "SceneObject.h"
#include "MeshLoader.h"
#include "MeshRenderer.h"


SceneObject::SceneObject()
    : translation(0.0f, 0.0f, 0.0f),
      scale(1.0f),
      rotation(0.0f, 0.0f, 0.0f)
{
}

void SceneObject::SetPhysicsType(PhysicsType type)
{
    physicsType = type;
}

PhysicsType SceneObject::GetPhysicsType() const
{
    return physicsType;
}

void SceneObject::SetModelPath(const std::string& path)
{
    modelPath = path;
}


const std::string& SceneObject::GetModelPath() const
{
    return modelPath;
}


void SceneObject::SetTranslation(const Vector3D& value)
{
    translation = value;
}


const Vector3D& SceneObject::GetTranslation() const
{
    return translation;
}


void SceneObject::SetScale(float value)
{
    scale = value;
}


float SceneObject::GetScale() const
{
    return scale;
}


void SceneObject::SetRotation(const Vector3D& value)
{
    rotation = value;
}

const Vector3D& SceneObject::GetRotation() const
{
    return rotation;
}

Mesh* SceneObject::GetMesh()
{
    return &mesh;
}

void SceneObject::SetModelFormat(ModelFormat format)
{
    modelFormat = format;
}

ModelFormat SceneObject::GetModelFormat() const
{
    return modelFormat;
}


bool SceneObject::Load(MeshLoader* meshLoader)
{
    if (!meshLoader || modelPath.empty())
    {
        return false;
    }

    if (!meshLoader->LoadMesh(modelPath, modelFormat, &mesh))
    {
        return false;
    }


    mesh.SetX(translation.x);

    mesh.SetY(translation.y);

    mesh.SetZ(translation.z);


    mesh.SetScale(scale);


    mesh.SetRotationAngleX(rotation.x);

    mesh.SetRotationAngleY(rotation.y);

    mesh.SetRotationAngleZ(rotation.z);

    return true;
}


bool SceneObject::Prepare(MeshRenderer* meshRenderer)
{
    if (!meshRenderer)
        return false;

    return meshRenderer->PrepareToRender(&mesh);
}


void SceneObject::Deallocate()
{
    mesh.Deallocate();
}
