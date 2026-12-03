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

#ifndef FINAL_PROCESSOR_H
#define FINAL_PROCESSOR_H

#include "LoadShader.h"
#include "Structinfo.h"

class Renderer;
class Texture;

class FinalProcessor
{
private:

    Renderer *renderer = nullptr;

    ID3D11RasterizerState *rasterizerState = nullptr;
    ID3D11BlendState *blendState = nullptr;
    ID3D11DepthStencilState *depthStencilState = nullptr;

    RenderTarget *renderTarget = nullptr;

public:

    bool UpdateRenderTarget(int width, int height);
    bool CreateRenderTarget(int width, int height);
    bool PreparePipeline(int width, int height);
    void RenderPostProcess(Texture* colorTexture);
    void RenderPostProcess(Texture* colorTexture, Texture* godRaysTexture);

    ID3D11RasterizerState *GetRasterizerState() const;
    ID3D11BlendState *GetBlendState() const;
    ID3D11DepthStencilState *GetDepthStencilState() const;

    RenderTarget *GetRenderTarget() const;

    void ReleaseBackBuffer();
    void SetRenderer(Renderer* renderer);
    void Deallocate();
};

#endif
