#ifndef QUAD_H
#define QUAD_H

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

#include <d3d11.h>
#include "LoadShader.h"
#include "Structinfo.h"

class Quad
{
private:
    ID3D11Buffer *vertexBuffer = nullptr;
    ID3D11InputLayout *inputLayout = nullptr;
    D3D11_VIEWPORT viewport = {};

    ID3D11VertexShader *vertexShader = nullptr;
    ID3D11PixelShader *pixelshader = nullptr;
    ID3D11GeometryShader *geometryShader = nullptr;

    ID3D11BlendState *blendState = nullptr;
    ID3D11RasterizerState *rasterizerState = nullptr;
    ID3D11RasterizerState *rasterizerState_Wireframe = nullptr;
    ID3D11DepthStencilState *depthStencilState = nullptr;

    RenderTarget *renderTarget = nullptr;

public:
    bool UpdateRenderTarget(int width, int height);
    bool CreateRenderTarget(int width, int height);
    bool CreateInputLayoutBuffer(void);
    void PreparePipeline(int width, int height);

	ID3D11Buffer *GetVertexBuffer();
	ID3D11InputLayout *GetInputLayout();
	D3D11_VIEWPORT *GetViewport();

	ID3D11VertexShader *GetVertexShader();
	ID3D11PixelShader *GetPixelShader();
	ID3D11GeometryShader *GetGeometryShader();

	ID3D11BlendState *GetBlendState();
	ID3D11RasterizerState *GetRasterizerState();
	ID3D11RasterizerState *GetRasterizerStateWireframe();
	ID3D11DepthStencilState *GetDepthStencilState();

	RenderTarget *GetRenderTarget();

    void ReleaseBackBuffer();

    void Deallocate();
};

#endif
