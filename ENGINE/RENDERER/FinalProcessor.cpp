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

#include "FinalProcessor.h"
#include "stdafx.h"
#include "Renderer.h"
#include "ShaderManager.h"


bool FinalProcessor::UpdateRenderTarget(int width, int height)
{
    if (!renderTarget)
    {
        return false;
    }

    ID3D11SamplerState *sampler = nullptr;

    if (renderTarget->depthStencilTexture)
    {
        sampler = renderTarget->depthStencilTexture->sampler;
    }

    if (renderTarget->renderTargetViews)
    {
        if (renderTarget->renderTargetViews[0])
        {
            renderTarget->renderTargetViews[0]->Release();
            renderTarget->renderTargetViews[0] = nullptr;
        }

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
        if (renderTarget->depthStencilTexture->shaderResourceView)
        {
            renderTarget->depthStencilTexture->shaderResourceView->Release();
            renderTarget->depthStencilTexture->shaderResourceView = nullptr;
        }

        if (renderTarget->depthStencilTexture->texture)
        {
            renderTarget->depthStencilTexture->texture->Release();
            renderTarget->depthStencilTexture->texture = nullptr;
        }

        delete renderTarget->depthStencilTexture;
        renderTarget->depthStencilTexture = nullptr;
    }

    renderTarget->viewport.TopLeftX = 0.0f;
    renderTarget->viewport.TopLeftY = 0.0f;
    renderTarget->viewport.Width  = (float)width;
    renderTarget->viewport.Height = (float)height;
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
        backBufferTexture->Release();
        backBufferTexture = nullptr;
        return false;
    }

    backBufferTexture->Release();
    backBufferTexture = nullptr;

    renderTarget->depthStencilTexture = new Texture;
    renderTarget->depthStencilTexture->sampler = sampler;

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

    if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&renderTarget->depthStencilTexture->texture) != S_OK)
    {
        return false;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
    ZeroMemory(&srvDesc, sizeof(srvDesc));
    srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;
    srvDesc.Texture2D.MostDetailedMip = 0;

    if (Device->CreateShaderResourceView(renderTarget->depthStencilTexture->texture, &srvDesc, &renderTarget->depthStencilTexture->shaderResourceView) != S_OK)
    {
        return false;
    }

    D3D11_DEPTH_STENCIL_VIEW_DESC descDSV;
    ZeroMemory(&descDSV, sizeof(descDSV));
    descDSV.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    descDSV.Texture2D.MipSlice = 0;

    if (Device->CreateDepthStencilView(renderTarget->depthStencilTexture->texture, &descDSV, &renderTarget->depthStencilView) != S_OK)
    {
        return false;
    }

    return true;
}

void FinalProcessor::ReleaseBackBuffer()
{
    if (renderTarget && renderTarget->renderTargetViews)
    {
        if (renderTarget->renderTargetViews[0])
        {
            renderTarget->renderTargetViews[0]->Release();
            renderTarget->renderTargetViews[0] = nullptr;
        }

        delete[] renderTarget->renderTargetViews;
        renderTarget->renderTargetViews = nullptr;
    }
}


bool FinalProcessor::CreateRenderTarget(int width, int height)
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



	renderTarget = new RenderTarget;
	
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



	ID3D11Texture2D *backBufferTexture 	= nullptr;

	if (SwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID *)&backBufferTexture) != S_OK)
	{
		return false;
	}

	
	renderTarget->renderTargetViews = new ID3D11RenderTargetView *[1];


	if (Device->CreateRenderTargetView(backBufferTexture, nullptr, &renderTarget->renderTargetViews[0]) != S_OK)
	{
		backBufferTexture->Release();
		backBufferTexture= nullptr;
		return false;
	}

	
	backBufferTexture->Release();
	backBufferTexture = nullptr;


	renderTarget->depthStencilTexture = new Texture;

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

	renderTarget = renderTarget;

	return true;
}


bool FinalProcessor::PreparePipeline(int width, int height)
{
	// code

	D3D11_RASTERIZER_DESC rasterDesc;
	ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.CullMode = D3D11_CULL_NONE;
	rasterDesc.FrontCounterClockwise = TRUE;
	rasterDesc.ScissorEnable = false;
	rasterDesc.MultisampleEnable = false;
	if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState) != S_OK)
	{	
		SAFE_RELEASE(rasterizerState);
		return false;
	}


	// depth
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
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
	if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState) != S_OK)
	{
		SAFE_RELEASE(rasterizerState);
		SAFE_RELEASE(depthStencilState);
		return false;
	}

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
	if (Device->CreateBlendState(&blendStateDesc, &blendState) != S_OK)
	{
		SAFE_RELEASE(rasterizerState);
		SAFE_RELEASE(depthStencilState);
		SAFE_RELEASE(blendState);
		return false;
	}




	CreateRenderTarget(width, height);


	if (!renderTarget)
	{
		SAFE_RELEASE(rasterizerState);
		SAFE_RELEASE(depthStencilState);
		SAFE_RELEASE(blendState);
		return false;
	}

	return true;
}

