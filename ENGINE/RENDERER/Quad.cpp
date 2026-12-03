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

#include "Quad.h"
#include "stdafx.h"


bool Quad::UpdateRenderTarget(int width, int height)
{
    if (!this->renderTarget)
    {
        return false;
    }

    if (this->renderTarget->renderTargetViews)
    {
        if (this->renderTarget->renderTargetViews[0])
        {
            this->renderTarget->renderTargetViews[0]->Release();
            this->renderTarget->renderTargetViews[0] = nullptr;
        }

        delete[] this->renderTarget->renderTargetViews;
        this->renderTarget->renderTargetViews = nullptr;
    }

    if (this->renderTarget->depthStencilView)
    {
        this->renderTarget->depthStencilView->Release();
        this->renderTarget->depthStencilView = nullptr;
    }

    if (this->renderTarget->depthStencilTexture)
    {
        if (this->renderTarget->depthStencilTexture->shaderResourceView)
        {
            this->renderTarget->depthStencilTexture->shaderResourceView->Release();
            this->renderTarget->depthStencilTexture->shaderResourceView = nullptr;
        }

        if (this->renderTarget->depthStencilTexture->texture)
        {
            this->renderTarget->depthStencilTexture->texture->Release();
            this->renderTarget->depthStencilTexture->texture = nullptr;
        }

        delete this->renderTarget->depthStencilTexture;
        this->renderTarget->depthStencilTexture = nullptr;
    }

    this->renderTarget->viewport.TopLeftX = 0.0f;
    this->renderTarget->viewport.TopLeftY = 0.0f;
    this->renderTarget->viewport.Width = (float)width;
    this->renderTarget->viewport.Height = (float)height;
    this->renderTarget->viewport.MinDepth = 0.0f;
    this->renderTarget->viewport.MaxDepth = 1.0f;

    ID3D11Texture2D *backBufferTexture = nullptr;

    if (SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID *)&backBufferTexture) != S_OK)
    {
        return false;
    }

    this->renderTarget->renderTargetViews = new ID3D11RenderTargetView *[1];

    if (Device->CreateRenderTargetView(backBufferTexture, nullptr, &this->renderTarget->renderTargetViews[0]) != S_OK)
    {
        backBufferTexture->Release();
        backBufferTexture = nullptr;
        return false;
    }

    backBufferTexture->Release();
    backBufferTexture = nullptr;

    this->renderTarget->depthStencilTexture = new Texture;

    D3D11_TEXTURE2D_DESC textureDesc;
    ZeroMemory(&textureDesc, sizeof(textureDesc));
    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.ArraySize = 1;
    textureDesc.MipLevels = 1;
    textureDesc.Format = (DXGI_FORMAT)TEX_FORMAT_DEPTH24;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
    textureDesc.CPUAccessFlags = 0;
    textureDesc.MiscFlags = 0;

    if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&this->renderTarget->depthStencilTexture->texture) != S_OK)
    {
        return false;
    }

    D3D11_DEPTH_STENCIL_VIEW_DESC descDSV;
    ZeroMemory(&descDSV, sizeof(descDSV));
    descDSV.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    descDSV.Texture2D.MipSlice = 0;

    if (Device->CreateDepthStencilView(this->renderTarget->depthStencilTexture->texture, &descDSV, &this->renderTarget->depthStencilView) != S_OK)
    {
        return false;
    }

    return true;
}

void Quad::ReleaseBackBuffer()
{
    if (this->renderTarget && this->renderTarget->renderTargetViews)
    {
        if (this->renderTarget->renderTargetViews[0])
        {
            this->renderTarget->renderTargetViews[0]->Release();
            this->renderTarget->renderTargetViews[0] = nullptr;
        }

        delete[] this->renderTarget->renderTargetViews;
        this->renderTarget->renderTargetViews = nullptr;
    }
}


