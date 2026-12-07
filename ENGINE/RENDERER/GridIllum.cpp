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

#include "GridIllum.h"
#include "stdafx.h"
#include "Renderer.h"


RenderTarget *GridIllum::CreateGridIllumRenderTarget(int width, int height, int depth, texFormats format, bool depthStencil, int numColorBuffers, DX11_SAMPLER *sampler, bool useUAV)
{

	if (numColorBuffers < 0 || numColorBuffers > MAX_NUM_COLOR_BUFFERS)
		return nullptr;

	// smapler

	DX11_SAMPLER *linearSampler = new DX11_SAMPLER;
	if (!linearSampler)
		return nullptr;

	SAMPLER_DESC desc;

	linearSampler->desc = desc;
	D3D11_SAMPLER_DESC samplerDesc;
	ZeroMemory(&samplerDesc, sizeof(samplerDesc));
	samplerDesc.Filter = (D3D11_FILTER)desc.filter;
	samplerDesc.AddressU = (D3D11_TEXTURE_ADDRESS_MODE)desc.adressU;
	samplerDesc.AddressV = (D3D11_TEXTURE_ADDRESS_MODE)desc.adressV;
	samplerDesc.AddressW = (D3D11_TEXTURE_ADDRESS_MODE)desc.adressW;
	samplerDesc.MipLODBias = desc.lodBias;
	samplerDesc.MaxAnisotropy = desc.maxAnisotropy;
	samplerDesc.ComparisonFunc = (D3D11_COMPARISON_FUNC)desc.compareFunc;
	memcpy(samplerDesc.BorderColor, desc.borderColor, sizeof(Color));
	samplerDesc.MinLOD = (desc.minLOD + FLT_MAX) * 0.5f;
	samplerDesc.MaxLOD = (desc.maxLOD + FLT_MAX) * 0.5f;
	if (Device->CreateSamplerState(&samplerDesc, &linearSampler->sampler) != S_OK)
	{
		if (linearSampler)
			delete linearSampler;

		return false;
	}

	// render target

	RenderTarget *renderTarget = new RenderTarget;
	if (!renderTarget)
	{
		linearSampler->sampler->Release();
		delete linearSampler;
		return nullptr;
	}

	renderTarget->width = width;
	renderTarget->height = height;
	renderTarget->depth = depth;
	renderTarget->depthStencil = depthStencil;
	renderTarget->numColorBuffers = numColorBuffers;

	if (numColorBuffers == 0 && !depthStencil)
		return renderTarget;

	renderTarget->viewport.TopLeftX = 0.0f;
	renderTarget->viewport.TopLeftY = 0.0f;
	renderTarget->viewport.Width = (float)width;
	renderTarget->viewport.Height = (float)height;
	renderTarget->viewport.MinDepth = 0.0f;
	renderTarget->viewport.MaxDepth = 1.0f;

	if (numColorBuffers > 0)
	{
		renderTarget->clearMask = COLOR_CLEAR_BIT;
		renderTarget->frameBufferTextures = new Texture[numColorBuffers];
		if (!renderTarget->frameBufferTextures)
		{
			return nullptr;
		}

		renderTarget->renderTargetViews = new ID3D11RenderTargetView *[numColorBuffers];
		if (!renderTarget->renderTargetViews)
		{
			return nullptr;
		}
	}

	// create renderable

	for (int i = 0; i < numColorBuffers; i++)
	{
		// texture description

		D3D11_TEXTURE2D_DESC textureDesc;
		ZeroMemory(&textureDesc, sizeof(textureDesc));
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.ArraySize = depth;
		textureDesc.MipLevels = 1;
		textureDesc.Format = (DXGI_FORMAT)format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Usage = D3D11_USAGE_DEFAULT;
		if (format != TEX_FORMAT_DEPTH24)
			textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
		else
			textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
		if (useUAV)
			textureDesc.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;
		textureDesc.CPUAccessFlags = 0;
		textureDesc.MiscFlags = 0;

		if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&renderTarget->frameBufferTextures[i].texture) != S_OK)
		{
			return nullptr;
		}

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		if (format != TEX_FORMAT_DEPTH24)
			srvDesc.Format = textureDesc.Format;
		else
			srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
		srvDesc.Texture2DArray.MipLevels = 1;
		srvDesc.Texture2DArray.MostDetailedMip = 0;
		srvDesc.Texture2DArray.ArraySize = depth;
		srvDesc.Texture2DArray.FirstArraySlice = 0;
		if (Device->CreateShaderResourceView(renderTarget->frameBufferTextures[i].texture, &srvDesc, &renderTarget->frameBufferTextures[i].shaderResourceView) != S_OK)
		{
			return nullptr;
		}

		if (Device->CreateUnorderedAccessView(renderTarget->frameBufferTextures[i].texture, nullptr, &renderTarget->frameBufferTextures[i].unorderedAccessView) != S_OK)
		{
			return nullptr;
		}

		renderTarget->frameBufferTextures[i].sampler = linearSampler->sampler;

		if (Device->CreateRenderTargetView(renderTarget->frameBufferTextures[i].texture, nullptr, &renderTarget->renderTargetViews[i]) != S_OK)
		{
			return nullptr;
		}
	}

	return renderTarget;
}

