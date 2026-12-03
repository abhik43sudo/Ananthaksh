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

#include "Camera.h"
#include <cmath>
#include "stdafx.h"

bool Camera::Create( int width, int height, float fovy, float nearClipDistance, float farClipDistance)
{
    this->cameraFovy = fovy;

    this->cameraNearClipDistance = nearClipDistance;

    if (nearClipDistance == 0.0f)
    {
        return false;
    }

    this->cameraFarClipDistance = farClipDistance;

    this->nearFarClipDistance   = farClipDistance - nearClipDistance;

    this->aspectRatio           = (float)width / (float)height;

    this->halfFarHeight         = tanf(fovy * 3.14159265358979323846f / 360.0f) * farClipDistance;

    this->halfFarWidth          = this->halfFarHeight * this->aspectRatio;

    this->projMatrix.SetPerspective(fovy, this->aspectRatio, nearClipDistance, farClipDistance);

    this->invProjMatrix = this->projMatrix.GetInverse();

    D3D11_BUFFER_DESC bd;
    ZeroMemory(&bd, sizeof(D3D11_BUFFER_DESC));
    bd.Usage            = D3D11_USAGE_DYNAMIC;
    bd.CPUAccessFlags   = D3D11_CPU_ACCESS_WRITE;
    bd.ByteWidth        = sizeof(CAMERA_CBUFFER);
    bd.BindFlags        = D3D11_BIND_CONSTANT_BUFFER;

    if (Device->CreateBuffer(&bd, nullptr, &this->constantBuffer) != S_OK)
    {
        return false;
    }

    return this->Update(width, height, Vector3D(0.0f, 1.0f, 7.0f), Vector3D(0.0f, 0.0f, 0.0f));
}

