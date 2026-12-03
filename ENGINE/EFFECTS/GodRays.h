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


#ifndef GODRAYS_H
#define GODRAYS_H

#include "Structinfo.h"

class Renderer;

struct RADIAL_BLUR_CBUFFER
{
    float lightPosition[2];
    float exposure;
    float decay;

    float density;
    float weight;
    int numSamples;
    float padding;
};

class GodRays
{
private:

    Renderer *renderer = nullptr;

    RenderTarget *occlusionRenderTarget = nullptr;

    RenderTarget *radialBlurRenderTarget = nullptr; 

    bool PrepareRadialBlurRenderTarget(int width, int height);

    ID3D11Buffer* radialBlurConstantBuffer = nullptr;

public:

    bool SetRenderer(Renderer* renderer);

    void GenerateOcclusionMask();
    void RenderRadialBlur();

    Texture* GetGodRaysTexture();

    void Resize(int width, int height);
    bool PreparePipeline_GodRays(int width, int height);
    void Deallocate();
    void DeallocateRenderTarget(RenderTarget*& renderTarget);

    void UpdateRadialBlurConstantBuffer();

    Texture* GetOcclusionTexture();
};

#endif