bool GridIllum::PreparePipeline(void)
{
	// code

	// Create for each grid resolution a 32x32x32 2D texture array with 3 attached render-targets (one for each second order spherical
	// harmonics coefficients for each color channel). Since this render-targets will be further used for the light propagation step,
	// for each grid resolution two MRTs are required (for iterative rendering).

	lightRTs[FINE_GRID][0] 		= CreateGridIllumRenderTarget(32, 32, 32, TEX_FORMAT_RGBA16F, false, 3, nullptr, true);
	
	lightRTs[FINE_GRID][1] 		= CreateGridIllumRenderTarget(32, 32, 32, TEX_FORMAT_RGBA16F, false, 3, nullptr, true);

	lightRTs[COARSE_GRID][0] 	= CreateGridIllumRenderTarget(32, 32, 32, TEX_FORMAT_RGBA16F, false, 3, nullptr, true);

	lightRTs[COARSE_GRID][1] 	= CreateGridIllumRenderTarget(32, 32, 32, TEX_FORMAT_RGBA16F, false, 3, nullptr, true);

	if (!lightRTs[FINE_GRID][0] || !lightRTs[FINE_GRID][1] || !lightRTs[COARSE_GRID][0] || !lightRTs[COARSE_GRID][1])
	{
		return false;
	}

	// states

	D3D11_RASTERIZER_DESC rasterDesc;
	ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.CullMode = D3D11_CULL_NONE;
	rasterDesc.FrontCounterClockwise = TRUE;
	rasterDesc.ScissorEnable = false;
	rasterDesc.MultisampleEnable = false;
	if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState) != S_OK)
	{
		std::cout << "Failed to create rasterizer state" << std::endl;
		return false;
	}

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
		std::cout << "Failed to create depth stencil state" << std::endl;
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
		std::cout << "Failed to create blend state" << std::endl;
		return false;
	}

	// shader

	// dir light
	

	// point light
	

	return true;
}