void FinalProcessor::RenderPostProcess(Texture* colorTexture, Texture* godRaysTexture)
{
	// code

	if (!colorTexture)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

	// render target


	if (!renderTarget->renderTargetViews ||
		!renderTarget->renderTargetViews[0] ||
		!renderTarget->depthStencilView)
	{
		return;
	}

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);
	DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[0], Color(0.0f,0.0f,0.0f,0.0f));
	DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, 1.0f, 0);

	// input Assembler

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
	
	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
	{
		return;
	}

	ShaderProgram *finalPassEffectShader = shaderManager->Get(FINAL_PASS_EFFECT_SHADER);


	DeviceContext->VSSetShader(finalPassEffectShader->vertexShader, 	nullptr, 0);

	DeviceContext->GSSetShader(finalPassEffectShader->geometryShader, 	nullptr, 0);

	DeviceContext->PSSetShader(finalPassEffectShader->pixelShader, 		nullptr, 0);


	// texture
	
	
	DeviceContext->PSSetShaderResources(0, 1, &colorTexture->shaderResourceView);

	DeviceContext->PSSetSamplers(0, 1, &colorTexture->sampler);

    DeviceContext->PSSetShaderResources(1, 1, &godRaysTexture->shaderResourceView);

    DeviceContext->PSSetSamplers(1, 1, &godRaysTexture->sampler);


	// render

	DeviceContext->Draw(2, 0);

	// unbind


    ID3D11ShaderResourceView* nullSRV[16] = {};
    int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}


void FinalProcessor::RenderPostProcess(Texture* colorTexture)
{
	// code

	if (!colorTexture)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

	// render target


	if (!renderTarget->renderTargetViews ||
		!renderTarget->renderTargetViews[0] ||
		!renderTarget->depthStencilView)
	{
		return;
	}

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);
	DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[0], Color(0.0f,0.0f,0.0f,0.0f));
	DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, 1.0f, 0);

	// input Assembler

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
	
	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);


	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
	{
		return;
	}

	ShaderProgram *finalPassShader = shaderManager->Get(FINAL_PASS_SHADER);


	DeviceContext->VSSetShader(finalPassShader->vertexShader, 	nullptr, 0);

	DeviceContext->GSSetShader(finalPassShader->geometryShader, nullptr, 0);

	DeviceContext->PSSetShader(finalPassShader->pixelShader, 	nullptr, 0);


	// texture
	
	DeviceContext->PSSetShaderResources(0, 1, &colorTexture->shaderResourceView);
		
	DeviceContext->PSSetSamplers(0, 1, &colorTexture->sampler);



	// render

	DeviceContext->Draw(2, 0);

	// unbind


    ID3D11ShaderResourceView* nullSRV[16] = {};
    int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

ID3D11RasterizerState *FinalProcessor::GetRasterizerState() const
{
    return rasterizerState;
}

ID3D11BlendState *FinalProcessor::GetBlendState() const
{
    return blendState;
}

ID3D11DepthStencilState *FinalProcessor::GetDepthStencilState() const
{
    return depthStencilState;
}


RenderTarget *FinalProcessor::GetRenderTarget() const
{
    return renderTarget;
}

void FinalProcessor::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void FinalProcessor::Deallocate()
{
    SAFE_RELEASE(rasterizerState);
    SAFE_RELEASE(depthStencilState);
    SAFE_RELEASE(blendState);

    if (renderTarget)
    {
        if (renderTarget->renderTargetViews)
        {
            if (renderTarget->renderTargetViews[0])
            {
                renderTarget->renderTargetViews[0]->Release();
                renderTarget->renderTargetViews[0] = nullptr;
            }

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

            SAFE_RELEASE(texture->shaderResourceView);
            SAFE_RELEASE(texture->texture);

            if (texture->sampler)
            {
                SAFE_RELEASE(texture->sampler);

                texture->sampler = nullptr;
            }

            delete texture;
            renderTarget->depthStencilTexture = nullptr;
        }

        delete renderTarget;
        renderTarget = nullptr;
    }
}