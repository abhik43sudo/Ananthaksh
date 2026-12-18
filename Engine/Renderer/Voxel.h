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

#ifndef VOXEL_H
#define VOXEL_H

#include <d3d11.h>
#include "Matrix4x4.h"
#include "Vector4D.h"

enum gridTypes
{
    FINE_GRID = 0,
    COARSE_GRID
};

__declspec(align(16)) struct VOXEL_CBUFFER
{
    Matrix4x4 gridViewProjMatrices[6];
    Vector4D gridCellSizes;
    Vector4D gridPositions[2];
    Vector4D snappedGridPositions[2];
};

class Renderer;
class Scene;

class Voxel
{
private:

    Renderer* renderer = nullptr;

    D3D11_VIEWPORT viewport_GridRT = {};
    ID3D11RenderTargetView *renderTargetViews_GridRT = nullptr;
    ID3D11RasterizerState *rasterizerState_Vis = nullptr;
    ID3D11DepthStencilState *depthStencilState_Vis = nullptr;
    ID3D11BlendState *blendState_Vis = nullptr;
    float gridHalfExtents[2] = {};
    Matrix4x4 gridViewProjMatrices[6] = {};
    Vector4D gridCellSizes = {};
    Vector4D gridPositions[2] = {};
    Vector4D snappedGridPositions[2] = {};
    Matrix4x4 gridProjMatrices[2] = {};

    ID3D11Buffer *uniformBuffer_Grid = nullptr;
    ID3D11Buffer *structuredBuffer_FineGrid = nullptr;
    ID3D11UnorderedAccessView *unorderedAccessView_FineGrid = nullptr;
    ID3D11ShaderResourceView *shaderResourceView_FineGrid = nullptr;
    ID3D11Buffer *structuredBuffer_CoarseGrid = nullptr;
    ID3D11UnorderedAccessView *unorderedAccessView_CoarseGrid = nullptr;
    ID3D11ShaderResourceView *shaderResourceView_CoarseGrid = nullptr;
    ID3D11RasterizerState *ratserizerState_Grid = nullptr;
    ID3D11DepthStencilState *depthStencilState_Grid = nullptr;
    ID3D11BlendState *blendState_Grid = nullptr;

    void RenderSceneObjects(Scene* scene);

public:
    void UpdateGrid(int gridType);
    void UpdateVoxelGrid(void);
    bool PreparePipeline();
    void FillVoxelFineGrid();
    void FillVoxelCoarseGrid();
    void VisualizeVoxelGrid();

    D3D11_VIEWPORT *GetViewport();
    ID3D11RenderTargetView *GetRenderTargetView() const;
    ID3D11RasterizerState *GetRasterizerStateVis() const;
    ID3D11DepthStencilState *GetDepthStencilStateVis() const;
    ID3D11BlendState *GetBlendStateVis() const;
    float *GetGridHalfExtents();
    Matrix4x4 *GetGridViewProjMatrices();
    Vector4D *GetGridCellSizes();
    Vector4D *GetGridPositions();
    Vector4D *GetSnappedGridPositions();
    Matrix4x4 *GetGridProjMatrices();

    ID3D11Buffer *GetUniformBufferGrid() const;
    ID3D11Buffer *GetStructuredBufferFineGrid() const;
    ID3D11UnorderedAccessView *GetUnorderedAccessViewFineGrid() const;
    ID3D11ShaderResourceView *GetShaderResourceViewFineGrid() const;
    ID3D11Buffer *GetStructuredBufferCoarseGrid() const;
    ID3D11UnorderedAccessView *GetUnorderedAccessViewCoarseGrid() const;
    ID3D11ShaderResourceView *GetShaderResourceViewCoarseGrid() const;
    ID3D11RasterizerState *GetRasterizerStateGrid() const;
    ID3D11DepthStencilState *GetDepthStencilStateGrid() const;
    ID3D11BlendState *GetBlendStateGrid() const;

    void Deallocate();

    void SetRenderer(Renderer* renderer);

};

#endif