void GridIllum::IlluminateFineGridPointLight(void)
{
	// code

	if (!renderer)
	return;

	if (!DeviceContext || !rasterizerState ||
		!depthStencilState || !blendState)
		return;

	RenderTarget *renderTarget = lightRTs[FINE_GRID][0];
	if (!renderTarget || renderTarget->numColorBuffers <= 0)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

	// render target

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(renderTarget->numColorBuffers, renderTarget->renderTargetViews, nullptr);

	for (int i = 0; i < renderTarget->numColorBuffers; i++)
	{
		DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);
	}

	DeviceContext->ClearDepthStencilView(nullptr, 0, CLEAR_DEPTH, CLEAR_STENCIL);

	// buffers

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	// shader


	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* pointLightFineGridGridIllumShader = shaderManager->Get(POINT_LIGHT_FINE_GRID_ILLUM_SHADER);

	DeviceContext->VSSetShader(pointLightFineGridGridIllumShader->vertexShader, 		nullptr, 0);

	DeviceContext->GSSetShader(pointLightFineGridGridIllumShader->geometryShader, 		nullptr, 0);

	DeviceContext->PSSetShader(pointLightFineGridGridIllumShader->pixelShader, 			nullptr, 0);



	// SetShaderParams

	// set light uniform-buffer
	Scene *scene = renderer->GetScene();

	if (!scene)
		return;

	PointLight *pointLight = scene->GetPointLight();

	ID3D11Buffer *lightBuffer = pointLight->GetUniformBuffer();

	DeviceContext->VSSetConstantBuffers(1, 1, &lightBuffer);
	DeviceContext->PSSetConstantBuffers(1, 1, &lightBuffer);
	DeviceContext->GSSetConstantBuffers(1, 1, &lightBuffer);

	ID3D11Buffer *voxelBuffer = renderer->GetVoxel()->GetUniformBufferGrid();

	DeviceContext->VSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->PSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->GSSetConstantBuffers(2, 1, &voxelBuffer);

	// set custom structured buffers

	ID3D11ShaderResourceView *srvFineGrid = renderer->GetVoxel()->GetShaderResourceViewFineGrid();

	DeviceContext->VSSetShaderResources(9, 1, &srvFineGrid);
	DeviceContext->GSSetShaderResources(9, 1, &srvFineGrid);
	DeviceContext->PSSetShaderResources(9, 1, &srvFineGrid);

	// set color texture

	DirectionalLight *directionalLight = scene->GetDirectionalLight();

	Texture * shadowTexture = directionalLight->GetShadowMapDepthStencilTexture();

	if (shadowTexture && shadowTexture->shaderResourceView && shadowTexture->sampler)
	{
		// shadow map

		DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
	}

	// draw

	DeviceContext->DrawInstanced(2, 32, 0, 0);


	// unbind

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

void GridIllum::IlluminateCoarseGridPointLight(void)
{
	// code
	
	if (!renderer)
	return;

	if (!DeviceContext || !rasterizerState ||
		!depthStencilState || !blendState)
		return;

	RenderTarget *renderTarget = lightRTs[COARSE_GRID][0];
	if (!renderTarget || renderTarget->numColorBuffers <= 0)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

	// render target

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(renderTarget->numColorBuffers, renderTarget->renderTargetViews, nullptr);

	for (int i = 0; i < renderTarget->numColorBuffers; i++)
	{
		DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);
	}

	DeviceContext->ClearDepthStencilView(nullptr, 0, CLEAR_DEPTH, CLEAR_STENCIL);

	// buffers

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);


	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* pointLightCoarseGridGridIllumShader = shaderManager->Get(POINT_LIGHT_COARSE_GRID_ILLUM_SHADER);

	DeviceContext->VSSetShader(pointLightCoarseGridGridIllumShader->vertexShader, 		nullptr, 0);

	DeviceContext->GSSetShader(pointLightCoarseGridGridIllumShader->geometryShader, 	nullptr, 0);

	DeviceContext->PSSetShader(pointLightCoarseGridGridIllumShader->pixelShader, 		nullptr, 0);



	// SetShaderParams

	// set light uniform-buffer
	Scene *scene = renderer->GetScene();

	if (!scene)
		return;

	PointLight *pointLight = scene->GetPointLight();

	ID3D11Buffer *lightBuffer = pointLight->GetUniformBuffer();

	DeviceContext->VSSetConstantBuffers(1, 1, &lightBuffer);
	DeviceContext->PSSetConstantBuffers(1, 1, &lightBuffer);
	DeviceContext->GSSetConstantBuffers(1, 1, &lightBuffer);

	// set custom uniform-buffer

	ID3D11Buffer *unifromBuffer = renderer->GetVoxel()->GetUniformBufferGrid();

	DeviceContext->VSSetConstantBuffers(2, 1, &unifromBuffer);
	DeviceContext->PSSetConstantBuffers(2, 1, &unifromBuffer);
	DeviceContext->GSSetConstantBuffers(2, 1, &unifromBuffer);

	// set custom structured buffers

	ID3D11ShaderResourceView *srvCoarseGrid = renderer->GetVoxel()->GetShaderResourceViewCoarseGrid();

	DeviceContext->VSSetShaderResources(10, 1, &srvCoarseGrid);
	DeviceContext->GSSetShaderResources(10, 1, &srvCoarseGrid);
	DeviceContext->PSSetShaderResources(10, 1, &srvCoarseGrid);


	DirectionalLight *directionalLight = scene->GetDirectionalLight();

	// set color texture
	Texture * shadowTexture = directionalLight->GetShadowMapDepthStencilTexture();

	if (shadowTexture && shadowTexture->shaderResourceView && shadowTexture->sampler)
	{

		// shadow map

		DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
	}

	// draw

	DeviceContext->DrawInstanced(2, 32, 0, 0);

	// unbind

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}



