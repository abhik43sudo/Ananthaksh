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

#ifndef GRID_ILLUM_H
#define GRID_ILLUM_H

#include "Structinfo.h"
#include "LoadShader.h"
#include "Voxel.h"


class Renderer;

class GridIllum
{
private:
    Renderer *renderer = nullptr;

    ID3D11RasterizerState *rasterizerState = nullptr;
    ID3D11DepthStencilState *depthStencilState = nullptr;
    ID3D11BlendState *blendState = nullptr;



    RenderTarget *lightRTs[2][2] = {{nullptr, nullptr}, {nullptr, nullptr}};

public:
    RenderTarget *CreateGridIllumRenderTarget(int width, int height, int depth,
                                               texFormats format, bool depthStencil, int numColorBuffers,
                                               DX11_SAMPLER *sampler, bool useUAV);
    bool PreparePipeline(void);
    void IlluminateFineGridPointLight(void);
    void IlluminateCoarseGridPointLight(void);
    void IlluminateFineGridDirLight(void);
    void IlluminateCoarseGridDirLight(void);

    ID3D11RasterizerState *GetRasterizerState() const;
    ID3D11DepthStencilState *GetDepthStencilState() const;
    ID3D11BlendState *GetBlendState() const;

    RenderTarget *GetLightRT(int gridType, int index) const;


    void SetRenderer(Renderer* renderer);

    void Deallocate();
};

#endif
