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

#ifndef DIRECTIONAL_LIGHT_H
#define DIRECTIONAL_LIGHT_H

#include <d3d11.h>
#include "Vector3D.h"
#include "Vector4D.h"
#include "Matrix4x4.h"
#include "Color.h"




#define SHADOW_MAP_WIDTH  1024
#define SHADOW_MAP_HEIGHT 1024

__declspec(align(16)) struct DIR_LIGHT_CBUFFER
{
	Vector3D dirLightDirection;
	float dirLightMultiplier;
	Vector4D dirLightColor;
	Matrix4x4 shadowViewProjMatrix;
	Matrix4x4 shadowViewProjTexMatrix;
	float invShadowMapSize;
};


class Texture;
class Renderer;
class Scene;

class DirectionalLight
{
private:
    Renderer *renderer = nullptr;

    Vector3D lightDirection{};
    float directLightMultiplier = 0.0f;
    Color directLightColor{};
    float frustumRatio = 0.0f;
    bool hasShadow = false;
    float frustumRadius = 0.0f;
    float invShadowMapSize = 0.0f;

    Matrix4x4 shadowProjMatrix{};
    Matrix4x4 shadowViewProjMatrix{};
    Matrix4x4 shadowViewProjTexMatrix{};
    Matrix4x4 shadowTexMatrix{};


    ID3D11RasterizerState *ratserizerState = nullptr;
    ID3D11BlendState *blendState = nullptr;
    ID3D11DepthStencilState *depthStencilState = nullptr;
    Texture *shadowMapDepthStencilTexture = nullptr;
    ID3D11RasterizerState *ratserizerState_ShadowMap = nullptr;
    ID3D11BlendState *blendState_ShadowMap = nullptr;
    ID3D11DepthStencilState *depthStencilState_ShadowMap = nullptr;
    D3D11_VIEWPORT viewport_ShadowMap{};
    ID3D11VertexShader *vertexShader_ShadowMap = nullptr;
    ID3D11DepthStencilView *depthStencilView_ShadowMap = nullptr;
    ID3D11Buffer *uniformBuffer = nullptr;
    ID3D11PixelShader *pixelShader_ShadowMapTest = nullptr;
    ID3D11DepthStencilState *depthStencilState_ShadowMapTest = nullptr;
    ID3D11SamplerState *sampler_Linear_ShadowMapTest = nullptr;

    void RenderSceneObjects(Scene* scene);

public:
    void CalculateMatrices();
    void CalculateFrustum();
    void UpdateUniformBuffer();
    void UpdateDirLight();
    bool PreparePipeline(const Vector3D &direction, const Color &color, float multiplier);
    void RenderShdowMaps(void);
    void VisualizeShadowMap();
    void RenderWithDirLight(void);

    Vector3D *GetLightDirection();
    float GetDirectLightMultiplier() const;
    Color *GetDirectLightColor();
    float GetFrustumRatio() const;
    bool HasShadow() const;
    float GetFrustumRadius() const;
    float GetInvShadowMapSize() const;
    Matrix4x4 *GetShadowProjMatrix();
    Matrix4x4 *GetShadowViewProjMatrix();
    Matrix4x4 *GetShadowViewProjTexMatrix();
    Matrix4x4 *GetShadowTexMatrix();

    ID3D11RasterizerState *GetRasterizerState() const;
    ID3D11BlendState *GetBlendState() const;
    ID3D11DepthStencilState *GetDepthStencilState() const;
    Texture *GetShadowMapDepthStencilTexture() const;
    ID3D11RasterizerState *GetShadowMapRasterizerState() const;
    ID3D11BlendState *GetShadowMapBlendState() const;
    ID3D11DepthStencilState *GetShadowMapDepthStencilState() const;
    D3D11_VIEWPORT *GetShadowMapViewport();
    ID3D11VertexShader *GetShadowMapVertexShader() const;
    ID3D11DepthStencilView *GetShadowMapDepthStencilView() const;
    ID3D11Buffer *GetUniformBuffer() const;
    ID3D11PixelShader *GetShadowMapTestPixelShader() const;
    ID3D11DepthStencilState *GetShadowMapTestDepthStencilState() const;
    ID3D11SamplerState *GetShadowMapTestSampler() const;

    void Deallocate();

    void SetRenderer(Renderer* renderer);
};

#endif
