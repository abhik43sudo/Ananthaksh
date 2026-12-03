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


#include "GodRays.h"
#include "Structinfo.h"
#include "stdafx.h"
#include "Scene.h"
#include "Renderer.h"


bool GodRays::SetRenderer(Renderer* renderer)
{
    if (!renderer)
        return false;

    this->renderer = renderer;

    return true;
}


bool GodRays::PreparePipeline_GodRays(int width, int height)
{
    if (width <= 0 || height <= 0)
        return false;

    Deallocate();

    occlusionRenderTarget = new RenderTarget();

    if (!occlusionRenderTarget)
        return false;

    occlusionRenderTarget->width = width;
    occlusionRenderTarget->height = height;
    occlusionRenderTarget->depth = 1;
    occlusionRenderTarget->depthStencil = false;
    occlusionRenderTarget->numColorBuffers = 1;
    occlusionRenderTarget->clearMask = COLOR_CLEAR_BIT;

    // Viewport

    occlusionRenderTarget->viewport.TopLeftX = 0.0f;
    occlusionRenderTarget->viewport.TopLeftY = 0.0f;
    occlusionRenderTarget->viewport.Width = (float)width;
    occlusionRenderTarget->viewport.Height = (float)height;
    occlusionRenderTarget->viewport.MinDepth = 0.0f;
    occlusionRenderTarget->viewport.MaxDepth = 1.0f;

    // Color texture

    occlusionRenderTarget->frameBufferTextures = new Texture[1];

    if (!occlusionRenderTarget->frameBufferTextures)
    {
        Deallocate();
        return false;
    }

    // Render target view array

    occlusionRenderTarget->renderTargetViews =
        new ID3D11RenderTargetView*[1]();

    if (!occlusionRenderTarget->renderTargetViews)
    {
        Deallocate();
        return false;
    }

    // Texture description

    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    ID3D11Texture2D* texture = nullptr;

    if (Device->CreateTexture2D(
        &textureDesc,
        nullptr,
        &texture) != S_OK)
    {
        Deallocate();
        return false;
    }

    occlusionRenderTarget->frameBufferTextures[0].texture = texture;

    // Shader resource view

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = textureDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    if (Device->CreateShaderResourceView(
        texture,
        &srvDesc,
        &occlusionRenderTarget->frameBufferTextures[0].shaderResourceView) != S_OK)
    {
        Deallocate();
        return false;
    }

    // Render target view

    if (Device->CreateRenderTargetView(
        texture,
        nullptr,
        &occlusionRenderTarget->renderTargetViews[0]) != S_OK)
    {
        Deallocate();
        return false;
    }

    // Linear sampler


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

    occlusionRenderTarget->frameBufferTextures[0].sampler = linearSampler->sampler;

    PrepareRadialBlurRenderTarget(width, height);

    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.ByteWidth = sizeof(RADIAL_BLUR_CBUFFER);
    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (Device->CreateBuffer(
        &bufferDesc,
        nullptr,
        &radialBlurConstantBuffer) != S_OK)
    {
        Deallocate();
        return false;
    }

    return true;
}

bool GodRays::PrepareRadialBlurRenderTarget(int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    radialBlurRenderTarget = new RenderTarget();

    if (!radialBlurRenderTarget)
    {
        return false;
    }

    radialBlurRenderTarget->width = width;
    radialBlurRenderTarget->height = height;
    radialBlurRenderTarget->depth = 1;
    radialBlurRenderTarget->depthStencil = false;
    radialBlurRenderTarget->numColorBuffers = 1;
    radialBlurRenderTarget->clearMask = COLOR_CLEAR_BIT;

    // Viewport

    radialBlurRenderTarget->viewport.TopLeftX = 0.0f;
    radialBlurRenderTarget->viewport.TopLeftY = 0.0f;
    radialBlurRenderTarget->viewport.Width = (float)width;
    radialBlurRenderTarget->viewport.Height = (float)height;
    radialBlurRenderTarget->viewport.MinDepth = 0.0f;
    radialBlurRenderTarget->viewport.MaxDepth = 1.0f;

    // Color texture

    radialBlurRenderTarget->frameBufferTextures = new Texture[1]();

    if (!radialBlurRenderTarget->frameBufferTextures)
    {
        return false;
    }

    // Render target view array

    radialBlurRenderTarget->renderTargetViews = new ID3D11RenderTargetView*[1]();

    if (!radialBlurRenderTarget->renderTargetViews)
    {
        return false;
    }

    // Texture description

    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    ID3D11Texture2D* texture = nullptr;

    if (Device->CreateTexture2D(&textureDesc, nullptr, &texture) != S_OK)
    {
        return false;
    }

    radialBlurRenderTarget->frameBufferTextures[0].texture = texture;

    // Shader resource view

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = textureDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    if (Device->CreateShaderResourceView(texture, &srvDesc, &radialBlurRenderTarget->frameBufferTextures[0].shaderResourceView) != S_OK)
    {
        return false;
    }

    // Render target view

    if (Device->CreateRenderTargetView(texture, nullptr, &radialBlurRenderTarget->renderTargetViews[0]) != S_OK)
    {
        return false;
    }

    return true;
}


