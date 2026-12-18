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

#include "GlobalIllum.h"
#include "stdafx.h"
#include "Renderer.h"



bool GlobalIllum::PreparePipeline(void)
{
    {	
		// Non Cull RS
		D3D11_RASTERIZER_DESC rasterDesc;
		ZeroMemory(&rasterDesc,sizeof(D3D11_RASTERIZER_DESC));
		rasterDesc.FillMode 				= D3D11_FILL_SOLID;
		rasterDesc.CullMode 				= D3D11_CULL_NONE;
		rasterDesc.FrontCounterClockwise 	= TRUE;
		rasterDesc.ScissorEnable 			= false;
		rasterDesc.MultisampleEnable 		= false;

		if(Device->CreateRasterizerState(&rasterDesc,&rasterizerState)!=S_OK)
		{
			return false;
		}

		// depth
		D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
		depthStencilDesc.DepthEnable 					= false;
		depthStencilDesc.DepthWriteMask 				= (D3D11_DEPTH_WRITE_MASK)false;
		depthStencilDesc.DepthFunc 						= D3D11_COMPARISON_LESS_EQUAL;
		depthStencilDesc.StencilEnable 					= false;
		depthStencilDesc.StencilReadMask 				= ~0;
		depthStencilDesc.StencilWriteMask 				= ~0;
		depthStencilDesc.FrontFace.StencilFailOp 		= D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.FrontFace.StencilDepthFailOp 	= D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.FrontFace.StencilPassOp 		= D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.FrontFace.StencilFunc 			= D3D11_COMPARISON_ALWAYS;
		depthStencilDesc.BackFace.StencilFailOp 		= D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.BackFace.StencilDepthFailOp 	= D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.BackFace.StencilPassOp 		= D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.BackFace.StencilFunc 			= D3D11_COMPARISON_ALWAYS;

		if(Device->CreateDepthStencilState(&depthStencilDesc,&depthStencilState)!=S_OK)
		{
			return false;
		}

		D3D11_BLEND_DESC blendStateDesc;
		ZeroMemory(&blendStateDesc,sizeof(D3D11_BLEND_DESC));
		blendStateDesc.AlphaToCoverageEnable 					= FALSE;
		blendStateDesc.IndependentBlendEnable 					= FALSE;
		blendStateDesc.RenderTarget[0].BlendEnable 				= true;
		blendStateDesc.RenderTarget[0].SrcBlend 				= D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlend 				= D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOp 					= D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].SrcBlendAlpha 			= D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlendAlpha 			= D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOpAlpha 			= D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].RenderTargetWriteMask 	= D3D11_COLOR_WRITE_ENABLE_ALL;

		if(Device->CreateBlendState(&blendStateDesc,&blendState)!=S_OK)
		{
			return false;
		}

	}

	{
		D3D11_BUFFER_DESC bufferDesc;
		ZeroMemory(&bufferDesc, sizeof(bufferDesc));
		bufferDesc.ByteWidth = sizeof(GLOBAL_ILLUMINATION_CBUFFER);
		bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
		bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		HRESULT hr = Device->CreateBuffer(&bufferDesc, nullptr, &constantBuffer);

		if (FAILED(hr))
		{
			return false;
		}

		// Initialize buffer

		D3D11_MAPPED_SUBRESOURCE mappedResource;

		ZeroMemory(&mappedResource, sizeof(mappedResource));

		hr = DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource );

		if (FAILED(hr))
		{
			return false;
		}

		GLOBAL_ILLUMINATION_CBUFFER* bufferData = (GLOBAL_ILLUMINATION_CBUFFER*)mappedResource.pData;

		ZeroMemory(bufferData, sizeof(GLOBAL_ILLUMINATION_CBUFFER));

		bufferData->indirectOnly = 0;

		DeviceContext->Unmap(constantBuffer, 0);
	}


    return true;
}

