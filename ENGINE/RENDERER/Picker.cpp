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

#include "Picker.h"
#include "Renderer.h"
#include "Scene.h"
#include "SceneObject.h"
#include "Mesh.h"
#include "Camera.h"
#include "PointLight.h"
#include "PointLightShadowmap.h"
#include "stdafx.h"

int Picker::Pick(float mouseX, float mouseY)
{
    if (renderer == nullptr || windowWidth <= 0 || windowHeight <= 0)
        return -1;

    Scene* scene = renderer->GetScene();

    if (scene == nullptr)
        return -1;

    Camera* camera = scene->GetCamera();

    if (camera == nullptr)
        return -1;

    // Convert mouse coordinates to normalized device coordinates.
    const float vx = (2.0f * mouseX / windowWidth) - 1.0f;
    const float vy = (-2.0f * mouseY / windowHeight) + 1.0f;

    XMFLOAT4X4 projection;
    memcpy(&projection, &camera->GetProjectionMatrix(), sizeof(XMFLOAT4X4));
    const XMMATRIX P = XMLoadFloat4x4(&projection);

    XMFLOAT4X4 view;
    memcpy(&view, &camera->GetViewMatrix(), sizeof(XMFLOAT4X4));
    const XMMATRIX V = XMLoadFloat4x4(&view);

    const XMMATRIX invView = XMMatrixInverse(nullptr, V);

    // Unproject the mouse position into world space.
    XMVECTOR rayStart = XMVectorSet(vx, vy, 0.0f, 1.0f);
    XMVECTOR rayEnd = XMVectorSet(vx, vy, 1.0f, 1.0f);

    const XMMATRIX viewProj = XMMatrixMultiply(V, P);
    const XMMATRIX invViewProj = XMMatrixInverse(nullptr, viewProj);

    rayStart = XMVector3TransformCoord(rayStart, invViewProj);
    rayEnd = XMVector3TransformCoord(rayEnd, invViewProj);

    const XMVECTOR rayDirection = XMVector3Normalize(XMVectorSubtract(rayEnd, rayStart));

    // Mesh vertices are currently tested in object space. This assumes
    // the scene objects have identity world transforms, as in the old code.
    float closestT = FLT_MAX;
    int pickedModel = -1;

    const unsigned int objectCount = scene->GetObjectCount();

    for (unsigned int i = 0; i < objectCount; ++i)
    {
        SceneObject* object = scene->GetObject(i);

        if (object == nullptr)
            continue;

        Mesh* mesh = object->GetMesh();

        if (mesh == nullptr)
            continue;

        const std::vector<Group>& groups = mesh->GetGroups();
        const std::vector<Triangle>& triangles = mesh->GetTriangles();
        const std::vector<Vertex>& vertices = mesh->GetVertices();

        for (const Group& group : groups)
        {
            for (const auto& subGroup : group.subGroup)
            {
                for (unsigned int triangleIndex : subGroup.triangles)
                {
                    if (triangleIndex >= triangles.size())
                        continue;

                    const Triangle& triangle = triangles[triangleIndex];

                    const unsigned int i0 = triangle.vIndices[0];
                    const unsigned int i1 = triangle.vIndices[1];
                    const unsigned int i2 = triangle.vIndices[2];

                    if (i0 >= vertices.size() ||
                        i1 >= vertices.size() ||
                        i2 >= vertices.size())
                    {
                        continue;
                    }

                    const XMFLOAT3 vertex0(vertices[i0].x, vertices[i0].y, vertices[i0].z);
                    const XMFLOAT3 vertex1(vertices[i1].x, vertices[i1].y, vertices[i1].z);
                    const XMFLOAT3 vertex2(vertices[i2].x, vertices[i2].y, vertices[i2].z);

                    const XMVECTOR v0 = XMLoadFloat3(&vertex0);
                    const XMVECTOR v1 = XMLoadFloat3(&vertex1);
                    const XMVECTOR v2 = XMLoadFloat3(&vertex2);

                    float t = 0.0f;

                    if (TriangleTests::Intersects(
                        rayStart, rayDirection, v0, v1, v2, t))
                    {
                        if (t < closestT)
                        {
                            closestT = t;
                            pickedModel = static_cast<int>(i);
                        }
                    }
                }
            }
        }
    }

    if (pickedModel != -1)
    {
        std::cout << "Model Index - " << pickedModel << std::endl;

        const XMVECTOR worldHit = XMVectorAdd(rayStart, XMVectorScale(rayDirection, closestT));

        XMFLOAT3 hitPosition;
        
        XMStoreFloat3(&hitPosition, worldHit);

        std::cout << "x - " << hitPosition.x << std::endl;
        std::cout << "y - " << hitPosition.y << std::endl;
        std::cout << "Z - " << hitPosition.z << std::endl;

        PointLight* pointLight = scene->GetPointLight();

        if (pointLight != nullptr)
        {
            pointLight->UpdatePointLightPos(
                Vector3D(hitPosition.x, hitPosition.y, -hitPosition.z));

            PointLightShadowmap* shadowmap = renderer->GetPointLightShadowmap();

            if (shadowmap != nullptr)
                shadowmap->UpdateShadowMapMatrices();
        }
    }

    return pickedModel;
}

void Picker::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}
