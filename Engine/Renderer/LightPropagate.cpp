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

#include "LightPropagate.h"
#include "stdafx.h"
#include "Renderer.h"



bool LightPropagate::PreparePipeline(void)
{
	// code

	{
		currentLightRTIndices[FINE_GRID] = 0;
		currentLightRTIndices[COARSE_GRID] = 0;
	}

	return true;
}

void LightPropagate::PropogateLightFineGrid(void)
{
	// code

	if (!renderer)
	return;

	currentLightRTIndices[FINE_GRID] = 0;

	// FINE GRID

	for (int i = 0; i < 10; i++)
	{
		// render target

		int *index = renderer->GetLightPropagate()->GetCurrentLightRTIndices();

		RenderTarget *renderTarget = renderer->GetGridIllum()->GetLightRT(FINE_GRID, 1 - index[FINE_GRID]);


		DeviceContext->RSSetViewports(1, &renderTarget->viewport);

		DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

		ID3D11UnorderedAccessView *sbUnorderedAccessViews[MAX_NUM_COLOR_BUFFERS];

		for (int i = 0; i < 3; i++)
			sbUnorderedAccessViews[i] = renderTarget->frameBufferTextures[i].unorderedAccessView;

		DeviceContext->CSSetUnorderedAccessViews(0, 3, &sbUnorderedAccessViews[0], nullptr);

		// clear

		for (int i = 0; i < renderTarget->numColorBuffers; i++)
			DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);

		DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, CLEAR_DEPTH, CLEAR_STENCIL);


		// shader

		ShaderManager* shaderManager = renderer->GetShaderManager();

		if (!shaderManager)
    	return;


		if ((useOcclusion) && (i > 0))
		{
			ShaderProgram* lightPropagateFineGridWithOcclusionShader = shaderManager->Get(LIGHT_PROPAGATE_FINE_GRID_WITH_OCCLUSION);

			DeviceContext->VSSetShader(nullptr, nullptr, 0);
			DeviceContext->GSSetShader(nullptr, nullptr, 0);
			DeviceContext->PSSetShader(nullptr, nullptr, 0);
			DeviceContext->CSSetShader(lightPropagateFineGridWithOcclusionShader->computeShader, nullptr, 0);
		}
		else
		{
			ShaderProgram* lightPropagateFineGridWithoutOcclusionShader = shaderManager->Get(LIGHT_PROPAGATE_FINE_GRID_WITHOUT_OCCLUSION);

			DeviceContext->VSSetShader(nullptr, nullptr, 0);
			DeviceContext->GSSetShader(nullptr, nullptr, 0);
			DeviceContext->PSSetShader(nullptr, nullptr, 0);
			DeviceContext->CSSetShader(lightPropagateFineGridWithoutOcclusionShader->computeShader, nullptr, 0);
		}


		// shader parameters

		
		ID3D11ShaderResourceView *shaderResourceViewFineGrid = renderer->GetVoxel()->GetShaderResourceViewFineGrid();

		DeviceContext->CSSetShaderResources(9, 1, &shaderResourceViewFineGrid);

		// set custom textures

		Texture *customTextures[NUM_CUSTOM_TEXURES];

		for (int j = 0; j < NUM_CUSTOM_TEXURES; j++)
		{
			customTextures[j] = nullptr;
		}

		renderTarget = nullptr;


		renderTarget = renderer->GetGridIllum()->GetLightRT(FINE_GRID, index[FINE_GRID]);


		customTextures[0] = &(renderTarget->frameBufferTextures[0]);
		customTextures[1] = &(renderTarget->frameBufferTextures[1]);
		customTextures[2] = &(renderTarget->frameBufferTextures[2]);

		for (int j = 0; j < NUM_CUSTOM_TEXURES; j++)
		{
			textureBP bindingPoint = (textureBP)(CUSTOM0_TEX_BP + j);
			if (customTextures[j] != nullptr)
			{
				DeviceContext->CSSetShaderResources(bindingPoint, 1, &customTextures[j]->shaderResourceView);

				DeviceContext->CSSetSamplers(bindingPoint, 1, &customTextures[j]->sampler);
			}
		}

		// render mode

		DeviceContext->Dispatch(4, 4, 4);

		// UnbindShaderResources();

		ID3D11ShaderResourceView *shaderResourceViews[] =
			{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
		int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;
		DeviceContext->CSSetShaderResources(0, numViews, shaderResourceViews);

		ID3D11UnorderedAccessView *unorderedAccessViews[MAX_NUM_COLOR_BUFFERS] =
			{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
		DeviceContext->CSSetUnorderedAccessViews(0, MAX_NUM_COLOR_BUFFERS, unorderedAccessViews, nullptr);

		currentLightRTIndices[FINE_GRID] = 1 - currentLightRTIndices[FINE_GRID];
	}
	currentLightRTIndices[FINE_GRID] = 0;
}


