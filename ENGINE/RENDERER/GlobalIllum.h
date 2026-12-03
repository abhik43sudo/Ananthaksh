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

#ifndef GLOBAL_ILLUM_H
#define GLOBAL_ILLUM_H

#include <d3d11.h>
#include "LoadShader.h"
#include "Quad.h"

class Renderer;

class GlobalIllum
{
private:
    
    Renderer* renderer = nullptr;

    ID3D11RasterizerState   	*rasterizerState = nullptr;
    ID3D11DepthStencilState 	*depthStencilState = nullptr;
    ID3D11BlendState			*blendState = nullptr;


public:
    bool PreparePipeline(void);
    void RenderGlobalIllum();
    void RenderClearPass();

    ID3D11RasterizerState *GetRasterizerState() const;
    ID3D11DepthStencilState *GetDepthStencilState() const;
    ID3D11BlendState *GetBlendState() const;


    void SetRenderer(Renderer* renderer);
    
    void Deallocate();
};

#endif