void GlobalIllum::UpdateBuffer(LightingMode lightingMode)
{
    if (!constantBuffer || !DeviceContext)
    {
        return;
    }

    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    HRESULT hr = DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource );

    if (FAILED(hr))
    {
        return;
    }

    GLOBAL_ILLUMINATION_CBUFFER* bufferData = (GLOBAL_ILLUMINATION_CBUFFER*)mappedResource.pData;

    ZeroMemory(bufferData, sizeof(GLOBAL_ILLUMINATION_CBUFFER));

    bufferData->indirectOnly = (lightingMode == LightingMode::LIGHTING_MODE_INDIRECT_LIGHT_ONLY) ? 1 : 0;

    DeviceContext->Unmap(constantBuffer, 0);
}

void GlobalIllum::RenderGlobalIllum(LightingMode lightingMode)
{
	// code

	 if (!DeviceContext ||
        !rasterizerState ||
        !depthStencilState ||
        !blendState )
        return;


	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f,0.0f,0.0f,0.0f), 0xFFFFFFFF);


	// render target

	RenderTarget *renderTarget = renderer->GetGBuffer()->GetRenderTarget();

	if (!renderTarget || !renderTarget->renderTargetViews || !renderTarget->renderTargetViews[0])
        return;

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);



	// buffer

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
	
	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
	
	
	// shader

	ShaderProgram* shader = renderer->GetShaderManager()->Get(GLOBAL_ILLUM_SHADER);

	if (!shader)
		return;

	DeviceContext->VSSetShader(shader->vertexShader, nullptr, 0);
	DeviceContext->GSSetShader(shader->geometryShader, nullptr, 0);
	DeviceContext->PSSetShader(shader->pixelShader, nullptr, 0);


	UpdateBuffer(lightingMode);

	
    // Bind to Pixel Shader slot b1.

    DeviceContext->PSSetConstantBuffers(1, 1, &constantBuffer);

	
	// SetShaderParams

	Scene *scene = renderer->GetScene();

	if (!scene)
		return;
		
	Camera *camera = scene->GetCamera();

	ID3D11Buffer *buffer = camera->GetConstantBuffer();

	DeviceContext->VSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->GSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->PSSetConstantBuffers(0, 1, &buffer);

	ID3D11Buffer *voxelBuffer = renderer->GetVoxel()->GetUniformBufferGrid();

	DeviceContext->VSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->PSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->GSSetConstantBuffers(2, 1, &voxelBuffer);


	Texture *colorTexture = &(renderTarget->frameBufferTextures[1]); // albedoGloss

	if (!colorTexture || !colorTexture->shaderResourceView || !colorTexture->sampler)
	return;
	
	DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);
	DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);
	DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);

	DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);
	DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);
	DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);


	Texture *normalTexture = &(renderTarget->frameBufferTextures[2]); // normalDepth

	if (!normalTexture || !normalTexture->shaderResourceView || !normalTexture->sampler)
	return;

	DeviceContext->VSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);
	DeviceContext->PSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);
	DeviceContext->GSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);

	DeviceContext->VSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);
	DeviceContext->PSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);
	DeviceContext->GSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);


	Texture *customTextures[NUM_CUSTOM_TEXURES];

    renderTarget = nullptr;

	int *index = renderer->GetLightPropagate()->GetCurrentLightRTIndices();

	renderTarget = renderer->GetGridIllum()->GetLightRT(FINE_GRID, index[FINE_GRID]);


	if (renderTarget && renderTarget->numColorBuffers >= 3)
	{
		customTextures[0] = &(renderTarget->frameBufferTextures[0]);
		customTextures[1] = &(renderTarget->frameBufferTextures[1]);
		customTextures[2] = &(renderTarget->frameBufferTextures[2]);
	}

	renderTarget = nullptr;

	renderTarget = renderer->GetGridIllum()->GetLightRT(COARSE_GRID, index[COARSE_GRID]);


	if (renderTarget && renderTarget->numColorBuffers >= 3)
	{
		customTextures[3] = &(renderTarget->frameBufferTextures[0]);
		customTextures[4] = &(renderTarget->frameBufferTextures[1]);
		customTextures[5] = &(renderTarget->frameBufferTextures[2]);
	}

	// set custom textures
	for (int i = 0; i < NUM_CUSTOM_TEXURES; i++)
	{
		textureBP bindingPoint = (textureBP)(CUSTOM0_TEX_BP + i);

		if (customTextures[i])
		{
			DeviceContext->VSSetShaderResources(bindingPoint, 1, &customTextures[i]->shaderResourceView);
			DeviceContext->PSSetShaderResources(bindingPoint, 1, &customTextures[i]->shaderResourceView);
			DeviceContext->GSSetShaderResources(bindingPoint, 1, &customTextures[i]->shaderResourceView);

			DeviceContext->VSSetSamplers(bindingPoint, 1, &customTextures[i]->sampler);
			DeviceContext->PSSetSamplers(bindingPoint, 1, &customTextures[i]->sampler);
			DeviceContext->GSSetSamplers(bindingPoint, 1, &customTextures[i]->sampler);
		}
	}


	// draw

	DeviceContext->Draw(2, 0);

	// unbind
    const int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;
    static_assert(NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP <= 32, "SRV array too small");

    ID3D11ShaderResourceView* nullSRVs[32] = {};
    DeviceContext->VSSetShaderResources(0, numViews, nullSRVs);
    DeviceContext->GSSetShaderResources(0, numViews, nullSRVs);
    DeviceContext->PSSetShaderResources(0, numViews, nullSRVs);
}