void LightPropagate::PropogateLightCoarseGrid(void)
{
	// code

	if (!renderer)
	return;

	currentLightRTIndices[COARSE_GRID] = 0;

	for (int i = 0; i < 10; i++)
	{
		// render target

		int *index = renderer->GetLightPropagate()->GetCurrentLightRTIndices();

		RenderTarget *renderTarget = renderer->GetGridIllum()->GetLightRT(COARSE_GRID, index[1 - COARSE_GRID]);

		DeviceContext->RSSetViewports(1, &renderTarget->viewport);

		DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

		ID3D11UnorderedAccessView *sbUnorderedAccessViews[MAX_NUM_COLOR_BUFFERS];

		for (int i = 0; i < 3; i++)
			sbUnorderedAccessViews[i] = renderTarget->frameBufferTextures[i].unorderedAccessView;

		DeviceContext->CSSetUnorderedAccessViews(0, 3, &sbUnorderedAccessViews[0], nullptr);

		// clear

		for (int i = 0; i < renderTarget->numColorBuffers; i++)
			DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[i], CLEAR_COLOR);

		DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, CLEAR_DEPTH, CLEAR_STENCIL);

		// shader

		ShaderManager* shaderManager = renderer->GetShaderManager();

		if (!shaderManager)
    	return;


		if ((useOcclusion) && (i > 0))
		{
			ShaderProgram* lightPropagateCoarseGridWithOcclusionShader = shaderManager->Get(LIGHT_PROPAGATE_COARSE_GRID_WITH_OCCLUSION);

			DeviceContext->VSSetShader(nullptr, nullptr, 0);
			DeviceContext->GSSetShader(nullptr, nullptr, 0);
			DeviceContext->PSSetShader(nullptr, nullptr, 0);
			DeviceContext->CSSetShader(lightPropagateCoarseGridWithOcclusionShader->computeShader, nullptr, 0);
		}
		else
		{
			ShaderProgram* lightPropagateCoarseGridWithoutOcclusionShader = shaderManager->Get(LIGHT_PROPAGATE_COARSE_GRID_WITHOUT_OCCLUSION);

			DeviceContext->VSSetShader(nullptr, nullptr, 0);
			DeviceContext->GSSetShader(nullptr, nullptr, 0);
			DeviceContext->PSSetShader(nullptr, nullptr, 0);
			DeviceContext->CSSetShader(lightPropagateCoarseGridWithoutOcclusionShader->computeShader, nullptr, 0);
		}


		// shader parameters

		ID3D11ShaderResourceView *shaderResourceViewCoarseGrid = renderer->GetVoxel()->GetShaderResourceViewCoarseGrid();

		DeviceContext->CSSetShaderResources(10, 1, &shaderResourceViewCoarseGrid);

		Texture *customTextures[NUM_CUSTOM_TEXURES];

		for (int j = 0; j < NUM_CUSTOM_TEXURES; j++)
		{
			customTextures[j] = nullptr;
		}

		renderTarget = nullptr;


		renderTarget = renderer->GetGridIllum()->GetLightRT(COARSE_GRID, index[COARSE_GRID]);

		customTextures[0] = &(renderTarget->frameBufferTextures[0]);
		customTextures[1] = &(renderTarget->frameBufferTextures[1]);
		customTextures[2] = &(renderTarget->frameBufferTextures[2]);

		for (int j = 0; j < NUM_CUSTOM_TEXURES; j++)
		{
			textureBP bindingPoint = (textureBP)(CUSTOM0_TEX_BP + j);
			if (customTextures[j] != nullptr)
			{
				DeviceContext->CSSetShaderResources(bindingPoint, 1, &customTextures[j]->shaderResourceView);

				DeviceContext->CSSetSamplers(bindingPoint, 1, &customTextures[j]->sampler);
			}
		}

		// render mode

		DeviceContext->Dispatch(4, 4, 4);

		// UnbindShaderResources();

		ID3D11ShaderResourceView *shaderResourceViews[] =
			{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
		int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;
		DeviceContext->CSSetShaderResources(0, numViews, shaderResourceViews);

		ID3D11UnorderedAccessView *unorderedAccessViews[MAX_NUM_COLOR_BUFFERS] =
			{nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
		DeviceContext->CSSetUnorderedAccessViews(0, MAX_NUM_COLOR_BUFFERS, unorderedAccessViews, nullptr);

		currentLightRTIndices[COARSE_GRID] = 1 - currentLightRTIndices[COARSE_GRID];
	}
	currentLightRTIndices[COARSE_GRID] = 0;
}

int *LightPropagate::GetCurrentLightRTIndices() { return currentLightRTIndices; }

bool LightPropagate::GetUseOcclusion() const { return useOcclusion; }

void LightPropagate::SetUseOcclusion(bool value) { useOcclusion = value; }

void LightPropagate::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void LightPropagate::Deallocate()
{
    currentLightRTIndices[0] = 0;
    currentLightRTIndices[1] = 0;
}