void GodRays::GenerateOcclusionMask()
{
    // if (!renderer || !occlusionRenderTarget)
    //     return;

    Scene* scene = renderer->GetScene();

    // if (!scene)
    //     return;

    Camera* camera = scene->GetCamera();

    DirectionalLight* directionalLight = scene->GetDirectionalLight();

    // if (!camera || !directionalLight)
    //     return;

    RenderTarget* gbuffer = renderer->GetGBuffer()->GetRenderTarget();

    // if (!gbuffer || gbuffer->numColorBuffers < 3)
    //     return;

    Texture* normalTexture = &gbuffer->frameBufferTextures[2];

    Texture* shadowTexture = directionalLight->GetShadowMapDepthStencilTexture();

    // if (!normalTexture->shaderResourceView ||
    //     !normalTexture->sampler ||
    //     !shadowTexture ||
    //     !shadowTexture->shaderResourceView ||
    //     !shadowTexture->sampler)
    //     return;

    ShaderManager* shaderManager = renderer->GetShaderManager();

    // if (!shaderManager)
    //     return;

    ShaderProgram* shader = shaderManager->Get(GOD_RAYS_OCCLUSION_SHADER);

    // if (!shader)
    //     return;

    // Render target

    DeviceContext->RSSetViewports(1, &occlusionRenderTarget->viewport);

    DeviceContext->OMSetRenderTargets(1, occlusionRenderTarget->renderTargetViews, nullptr);

    DeviceContext->ClearRenderTargetView(occlusionRenderTarget->renderTargetViews[0], Color(0.0f, 0.0f, 0.0f, 1.0f));

    // States

    DeviceContext->RSSetState(renderer->GetQuad()->GetRasterizerState());

    DeviceContext->OMSetDepthStencilState(renderer->GetQuad()->GetDepthStencilState(), 0);

    DeviceContext->OMSetBlendState(renderer->GetQuad()->GetBlendState(), Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

    // Quad

    UINT stride = sizeof(float) * 5;
    UINT offset = 0;

    DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

    ID3D11Buffer* vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

    DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

    DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

    // Shaders

    DeviceContext->VSSetShader(shader->vertexShader, nullptr, 0);

    DeviceContext->GSSetShader(shader->geometryShader, nullptr, 0);

    DeviceContext->PSSetShader(shader->pixelShader, nullptr, 0);

    // Camera constant buffer: b0

    ID3D11Buffer* cameraBuffer = camera->GetConstantBuffer();

    DeviceContext->VSSetConstantBuffers(0, 1, &cameraBuffer);

    DeviceContext->GSSetConstantBuffers(0, 1, &cameraBuffer);

    DeviceContext->PSSetConstantBuffers(0, 1, &cameraBuffer);

    // Directional light constant buffer: b1

    ID3D11Buffer* lightBuffer = directionalLight->GetUniformBuffer();

    DeviceContext->VSSetConstantBuffers(1, 1, &lightBuffer);

    DeviceContext->GSSetConstantBuffers(1, 1, &lightBuffer);

    DeviceContext->PSSetConstantBuffers(1, 1, &lightBuffer);

    // Normal and linear depth: t1 / s1

    DeviceContext->PSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);

    DeviceContext->PSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);

    // Directional shadow map: t2 / s2

    DeviceContext->PSSetShaderResources(SPECULAR_TEX_BP, 1, &shadowTexture->shaderResourceView);

    DeviceContext->PSSetSamplers(SPECULAR_TEX_BP, 1, &shadowTexture->sampler);

    // Draw full-screen quad

    DeviceContext->Draw(2, 0);

    // Unbind SRVs

    ID3D11ShaderResourceView* nullSRV[16] = {};

    int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

    DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->PSSetShaderResources(0, numViews, nullSRV);

    DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);
}

