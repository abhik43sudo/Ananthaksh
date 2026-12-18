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

#ifndef POINT_LIGHT_H
#define POINT_LIGHT_H

#include "SPHERE.h"
#include "LoadShader.h"
#include "Matrix4x4.h"
#include "Color.h"
#include "Vector3D.h"
#include "Vector4D.h"

#define POINT_LIGHT_SHADOW_MAP_RES 1024

__declspec(align(16)) struct POINT_LIGHT_CBUFFER
{
    Vector3D    lightPosition;
    float       radius;
    Vector4D    color;
    Matrix4x4   worldMatrix;
    float       multiplier;
    Vector2D    invShadowMapSize;
};

class Renderer;

class PointLight
{
private:

    Renderer* renderer = nullptr;

    Vector3D lightPosition;
    float lightRadius;
    Color lightColor;
    Matrix4x4 lightWorldMatrix;
    float lightMultiplier;
    bool cameraInVolume;

    ID3D11Buffer *constantBuffer;
    ID3D11RasterizerState *rasterizerState_BackCull;
    ID3D11RasterizerState *rasterizerState_FrontCull;
    ID3D11DepthStencilState *depthStencilState_NoDepthWrite;
    ID3D11DepthStencilState *depthStencilState_NoDepthTest;
    ID3D11BlendState *blendState;

    Sphere sphere;
    
public:
    void CalculatePointLightMatrices();
    void UpdatePointLightUniformBuffer();
    bool IsSphereInVolume(const Vector3D &position, float radius);
    void UpdatePointLight();
    void UpdatePointLightPos(const Vector3D &position);
    bool PreparePipeline(const Vector3D &position, float radius, const Color &color, float multiplier);

    Vector3D *GetLightPosition();
    float GetLightRadius() const;
    Color *GetLightColor();
    Matrix4x4 *GetLightWorldMatrix();
    float GetLightMultiplier() const;
    bool GetCameraInVolume() const;

    ID3D11Buffer *GetUniformBuffer() const;
    ID3D11RasterizerState *GetRasterizerStateBackCull() const;
    ID3D11RasterizerState *GetRasterizerStateFrontCull() const;
    ID3D11DepthStencilState *GetDepthStencilStateNoDepthWrite() const;
    ID3D11DepthStencilState *GetDepthStencilStateNoDepthTest() const;
    ID3D11BlendState *GetBlendState() const;

    void SetRenderer(Renderer* renderer);

    void Deallocate();

};

#endif