bool Quad::CreateRenderTarget(int width, int height)
{
	// code


	SwapChain->ResizeBuffers(1, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);

	SAMPLER_DESC desc;
	DX11_SAMPLER *linearSampler = new DX11_SAMPLER;
	if (!linearSampler)
	{
		return false;
	}

	linearSampler->desc = desc;
	D3D11_SAMPLER_DESC samplerDesc;
	ZeroMemory(&samplerDesc, sizeof(samplerDesc));
	samplerDesc.Filter 				= (D3D11_FILTER)desc.filter;
	samplerDesc.AddressU 			= (D3D11_TEXTURE_ADDRESS_MODE)desc.adressU;
	samplerDesc.AddressV 			= (D3D11_TEXTURE_ADDRESS_MODE)desc.adressV;
	samplerDesc.AddressW 			= (D3D11_TEXTURE_ADDRESS_MODE)desc.adressW;
	samplerDesc.MipLODBias 			= desc.lodBias;
	samplerDesc.MaxAnisotropy 		= desc.maxAnisotropy;
	samplerDesc.ComparisonFunc 		= (D3D11_COMPARISON_FUNC)desc.compareFunc;
	memcpy(samplerDesc.BorderColor, desc.borderColor, sizeof(Color));
	samplerDesc.MinLOD 				= (desc.minLOD + FLT_MAX) * 0.5f;
	samplerDesc.MaxLOD 				= (desc.maxLOD + FLT_MAX) * 0.5f;
	if (Device->CreateSamplerState(&samplerDesc, &linearSampler->sampler) != S_OK)
	{	
		if (linearSampler)
		delete linearSampler;
		return false;
	}

	
	RenderTarget *renderTarget = new RenderTarget;
	if (!renderTarget)
	{
		return false;
	}

	renderTarget->viewport.TopLeftX = 0.0f;
	renderTarget->viewport.TopLeftY = 0.0f;
	renderTarget->viewport.Width 	= (float)width;
	renderTarget->viewport.Height 	= (float)height;
	renderTarget->viewport.MinDepth = 0.0f;
	renderTarget->viewport.MaxDepth = 1.0f;


	ID3D11Texture2D *backBufferTexture = nullptr;
	if (SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID *)&backBufferTexture) != S_OK)
	{
		return false;
	}


	renderTarget->renderTargetViews = new ID3D11RenderTargetView *[1];
	if (Device->CreateRenderTargetView(backBufferTexture, nullptr, &renderTarget->renderTargetViews[0]) != S_OK)
	{
		return false;
	}

	backBufferTexture->Release();
	backBufferTexture = nullptr;


	renderTarget->depthStencilTexture = new Texture;
	if (!renderTarget->depthStencilTexture)
	{
		return false;
	}

	D3D11_TEXTURE2D_DESC textureDesc;
	ZeroMemory(&textureDesc, sizeof(textureDesc));
	textureDesc.Width 		= width;
	textureDesc.Height 		= height;
	textureDesc.ArraySize 	= 1;
	textureDesc.MipLevels 	= 1;
	textureDesc.Format 		= (DXGI_FORMAT)TEX_FORMAT_DEPTH24;
	textureDesc.SampleDesc.Count = 1;
	textureDesc.SampleDesc.Quality = 0;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;
	textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
	textureDesc.CPUAccessFlags = 0;
	textureDesc.MiscFlags = 0;

	if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&renderTarget->depthStencilTexture->texture) != S_OK)
	{
		return false;
	}


	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = 1;
	srvDesc.Texture2D.MostDetailedMip = 0;
	if (Device->CreateShaderResourceView(renderTarget->depthStencilTexture->texture, &srvDesc, &renderTarget->depthStencilTexture->shaderResourceView) != S_OK)
	{
		return false;
	}

	renderTarget->depthStencilTexture->sampler = linearSampler->sampler;
	linearSampler = nullptr;



	D3D11_DEPTH_STENCIL_VIEW_DESC descDSV;
	ZeroMemory(&descDSV, sizeof(descDSV));
	descDSV.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	descDSV.Texture2D.MipSlice = 0;
	if (Device->CreateDepthStencilView(renderTarget->depthStencilTexture->texture, &descDSV, &renderTarget->depthStencilView) != S_OK)
	{
		return false;
	}

	this->renderTarget = renderTarget;


	return true;
}

