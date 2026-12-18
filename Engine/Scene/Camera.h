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

#ifndef CAMERA_H
#define CAMERA_H

#include <d3d11.h>
#include "Vector3D.h"
#include "Vector4D.h"
#include "Matrix4x4.h"
#include "stdafx.h"



__declspec(align(16)) struct CAMERA_CBUFFER
{
    Matrix4x4 viewMatrix;
    Matrix4x4 invTransposeViewMatrix;
    Matrix4x4 projMatrix;
    Matrix4x4 viewProjMatrix;
    Vector4D frustumRays[4];
    Vector3D cameraPosition;
    float nearClipDistance;
    float farClipDistance;
    float nearFarClipDistance;
};

class Camera
{

private:

    float cameraFovy = 0.0f;
    float cameraNearClipDistance = 0.0f;
    float cameraFarClipDistance = 0.0f;

    Vector3D cameraRotation = Vector3D(0.0f, 0.0f, 0.0f);
    Vector3D cameraDirection;

    ID3D11Buffer *constantBuffer = nullptr;
    int cameraConstantBufferSize = 0;

    Matrix4x4 viewMatrix;
    Matrix4x4 invTransposeViewMatrix;
    Matrix4x4 projMatrix;
    Matrix4x4 viewProjMatrix;
    Vector4D frustumRays[4];

    Vector3D cameraPosition = Vector3D(0.0f, 0.0f, 0.0f);
    float nearFarClipDistance = 0.0f;

    float halfFarWidth = 0.0f;
    float halfFarHeight = 0.0f;
    float aspectRatio = 0.0f;
    Matrix4x4 invProjMatrix;

    void UpdateCameraConstantBuffer(void);
    
    Vector3D cameraRight;
    Vector3D cameraUp;

public:

    bool Create(int width, int height, float fovy, float nearClipDistance, float farClipDistance);

    bool Update(int width, int height, const Vector3D &position, const Vector3D &rotation);

    bool UpdateProjection(int width, int height);

    void ShutDown();

    Matrix4x4 GetViewMatrix() const;
    Matrix4x4 GetInvTransposeViewMatrix() const;
    Matrix4x4 GetProjectionMatrix() const;
    Matrix4x4 GetCameraInvProjMatrix() const;
    Matrix4x4 GetViewProjectionMatrix() const;
    Vector3D GetPosition() const;
    Vector3D GetCameraRotation() const;
    Vector3D GetDirection() const;
    float GetFovy() const;
    float GetAspectRatio() const;
    float GetNearClipDistance() const;
    float GetFarClipDistance() const;
    float GetNearFarClipDistance() const;
    ID3D11Buffer *GetConstantBuffer() const;

    Vector3D GetRight() const;
    Vector3D GetUp() const;

    Vector3D GetRotation() const;

};

#endif