void GodRays::UpdateRadialBlurConstantBuffer()
{
    if (!radialBlurConstantBuffer)
        return;

    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    if (DeviceContext->Map(radialBlurConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource) != S_OK)
    {
        return;
    }

    RADIAL_BLUR_CBUFFER* buffer = (RADIAL_BLUR_CBUFFER*)mappedResource.pData;

    buffer->lightPosition[0] = 0.5f;
    buffer->lightPosition[1] = 0.5f;

    buffer->exposure = 0.03f;
    buffer->decay = 0.95f;
    buffer->density = 0.8f;
    buffer->weight = 0.4f;
    buffer->numSamples = 64;
    buffer->padding = 0.0f;

    DeviceContext->Unmap(radialBlurConstantBuffer, 0);
}

// void GodRays::UpdateRadialBlurConstantBuffer()
// {
//     if (!radialBlurConstantBuffer || !renderer)
//         return;

//     Scene* scene = renderer->GetScene();

//     if (!scene)
//         return;

//     Camera* camera = scene->GetCamera();
//     DirectionalLight* directionalLight = scene->GetDirectionalLight();

//     if (!camera || !directionalLight)
//         return;

//     // Directional light direction
//     Vector3D lightDirection =
//         *directionalLight->GetLightDirection();

//     // Position a point along the apparent light-source direction
//     Vector3D lightWorldPosition =
//         camera->GetPosition() -
//         lightDirection * camera->GetFarClipDistance();

//     // Project world position into camera NDC
//     Vector3D lightNDC =
//         camera->GetViewProjectionMatrix() * lightWorldPosition;

//     // Convert NDC to screen UV
//     float lightX = lightNDC.x * 0.5f + 0.5f;
//     float lightY = 0.5f - lightNDC.y * 0.5f;

//     D3D11_MAPPED_SUBRESOURCE mappedResource = {};

//     if (DeviceContext->Map(
//         radialBlurConstantBuffer,
//         0,
//         D3D11_MAP_WRITE_DISCARD,
//         0,
//         &mappedResource) != S_OK)
//     {
//         return;
//     }

//     RADIAL_BLUR_CBUFFER* buffer =
//         (RADIAL_BLUR_CBUFFER*)mappedResource.pData;

//     buffer->lightPosition[0] = lightX;
//     buffer->lightPosition[1] = lightY;

//     buffer->exposure = 0.05f;
//     buffer->decay = 0.95f;
//     buffer->density = 0.8f;
//     buffer->weight = 0.4f;
//     buffer->numSamples = 64;
//     buffer->padding = 0.0f;

//     DeviceContext->Unmap(radialBlurConstantBuffer, 0);
// }

void GodRays::RenderRadialBlur()
{
    // if (!renderer ||
    //     !occlusionRenderTarget ||
    //     !radialBlurRenderTarget)
    //     return;

    Texture* occlusionTexture = &occlusionRenderTarget->frameBufferTextures[0];

    // if (!occlusionTexture->shaderResourceView || !occlusionTexture->sampler)
    //     return;

    ShaderManager* shaderManager = renderer->GetShaderManager();

    if (!shaderManager)
        return;

    ShaderProgram* shader = shaderManager->Get(GOD_RAYS_RADIAL_BLUR_SHADER);

    // if (!shader)
    //     return;

    // Render target

    DeviceContext->RSSetViewports(1, &radialBlurRenderTarget->viewport);

    DeviceContext->OMSetRenderTargets(1, radialBlurRenderTarget->renderTargetViews, nullptr);

    DeviceContext->ClearRenderTargetView(radialBlurRenderTarget->renderTargetViews[0], Color(0.0f, 0.0f, 0.0f, 1.0f));

    // States

    DeviceContext->RSSetState(renderer->GetQuad()->GetRasterizerState());

    DeviceContext->OMSetDepthStencilState(renderer->GetQuad()->GetDepthStencilState(), 0);

    DeviceContext->OMSetBlendState(renderer->GetQuad()->GetBlendState(), Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

    // Quad

    UINT stride = sizeof(float) * 5;

    UINT offset = 0;

    DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

    ID3D11Buffer* vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

    DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

    DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);


    // Shaders

    DeviceContext->VSSetShader(shader->vertexShader, nullptr, 0);

    DeviceContext->GSSetShader(shader->geometryShader, nullptr, 0);

    DeviceContext->PSSetShader(shader->pixelShader, nullptr, 0);


    // Camera buffer required by dirLight.gsh

    Scene* scene = renderer->GetScene();

    if (!scene || !scene->GetCamera())
        return;

    ID3D11Buffer* cameraBuffer = scene->GetCamera()->GetConstantBuffer();

    DeviceContext->GSSetConstantBuffers(0, 1, &cameraBuffer);

    UpdateRadialBlurConstantBuffer();

    DeviceContext->PSSetConstantBuffers(0, 1, &radialBlurConstantBuffer);

    // Occlusion texture: t0 / s0

    DeviceContext->PSSetShaderResources(0, 1, &occlusionTexture->shaderResourceView);

    DeviceContext->PSSetSamplers(0, 1, &occlusionTexture->sampler);

    // Draw fullscreen quad

    DeviceContext->Draw(2, 0);

    // Unbind SRV

    ID3D11ShaderResourceView* nullSRV[1] = {};

    DeviceContext->PSSetShaderResources(0, 1, nullSRV);
}