bool Quad::CreateInputLayoutBuffer(void)
{
	// code

	// VERTEX SHADER
	ID3DBlob *pID3DBlob_VertexShaderCode = nullptr;

	unsigned int vs = LoadShader::LoadVertexShader("./media/shaders/quad/postQuad.vsh", &pID3DBlob_VertexShaderCode, &this->vertexShader);
	if (!vs)
	{
		return false;
	}

	// GEOMETRY SHADER
	ID3DBlob *pID3DBlob_GeometryShaderCode = nullptr;

	unsigned int gs = LoadShader::LoadGeometryShader("./media/shaders/quad/postQuad.gsh", &pID3DBlob_GeometryShaderCode, &this->geometryShader);
	if (!gs)
	{
		return false;
	}

	// PIXEL SHADER
	ID3DBlob *pID3DBlob_PixelShaderCode = nullptr;

	unsigned int ps = LoadShader::LoadPixelShader("./media/shaders/finalpass/finalPass.fsh", &pID3DBlob_PixelShaderCode, &this->pixelshader);
	if (!ps)
	{
		return false;
	}

	// create input layout

	D3D11_INPUT_ELEMENT_DESC *layout = new D3D11_INPUT_ELEMENT_DESC[2];
	// position
	layout[0].SemanticName = "POSITION";
	layout[0].SemanticIndex = 0;
	layout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	layout[0].InputSlot = 0;
	layout[0].AlignedByteOffset = 0 * sizeof(float);
	layout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	layout[0].InstanceDataStepRate = 0;
	// texture
	layout[1].SemanticName = "TEXCOORD";
	layout[1].SemanticIndex = 0;
	layout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	layout[1].InputSlot = 0;
	layout[1].AlignedByteOffset = 3 * sizeof(float);
	layout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	layout[1].InstanceDataStepRate = 0;

	if (Device->CreateInputLayout(layout, 2, pID3DBlob_VertexShaderCode->GetBufferPointer(), pID3DBlob_VertexShaderCode->GetBufferSize(), &this->inputLayout) != S_OK)
	{
		SAFE_RELEASE(pID3DBlob_VertexShaderCode);
		SAFE_DELETE_ARRAY(layout);
	}
	SAFE_RELEASE(pID3DBlob_VertexShaderCode);
	SAFE_DELETE_ARRAY(layout);

	float screenQuadVertices[] =
		{
			-1.0f, -1.0f, 0.0f,
			0.0f, 1.0f,
			1.0f, 1.0f, 0.0f,
			1.0f, 0.0f};

	// Fill in the subresource data.
	D3D11_SUBRESOURCE_DATA InitData;
	InitData.pSysMem = &screenQuadVertices[0];
	InitData.SysMemPitch = 0;
	InitData.SysMemSlicePitch = 0;

	// create vertex buffer
	D3D11_BUFFER_DESC bd;
	ZeroMemory(&bd, sizeof(bd));
	bd.ByteWidth = sizeof(float) * 5 * 2;
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.CPUAccessFlags = 0;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	if (Device->CreateBuffer(&bd, &InitData, &this->vertexBuffer) != S_OK)
	{
		SAFE_RELEASE(this->vertexBuffer);
	}

	// Rasterizer State
	D3D11_RASTERIZER_DESC rasterDesc;
	ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.CullMode = D3D11_CULL_NONE;
	rasterDesc.FrontCounterClockwise = TRUE;
	rasterDesc.ScissorEnable = false;
	rasterDesc.MultisampleEnable = false;
	if (Device->CreateRasterizerState(&rasterDesc, &this->rasterizerState) != S_OK)
	{
		return false;
	}

	ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
	rasterDesc.FillMode = D3D11_FILL_WIREFRAME; // D3D11_FILL_SOLID;
	rasterDesc.CullMode = D3D11_CULL_NONE;
	rasterDesc.FrontCounterClockwise = TRUE;
	rasterDesc.ScissorEnable = false;
	rasterDesc.MultisampleEnable = false;
	if (Device->CreateRasterizerState(&rasterDesc, &this->rasterizerState_Wireframe) != S_OK)
	{
		return false;
	}

	// Blend State

	D3D11_BLEND_DESC blendStateDesc;
	ZeroMemory(&blendStateDesc, sizeof(D3D11_BLEND_DESC));
	blendStateDesc.AlphaToCoverageEnable = FALSE;
	blendStateDesc.IndependentBlendEnable = FALSE;
	blendStateDesc.RenderTarget[0].BlendEnable = false;
	blendStateDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
	blendStateDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
	blendStateDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendStateDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendStateDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
	blendStateDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendStateDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	if (Device->CreateBlendState(&blendStateDesc, &this->blendState) != S_OK)
	{
		return false;
	}

	// Depth Stencil State

	D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
	ZeroMemory(&depthStencilDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
	depthStencilDesc.DepthEnable = false;
	depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) false;
	depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
	depthStencilDesc.StencilEnable = false;
	depthStencilDesc.StencilReadMask = ~0;
	depthStencilDesc.StencilWriteMask = ~0;
	depthStencilDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR_SAT;
	depthStencilDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_INCR_SAT;
	depthStencilDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
	depthStencilDesc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
	depthStencilDesc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR_SAT;
	depthStencilDesc.BackFace.StencilPassOp = D3D11_STENCIL_OP_INCR_SAT;
	depthStencilDesc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
	if (Device->CreateDepthStencilState(&depthStencilDesc, &this->depthStencilState) != S_OK)
	{
		return false;
	}

	return true;
}

