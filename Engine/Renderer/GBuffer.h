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

#ifndef GBUFFER_H
#define GBUFFER_H

#include <d3d11.h>
#include "Structinfo.h"

class Renderer;
class Scene;

class GBuffer
{
private:

    Renderer* renderer = nullptr;

    D3D11_VIEWPORT viewport = {};

    RenderTarget *renderTarget = nullptr;
    
    int numColorBuffers = 0;

    void RenderSceneObjects(Scene* scene);

public:
    
    bool CreateRenderTarget(int width, int height, int depth, texFormats format, bool depthStencil, int numColorBuffers, DX11_SAMPLER *sampler, bool useUAV);

    bool PreparePipeline(int width, int height, int depth, texFormats format, bool depthStencil, int numColorBuffers);
    
    bool UpdateRenderTarget(int width, int height);

    void RenderToGBuffer(void);

    D3D11_VIEWPORT *GetViewport();

    RenderTarget *GetRenderTarget();

    int GetNumColorBuffers() const;

    void SetRenderer(Renderer* renderer);

    void Deallocate();
};

#endif
