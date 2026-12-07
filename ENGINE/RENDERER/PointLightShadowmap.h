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

#ifndef POINT_LIGHT_SHADOWMAP_H
#define POINT_LIGHT_SHADOWMAP_H

#include <d3d11.h>
#include <DirectXMath.h>
#include "LoadShader.h"
#include "Matrix4x4.h"
#include "Structinfo.h"

using namespace DirectX;

class Renderer;
class Scene;

class PointLightShadowmap
{
private:
    Renderer* renderer = nullptr;

    Matrix4x4 shadowMapViewProjMatrix_PointLightShadowMap[6]{};
    ID3D11DepthStencilView *pointLightShadowMap_DepthStencilView[6]{};
    D3D11_VIEWPORT viewport{};
    ID3D11Buffer *constantBuffer = nullptr;
    ID3D11Buffer *faceIndexConstantBuffer = nullptr;
    Texture *depthStencilTexture = nullptr;
    ID3D11ShaderResourceView *shaderResourceView = nullptr;

    ID3D11SamplerState *shadowMapSampler = nullptr;
    ID3D11RasterizerState *rasterizerState = nullptr;
    ID3D11DepthStencilState *depthStencilState = nullptr;
    ID3D11BlendState *blendState = nullptr;


    ID3D11VertexShader *pointLightShadowMapVis_VertexShader = nullptr;
    ID3D11PixelShader *pointLightShadowMapVis_PixelShader = nullptr;
    ID3D11SamplerState *pointClampSampler = nullptr;
    ID3D11RasterizerState *shadowMapVisRasterizerState_PointLight = nullptr;
    ID3D11DepthStencilState *shadowMapVisDepthStencilState_PointLight = nullptr;
    ID3D11BlendState *shadowMapVisBlendState_PointLight = nullptr;
    XMMATRIX shadowMapViewMatrix_PointLight[6]{};
    XMMATRIX shadowMapProjMatrix_PointLight{};

    __declspec(align(16)) struct POINT_LIGHT_SHADOW_MAP_CBUFFER
    {
        XMMATRIX shadowMapViewProjMatrix_PointLightShadowMap;
    };

    __declspec(align(16)) struct FACE_INDEX_CBUFFER
    {
        int faceIndex;
    };

    void RenderSceneObjectsWithMaterials(Scene* scene);

    void RenderSceneObjectsWithMaterials2(Scene* scene);

    void RenderSceneObjects(Scene* scene);

public:

    void UpdatePointLightShadowMapBuffer(int face);
    void UpdatePointFaceIndexBuffer(int face);
    void PrepareShadowMapBuffers(void);
    void PrepareMatrices();
    void UpdateShadowMapMatrices();
    void PreparePointLightShadowMapRenderTarget(void);
    void PrepareStates(void);
    bool PreparePipeline();
    void VisualizePointLightShadowMap();
    void RenderPointLightShadowMaps(void);
    void RenderWithPointLight(void);
    void RenderWithLampLight(void);

    void SetRenderer(Renderer* renderer);

    
    Matrix4x4 *GetShadowMapViewProjMatrix();
    ID3D11DepthStencilView **GetDepthStencilViews();
    D3D11_VIEWPORT *GetViewport();
    ID3D11Buffer *GetConstantBuffer() const;
    ID3D11Buffer *GetFaceIndexConstantBuffer() const;
    Texture *GetDepthStencilTexture() const;
    ID3D11ShaderResourceView *GetShaderResourceView() const;
    ID3D11VertexShader *GetVertexShader() const;
    ID3D11PixelShader *GetPixelShader() const;
    ID3D11SamplerState *GetShadowMapSampler() const;
    ID3D11RasterizerState *GetRasterizerState() const;
    ID3D11DepthStencilState *GetDepthStencilState() const;
    ID3D11BlendState *GetBlendState() const;
    ID3D11VertexShader *GetVisVertexShader() const;
    ID3D11PixelShader *GetVisPixelShader() const;
    ID3D11SamplerState *GetPointClampSampler() const;
    ID3D11RasterizerState *GetVisRasterizerState() const;
    ID3D11DepthStencilState *GetVisDepthStencilState() const;
    ID3D11BlendState *GetVisBlendState() const;
    XMMATRIX *GetShadowMapViewMatrices();
    XMMATRIX *GetShadowMapProjMatrix();

    void Deallocate();
};
#endif