void Camera::UpdateCameraConstantBuffer(void)
{
    D3D11_MAPPED_SUBRESOURCE mappedResource;

    DeviceContext->Map(this->constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    CAMERA_CBUFFER *cameraConstantBuffer = (CAMERA_CBUFFER *)mappedResource.pData;
    cameraConstantBuffer->viewMatrix = this->viewMatrix;
    cameraConstantBuffer->invTransposeViewMatrix = this->invTransposeViewMatrix;
    cameraConstantBuffer->projMatrix = this->projMatrix;
    cameraConstantBuffer->viewProjMatrix = this->viewProjMatrix;
    cameraConstantBuffer->frustumRays[0] = this->frustumRays[0];
    cameraConstantBuffer->frustumRays[1] = this->frustumRays[1];
    cameraConstantBuffer->frustumRays[2] = this->frustumRays[2];
    cameraConstantBuffer->frustumRays[3] = this->frustumRays[3];
    cameraConstantBuffer->cameraPosition = this->cameraPosition;
    cameraConstantBuffer->nearClipDistance = this->cameraNearClipDistance;
    cameraConstantBuffer->farClipDistance = this->cameraFarClipDistance;
    cameraConstantBuffer->nearFarClipDistance = this->nearFarClipDistance;

    DeviceContext->Unmap(this->constantBuffer, 0);
}

bool Camera::Update(int width, int height, const Vector3D& position, const Vector3D& rotation)
{
    this->cameraPosition = position;
    this->cameraRotation = rotation;

    this->aspectRatio = (float)width / (float)height;

    this->halfFarHeight =
        tanf(this->cameraFovy * 3.14159265358979323846f / 360.0f)
        * this->cameraFarClipDistance;

    this->halfFarWidth = this->halfFarHeight * this->aspectRatio;

    this->projMatrix.SetPerspective(
        this->cameraFovy,
        this->aspectRatio,
        this->cameraNearClipDistance,
        this->cameraFarClipDistance
    );

    this->invProjMatrix = this->projMatrix.GetInverse();

    Matrix4x4 xRotMatrix, yRotMatrix, zRotMatrix;
    Matrix4x4 transMatrix, rotMatrix;

    xRotMatrix.SetRotation(
        Vector3D(0.0f, 1.0f, 0.0f),
        -rotation.x
    );

    yRotMatrix.SetRotation(
        Vector3D(1.0f, 0.0f, 0.0f),
        rotation.y
    );

    zRotMatrix.SetRotation(
        Vector3D(0.0f, 0.0f, 1.0f),
        rotation.z
    );

    transMatrix.SetTranslation(-position);

    rotMatrix = zRotMatrix * yRotMatrix * xRotMatrix;

    this->viewMatrix = rotMatrix * transMatrix;

    this->viewProjMatrix = this->projMatrix * this->viewMatrix;

    this->invTransposeViewMatrix =
        this->viewMatrix.GetInverseTranspose();

    this->cameraDirection.Set(
        -this->viewMatrix.GetEntry(2),
        -this->viewMatrix.GetEntry(6),
        -this->viewMatrix.GetEntry(10)
    );

    this->cameraDirection.Normalize();

    // Store camera up vector
    this->cameraUp.Set(
        this->viewMatrix.GetEntry(1),
        this->viewMatrix.GetEntry(5),
        this->viewMatrix.GetEntry(9)
    );

    this->cameraUp.Normalize();

    // Store camera right vector
    this->cameraRight.Set(
        this->viewMatrix.GetEntry(0),
        this->viewMatrix.GetEntry(4),
        this->viewMatrix.GetEntry(8)
    );

    this->cameraRight.Normalize();

    // Calculate frustum rays
    Vector3D farDir =
        this->cameraDirection * this->cameraFarClipDistance;

    Vector3D tmp;

    tmp = farDir
        - (this->cameraUp * this->halfFarHeight)
        - (this->cameraRight * this->halfFarWidth);

    this->frustumRays[0].Set(tmp);

    tmp = farDir
        - (this->cameraUp * this->halfFarHeight)
        + (this->cameraRight * this->halfFarWidth);

    this->frustumRays[1].Set(tmp);

    tmp = farDir
        + (this->cameraUp * this->halfFarHeight)
        - (this->cameraRight * this->halfFarWidth);

    this->frustumRays[2].Set(tmp);

    tmp = farDir
        + (this->cameraUp * this->halfFarHeight)
        + (this->cameraRight * this->halfFarWidth);

    this->frustumRays[3].Set(tmp);

    this->UpdateCameraConstantBuffer();

    return true;
}


Vector3D Camera::GetRight() const
{
    return this->cameraRight;
}

Vector3D Camera::GetUp() const
{
    return this->cameraUp;
}

bool Camera::UpdateProjection(int width, int height)
{
    return this->Update(width, height, this->cameraPosition, this->cameraRotation);
}

void Camera::ShutDown()
{
    if (this->constantBuffer)
    {
        this->constantBuffer->Release();
        this->constantBuffer = nullptr;
    }
}

Matrix4x4 Camera::GetViewMatrix() const { return this->viewMatrix; }
Matrix4x4 Camera::GetInvTransposeViewMatrix() const { return this->invTransposeViewMatrix; }
Matrix4x4 Camera::GetProjectionMatrix() const { return this->projMatrix; }
Matrix4x4 Camera::GetCameraInvProjMatrix() const { return this->invProjMatrix; }
Matrix4x4 Camera::GetViewProjectionMatrix() const { return this->viewProjMatrix; }
Vector3D Camera::GetPosition() const { return this->cameraPosition; }
Vector3D Camera::GetRotation() const { return this->cameraRotation; }
Vector3D Camera::GetDirection() const { return this->cameraDirection; }
float Camera::GetFovy() const { return this->cameraFovy; }
float Camera::GetAspectRatio() const { return this->aspectRatio; }
float Camera::GetNearClipDistance() const { return this->cameraNearClipDistance; }
float Camera::GetFarClipDistance() const { return this->cameraFarClipDistance; }
float Camera::GetNearFarClipDistance() const { return this->nearFarClipDistance; }
ID3D11Buffer *Camera::GetConstantBuffer() const { return this->constantBuffer; }