Texture* GodRays::GetOcclusionTexture()
{
    return &occlusionRenderTarget->frameBufferTextures[0];
}

// Texture* GodRays::GetGodRaysTexture()
// {
//     if (!occlusionRenderTarget)
//         return nullptr;

//     if (!occlusionRenderTarget->frameBufferTextures)
//         return nullptr;

//     if (occlusionRenderTarget->numColorBuffers < 1)
//         return nullptr;

//     return &occlusionRenderTarget->frameBufferTextures[0];
// }


Texture* GodRays::GetGodRaysTexture()
{
    if (!radialBlurRenderTarget)
        return nullptr;

    if (!radialBlurRenderTarget->frameBufferTextures)
        return nullptr;

    if (radialBlurRenderTarget->numColorBuffers < 1)
        return nullptr;

    return &radialBlurRenderTarget->frameBufferTextures[0];
}


void GodRays::Deallocate()
{
    if (!occlusionRenderTarget)
        return;

    // Sampler


    if (occlusionRenderTarget->frameBufferTextures[0].sampler)
    {
        occlusionRenderTarget->frameBufferTextures[0].sampler->Release();

        occlusionRenderTarget->frameBufferTextures[0].sampler = nullptr;
    }

    // Color texture

    if (occlusionRenderTarget->frameBufferTextures)
    {
        for (int i = 0; i < occlusionRenderTarget->numColorBuffers; i++)
        {
            if (occlusionRenderTarget->frameBufferTextures[i].shaderResourceView)
            {
                occlusionRenderTarget->frameBufferTextures[i].shaderResourceView->Release();
                occlusionRenderTarget->frameBufferTextures[i].shaderResourceView = nullptr;
            }

            if (occlusionRenderTarget->frameBufferTextures[i].texture)
            {
                occlusionRenderTarget->frameBufferTextures[i].texture->Release();
                occlusionRenderTarget->frameBufferTextures[i].texture = nullptr;
            }
        }

        delete[] occlusionRenderTarget->frameBufferTextures;
        occlusionRenderTarget->frameBufferTextures = nullptr;
    }

    // Render target view

    if (occlusionRenderTarget->renderTargetViews)
    {
        for (int i = 0; i < occlusionRenderTarget->numColorBuffers; i++)
        {
            if (occlusionRenderTarget->renderTargetViews[i])
            {
                occlusionRenderTarget->renderTargetViews[i]->Release();
                occlusionRenderTarget->renderTargetViews[i] = nullptr;
            }
        }

        delete[] occlusionRenderTarget->renderTargetViews;
        occlusionRenderTarget->renderTargetViews = nullptr;
    }



    delete occlusionRenderTarget;
    occlusionRenderTarget = nullptr;
}

void GodRays::DeallocateRenderTarget(RenderTarget*& renderTarget)
{
    if (!renderTarget)
        return;

    // Release color textures

    if (renderTarget->frameBufferTextures)
    {
        for (int i = 0; i < renderTarget->numColorBuffers; i++)
        {
            Texture& texture = renderTarget->frameBufferTextures[i];

            if (texture.sampler)
            {
                texture.sampler->Release();
                texture.sampler = nullptr;
            }

            if (texture.shaderResourceView)
            {
                texture.shaderResourceView->Release();
                texture.shaderResourceView = nullptr;
            }

            if (texture.texture)
            {
                texture.texture->Release();
                texture.texture = nullptr;
            }
        }

        delete[] renderTarget->frameBufferTextures;
        renderTarget->frameBufferTextures = nullptr;
    }

    // Release render target views

    if (renderTarget->renderTargetViews)
    {
        for (int i = 0; i < renderTarget->numColorBuffers; i++)
        {
            if (renderTarget->renderTargetViews[i])
            {
                renderTarget->renderTargetViews[i]->Release();
                renderTarget->renderTargetViews[i] = nullptr;
            }
        }

        delete[] renderTarget->renderTargetViews;
        renderTarget->renderTargetViews = nullptr;
    }

    delete renderTarget;
    renderTarget = nullptr;
}