void GridIllum::IlluminateFineGridDirLight(void)
{
	// code

	if (!renderer)
	return;

	if (!DeviceContext || !rasterizerState ||
		!depthStencilState || !blendState)
		return;

	RenderTarget *renderTarget = lightRTs[FINE_GRID][0];
	if (!renderTarget || renderTarget->numColorBuffers <= 0)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

	// render target

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(renderTarget->numColorBuffers, renderTarget->renderTargetViews, nullptr);

	for (int i = 0; i < renderTarget->numColorBuffers; i++)
	{
		DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);
	}

	DeviceContext->ClearDepthStencilView(nullptr, 0, CLEAR_DEPTH, CLEAR_STENCIL);

	// buffers

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* dirLightFineGridShader = shaderManager->Get(DIR_LIGHT_FINE_GRID_ILLUM_SHADER);

	DeviceContext->VSSetShader(dirLightFineGridShader->vertexShader, 	nullptr, 0);

	DeviceContext->GSSetShader(dirLightFineGridShader->geometryShader,  nullptr, 0);

	DeviceContext->PSSetShader(dirLightFineGridShader->pixelShader, 	nullptr, 0);
	

	// SetShaderParams

	Scene *scene = renderer->GetScene();

	if (!scene)
		return;

	DirectionalLight *directionalLight = scene->GetDirectionalLight();

	// set light uniform-buffer
	ID3D11Buffer *dirLightBuffer = directionalLight->GetUniformBuffer();

	DeviceContext->VSSetConstantBuffers(1, 1, &dirLightBuffer);
	DeviceContext->PSSetConstantBuffers(1, 1, &dirLightBuffer);
	DeviceContext->GSSetConstantBuffers(1, 1, &dirLightBuffer);

	ID3D11Buffer *voxelBuffer = renderer->GetVoxel()->GetUniformBufferGrid();

	DeviceContext->VSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->PSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->GSSetConstantBuffers(2, 1, &voxelBuffer);

	// set custom structured buffers

	ID3D11ShaderResourceView *shaderResourceViewFIneGrid = renderer->GetVoxel()->GetShaderResourceViewFineGrid();

	DeviceContext->VSSetShaderResources(9, 1, &shaderResourceViewFIneGrid);
	DeviceContext->GSSetShaderResources(9, 1, &shaderResourceViewFIneGrid);
	DeviceContext->PSSetShaderResources(9, 1, &shaderResourceViewFIneGrid);

	// set color texture
	Texture * shadowTexture = directionalLight->GetShadowMapDepthStencilTexture();

	if (shadowTexture && shadowTexture->shaderResourceView && shadowTexture->sampler)
	{
		// shadow map

		DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
	}

	// draw

	DeviceContext->DrawInstanced(2, 32, 0, 0);


	// unbind

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