void Quad::PreparePipeline(int width, int height)
{
	
	CreateRenderTarget(width, height);

	CreateInputLayoutBuffer();
}


ID3D11Buffer *Quad::GetVertexBuffer()
{
    return this->vertexBuffer;
}

ID3D11InputLayout *Quad::GetInputLayout()
{
    return this->inputLayout;
}

D3D11_VIEWPORT *Quad::GetViewport()
{
    return &viewport;
}

ID3D11VertexShader *Quad::GetVertexShader()
{
    return this->vertexShader;
}

ID3D11PixelShader *Quad::GetPixelShader()
{
    return this->pixelshader;
}

ID3D11GeometryShader *Quad::GetGeometryShader()
{
    return this->geometryShader;
}

ID3D11BlendState *Quad::GetBlendState()
{
    return this->blendState;
}

ID3D11RasterizerState *Quad::GetRasterizerState()
{
    return this->rasterizerState;
}

ID3D11RasterizerState *Quad::GetRasterizerStateWireframe()
{
    return this->rasterizerState_Wireframe;
}

ID3D11DepthStencilState *Quad::GetDepthStencilState()
{
    return this->depthStencilState;
}

RenderTarget *Quad::GetRenderTarget()
{
    return this->renderTarget;
}

void Quad::Deallocate()
{
    if (vertexBuffer)
    {
        vertexBuffer->Release();
        vertexBuffer = nullptr;
    }

    if (inputLayout)
    {
        inputLayout->Release();
        inputLayout = nullptr;
    }

    if (vertexShader)
    {
        vertexShader->Release();
        vertexShader = nullptr;
    }

    if (pixelshader)
    {
        pixelshader->Release();
        pixelshader = nullptr;
    }

    if (geometryShader)
    {
        geometryShader->Release();
        geometryShader = nullptr;
    }

    if (blendState)
    {
        blendState->Release();
        blendState = nullptr;
    }

    if (rasterizerState)
    {
        rasterizerState->Release();
        rasterizerState = nullptr;
    }

    if (rasterizerState_Wireframe)
    {
        rasterizerState_Wireframe->Release();
        rasterizerState_Wireframe = nullptr;
    }

    if (depthStencilState)
    {
        depthStencilState->Release();
        depthStencilState = nullptr;
    }

    if (renderTarget)
    {
        if (renderTarget->renderTargetViews)
        {
            if (renderTarget->renderTargetViews[0])
                renderTarget->renderTargetViews[0]->Release();

            delete[] renderTarget->renderTargetViews;
            renderTarget->renderTargetViews = nullptr;
        }

        if (renderTarget->depthStencilView)
        {
            renderTarget->depthStencilView->Release();
            renderTarget->depthStencilView = nullptr;
        }

        if (renderTarget->depthStencilTexture)
        {
            Texture *texture = renderTarget->depthStencilTexture;

            if (texture->shaderResourceView)
                texture->shaderResourceView->Release();

            if (texture->texture)
                texture->texture->Release();

            if (texture->sampler)
                    texture->sampler->Release();


            delete texture;
            renderTarget->depthStencilTexture = nullptr;
        }

        delete renderTarget;
        renderTarget = nullptr;
    }
}