void GlobalIllum::RenderClearPass()
{
	// code

    if (!DeviceContext)
        return;

	DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

	ID3D11UnorderedAccessView *sbUnorderedAccessViews[MAX_NUM_SB_BUFFERS] = { nullptr, nullptr };

	ID3D11UnorderedAccessView *unorderedAccessViewFineGrid 		= renderer->GetVoxel()->GetUnorderedAccessViewFineGrid();
	ID3D11UnorderedAccessView *unorderedAccessViewCoarseGrid 	= renderer->GetVoxel()->GetUnorderedAccessViewCoarseGrid();

	sbUnorderedAccessViews[0] = unorderedAccessViewFineGrid;
	sbUnorderedAccessViews[1] = unorderedAccessViewCoarseGrid;

	if (!sbUnorderedAccessViews[0] || !sbUnorderedAccessViews[1])
        return;

	DeviceContext->CSSetUnorderedAccessViews(0, 2, sbUnorderedAccessViews, nullptr);

	ShaderProgram* shader = renderer->GetShaderManager()->Get(GLOBAL_ILLUM_GRID_CLEAR_SHADER);

	if (!shader || !shader->computeShader)
		return;

	DeviceContext->CSSetShader(shader->computeShader, nullptr, 0);


	// dispatch

	DeviceContext->Dispatch(4, 4, 4);


    const int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;
    static_assert(NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP <= 32, "SRV array too small");

    ID3D11ShaderResourceView* nullSRVs[32] = {};
    DeviceContext->CSSetShaderResources(0, numViews, nullSRVs);

    ID3D11UnorderedAccessView* nullUAVs[2] = { nullptr, nullptr };
    DeviceContext->CSSetUnorderedAccessViews(0, 2, nullUAVs, nullptr);
}

ID3D11RasterizerState *GlobalIllum::GetRasterizerState() const { return rasterizerState; }
ID3D11DepthStencilState *GlobalIllum::GetDepthStencilState() const { return depthStencilState; }
ID3D11BlendState *GlobalIllum::GetBlendState() const { return blendState; }


void GlobalIllum::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void GlobalIllum::Deallocate()
{
    SAFE_RELEASE(rasterizerState);
    SAFE_RELEASE(depthStencilState);
    SAFE_RELEASE(blendState);
}