void GridIllum::IlluminateCoarseGridDirLight(void)
{
	// code

	if (!renderer)
	return;

	if (!DeviceContext || !rasterizerState ||
		!depthStencilState || !blendState)
		return;

	RenderTarget *renderTarget = lightRTs[COARSE_GRID][0];
	if (!renderTarget || renderTarget->numColorBuffers <= 0)
		return;

	// states

	DeviceContext->RSSetState(rasterizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 0);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


	// render target

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(renderTarget->numColorBuffers, renderTarget->renderTargetViews, nullptr);

	for (int i = 0; i < renderTarget->numColorBuffers; i++)
	{
		DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);
	}

	DeviceContext->ClearDepthStencilView(nullptr, 0, CLEAR_DEPTH, CLEAR_STENCIL);


	// buffers

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);


	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* dirLightCoarseGridShader = shaderManager->Get(DIR_LIGHT_COARSE_GRID_ILLUM_SHADER);

	DeviceContext->VSSetShader(dirLightCoarseGridShader->vertexShader,   nullptr, 0);

	DeviceContext->GSSetShader(dirLightCoarseGridShader->geometryShader, nullptr, 0);

	DeviceContext->PSSetShader(dirLightCoarseGridShader->pixelShader, 	 nullptr, 0);


	// SetShaderParams

	Scene *scene = renderer->GetScene();

	if (!scene)
		return;

	DirectionalLight *directionalLight = scene->GetDirectionalLight();

	// set light uniform-buffer

	ID3D11Buffer *dirLightBuffer = directionalLight->GetUniformBuffer();

	DeviceContext->VSSetConstantBuffers(1, 1, &dirLightBuffer);
	DeviceContext->PSSetConstantBuffers(1, 1, &dirLightBuffer);
	DeviceContext->GSSetConstantBuffers(1, 1, &dirLightBuffer);

	// set custom uniform-buffer


	ID3D11Buffer *voxelBuffer = renderer->GetVoxel()->GetUniformBufferGrid();

	DeviceContext->VSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->PSSetConstantBuffers(2, 1, &voxelBuffer);
	DeviceContext->GSSetConstantBuffers(2, 1, &voxelBuffer);
	

	// set custom structured buffers

	ID3D11ShaderResourceView *shaderResourceViewCoarseGrid = renderer->GetVoxel()->GetShaderResourceViewCoarseGrid();


	DeviceContext->VSSetShaderResources(10, 1, &shaderResourceViewCoarseGrid);
	DeviceContext->GSSetShaderResources(10, 1, &shaderResourceViewCoarseGrid);
	DeviceContext->PSSetShaderResources(10, 1, &shaderResourceViewCoarseGrid);

	// set color texture
	Texture * shadowTexture = directionalLight->GetShadowMapDepthStencilTexture();

	if (shadowTexture && shadowTexture->shaderResourceView && shadowTexture->sampler)
	{

		// shadow map

		DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &shadowTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
		DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &shadowTexture->sampler);
	}

	// draw

	DeviceContext->DrawInstanced(2, 32, 0, 0);

	// unbind

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

ID3D11RasterizerState *GridIllum::GetRasterizerState() const { return rasterizerState; }
ID3D11DepthStencilState *GridIllum::GetDepthStencilState() const { return depthStencilState; }
ID3D11BlendState *GridIllum::GetBlendState() const { return blendState; }


RenderTarget *GridIllum::GetLightRT(int gridType, int index) const { return lightRTs[gridType][index]; }

void GridIllum::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void GridIllum::Deallocate()
{
    SAFE_RELEASE(rasterizerState);
    SAFE_RELEASE(depthStencilState);
    SAFE_RELEASE(blendState);


    for (int grid = 0; grid < 2; grid++)
    {
        for (int index = 0; index < 2; index++)
        {
            RenderTarget *renderTarget = lightRTs[grid][index];

            if (!renderTarget)
                continue;

            ID3D11SamplerState *sampler = nullptr;

            if (renderTarget->frameBufferTextures)
            {
                for (int i = 0; i < renderTarget->numColorBuffers; i++)
                {
                    Texture *texture = &renderTarget->frameBufferTextures[i];

                    SAFE_RELEASE(texture->shaderResourceView);
                    SAFE_RELEASE(texture->unorderedAccessView);
                    SAFE_RELEASE(texture->texture);

                    if (!sampler && texture->sampler)
                        sampler = texture->sampler;

                    texture->sampler = nullptr;
                }

                delete[] renderTarget->frameBufferTextures;
                renderTarget->frameBufferTextures = nullptr;
            }

            if (renderTarget->renderTargetViews)
            {
                for (int i = 0; i < renderTarget->numColorBuffers; i++)
                {
                    SAFE_RELEASE(renderTarget->renderTargetViews[i]);
                }

                delete[] renderTarget->renderTargetViews;
                renderTarget->renderTargetViews = nullptr;
            }



            delete renderTarget;
            lightRTs[grid][index] = nullptr;
        }
    }
}