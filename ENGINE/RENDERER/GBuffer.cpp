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

#include "GBuffer.h"
#include "Structinfo.h"
#include "ShaderManager.h"
#include "LoadShader.h"
#include "stdafx.h"
#include "Renderer.h"


bool GBuffer::CreateRenderTarget(int width, int height, int depth, texFormats format, bool depthStencil, int numColorBuffers, DX11_SAMPLER *sampler, bool useUAV)
{
	// code

	DX11_SAMPLER *linearSampler = nullptr;


	// sampler

	linearSampler = new DX11_SAMPLER();
	if (!linearSampler)
	{
		return false;
	}

	SAMPLER_DESC desc = sampler ? sampler->desc : SAMPLER_DESC{};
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

	renderTarget = new RenderTarget;

	if (!renderTarget)
	{
		if (linearSampler)
		{
			if (linearSampler->sampler)
				linearSampler->sampler->Release();
			delete linearSampler;
		}

		return false;
	}

	renderTarget->width = width;
	renderTarget->height = height;
	renderTarget->depth = depth;
	renderTarget->depthStencil = depthStencil;
	renderTarget->numColorBuffers = numColorBuffers;

	renderTarget->viewport.TopLeftX = 0.0f;
	renderTarget->viewport.TopLeftY = 0.0f;
	renderTarget->viewport.Width = (float)width;
	renderTarget->viewport.Height = (float)height;
	renderTarget->viewport.MinDepth = 0.0f;
	renderTarget->viewport.MaxDepth = 1.0f;

	// color buffer

	if (numColorBuffers > 0)
	{
		renderTarget->clearMask = COLOR_CLEAR_BIT;

		// buffer texture

		renderTarget->frameBufferTextures = new Texture[numColorBuffers];
		if (!renderTarget->frameBufferTextures)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}

			if (renderTarget)
				delete renderTarget;

			return false;
		}

		// render target view

		renderTarget->renderTargetViews = new ID3D11RenderTargetView *[numColorBuffers];
		if (!renderTarget->renderTargetViews)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}

			if (renderTarget)
			{
				if (renderTarget->renderTargetViews)
					delete[] renderTarget->renderTargetViews;

				delete renderTarget;
			}

			return false;
		}

		for (int i = 0; i < numColorBuffers; i++)
		{

			// framebuffer texture

			D3D11_TEXTURE2D_DESC textureDesc;
			ZeroMemory(&textureDesc, sizeof(textureDesc));
			textureDesc.Width = width;
			textureDesc.Height = height;
			textureDesc.ArraySize = 1;
			textureDesc.MipLevels = 1;
			textureDesc.Format = (DXGI_FORMAT)format;
			textureDesc.SampleDesc.Count = 1;
			textureDesc.SampleDesc.Quality = 0;
			textureDesc.Usage = D3D11_USAGE_DEFAULT;
			textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
			textureDesc.CPUAccessFlags = 0;
			textureDesc.MiscFlags = 0;

			ID3D11Texture2D *tex2D = nullptr;
			if (Device->CreateTexture2D(&textureDesc, nullptr, &tex2D) != S_OK)
			{
				if (linearSampler)
				{
					if (linearSampler->sampler)
						linearSampler->sampler->Release();
					delete linearSampler;
				}

				if (renderTarget)
				{
					if (renderTarget->renderTargetViews)
						delete[] renderTarget->renderTargetViews;

					delete renderTarget;
				}

				return false;
			}

			renderTarget->frameBufferTextures[i].texture = tex2D;
			renderTarget->frameBufferTextures[i].sampler = linearSampler->sampler;

			// shader resource view

			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
			srvDesc.Format = textureDesc.Format;
			srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			srvDesc.Texture2D.MostDetailedMip = 0;
			if (Device->CreateShaderResourceView(renderTarget->frameBufferTextures[i].texture, &srvDesc, &renderTarget->frameBufferTextures[i].shaderResourceView) != S_OK)
			{
				if (linearSampler)
				{
					if (linearSampler->sampler)
						linearSampler->sampler->Release();
					delete linearSampler;
				}
				if (renderTarget)
				{
					if (renderTarget->renderTargetViews)
						delete[] renderTarget->renderTargetViews;

					delete renderTarget;
				}
				if (renderTarget->frameBufferTextures[i].texture)
					delete renderTarget->frameBufferTextures[i].texture;


				return false;
			}

			// render target view

			if (Device->CreateRenderTargetView(renderTarget->frameBufferTextures[i].texture, nullptr, &renderTarget->renderTargetViews[i]) != S_OK)
			{
				if (linearSampler)
				{
					if (linearSampler->sampler)
						linearSampler->sampler->Release();
					delete linearSampler;
				}
				if (renderTarget)
				{
					if (renderTarget->renderTargetViews)
						delete[] renderTarget->renderTargetViews;

					delete renderTarget;
				}
				if (renderTarget->frameBufferTextures[i].texture)
				{
					renderTarget->frameBufferTextures->texture->Release();
					delete renderTarget->frameBufferTextures[i].texture;
				}


				return false;
			}
		}
	}

	if (depthStencil)
	{
		// depth stencil texture

		renderTarget->clearMask |= DEPTH_CLEAR_BIT | STENCIL_CLEAR_BIT;
		renderTarget->depthStencilTexture = new Texture();
		if (!renderTarget->depthStencilTexture)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}
			if (renderTarget)
			{
				if (renderTarget->renderTargetViews)
					delete[] renderTarget->renderTargetViews;

				delete renderTarget;
			}
			for (int i = 0; i < numColorBuffers; i++)
			{
				if (renderTarget->frameBufferTextures[i].texture)
				{
					renderTarget->frameBufferTextures->texture->Release();
					delete renderTarget->frameBufferTextures[i].texture;
				}
			}
			if (renderTarget->depthStencilTexture)
				delete renderTarget->depthStencilTexture;

			return false;
		}

		D3D11_TEXTURE2D_DESC textureDesc;
		ZeroMemory(&textureDesc, sizeof(textureDesc));
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.ArraySize = depth;
		textureDesc.MipLevels = 1;
		textureDesc.Format = (DXGI_FORMAT)TEX_FORMAT_DEPTH24;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Usage = D3D11_USAGE_DEFAULT;
		textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
		textureDesc.CPUAccessFlags = 0;
		textureDesc.MiscFlags = 0;

		ID3D11Texture2D *dsTex2D = nullptr;
		if (Device->CreateTexture2D(&textureDesc, nullptr, &dsTex2D) != S_OK)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}
			if (renderTarget)
			{
				if (renderTarget->renderTargetViews)
					delete[] renderTarget->renderTargetViews;

				delete renderTarget;
			}
			for (int i = 0; i < numColorBuffers; i++)
			{
				if (renderTarget->frameBufferTextures[i].texture)
				{
					renderTarget->frameBufferTextures->texture->Release();
					delete renderTarget->frameBufferTextures[i].texture;
				}
			}
			if (dsTex2D)
				delete dsTex2D;

			if (renderTarget->depthStencilTexture)
			{
				if (renderTarget->depthStencilTexture->texture)
					renderTarget->depthStencilTexture->texture->Release();
				delete renderTarget->depthStencilTexture;
			}

			return false;
		}
		renderTarget->depthStencilTexture->texture = dsTex2D;
		renderTarget->depthStencilTexture->sampler = linearSampler->sampler;

		linearSampler = nullptr;

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		srvDesc.Texture2D.MostDetailedMip = 0;
		if (Device->CreateShaderResourceView(renderTarget->depthStencilTexture->texture, &srvDesc, &renderTarget->depthStencilTexture->shaderResourceView) != S_OK)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}
			if (renderTarget)
			{
				if (renderTarget->renderTargetViews)
					delete[] renderTarget->renderTargetViews;

				delete renderTarget;
			}
			for (int i = 0; i < numColorBuffers; i++)
			{
				if (renderTarget->frameBufferTextures[i].texture)
				{
					renderTarget->frameBufferTextures->texture->Release();
					delete renderTarget->frameBufferTextures[i].texture;
				}
			}
			if (dsTex2D)
				delete dsTex2D;

			if (renderTarget->depthStencilTexture)
			{
				if (renderTarget->depthStencilTexture->shaderResourceView)
					renderTarget->depthStencilTexture->shaderResourceView->Release();
				if (renderTarget->depthStencilTexture->texture)
					renderTarget->depthStencilTexture->texture->Release();
				delete renderTarget->depthStencilTexture;
			}

			return false;
		}

		D3D11_DEPTH_STENCIL_VIEW_DESC descDSV;
		ZeroMemory(&descDSV, sizeof(descDSV));
		descDSV.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		descDSV.Texture2D.MipSlice = 0;
		if (Device->CreateDepthStencilView(renderTarget->depthStencilTexture->texture, &descDSV, &renderTarget->depthStencilView) != S_OK)
		{
			if (linearSampler)
			{
				if (linearSampler->sampler)
					linearSampler->sampler->Release();
				delete linearSampler;
			}
			if (renderTarget)
			{
				if (renderTarget->renderTargetViews)
					delete[] renderTarget->renderTargetViews;

				delete renderTarget;
			}
			for (int i = 0; i < numColorBuffers; i++)
			{
				if (renderTarget->frameBufferTextures[i].texture)
				{
					renderTarget->frameBufferTextures->texture->Release();
					delete renderTarget->frameBufferTextures[i].texture;
				}
			}
			if (dsTex2D)
				delete dsTex2D;

			if (renderTarget->depthStencilTexture)
			{
				if (renderTarget->depthStencilTexture->shaderResourceView)
					renderTarget->depthStencilTexture->shaderResourceView->Release();
				if (renderTarget->depthStencilTexture->texture)
					renderTarget->depthStencilTexture->texture->Release();
				delete renderTarget->depthStencilTexture;
			}

			if (renderTarget->depthStencilView)
				renderTarget->depthStencilView->Release();

			return false;
		}
	}

	return renderTarget;
}

bool GBuffer::PreparePipeline(int width, int height, int depth, texFormats format, bool depthStencil, int numColorBuffers)
{
	// code

	// GBUFFER_RT
	// 1. frameBufferTextures[0]:
	//    accumulation buffer
	// 2. frameBufferTextures[1]:
	//    RGB-channel: albedo, Alpha-channel: specular intensity
	// 3. frameBufferTextures[2]:
	//    RGB-channel: normal, Alpha-channel: depth

	if (!CreateRenderTarget(SCREEN_WIDTH, SCREEN_HEIGHT, 1, TEX_FORMAT_RGBA16F, true, 3, nullptr, false))
	{
		return false;
	}
		
	return true;
}

bool GBuffer::UpdateRenderTarget(int width, int height)
{
	if (!renderTarget)
		return nullptr;

	int depth 		    = renderTarget->depth;
	bool depthStencil   = renderTarget->depthStencil;
	int numColorBuffers = renderTarget->numColorBuffers;

	// color buffer

	if (renderTarget->frameBufferTextures)
	{
		for (int i = 0; i < numColorBuffers; i++)
		{
			if (renderTarget->frameBufferTextures[i].shaderResourceView)
			{
				renderTarget->frameBufferTextures[i].shaderResourceView->Release();
				renderTarget->frameBufferTextures[i].shaderResourceView = nullptr;
			}

			if (renderTarget->frameBufferTextures[i].texture)
			{
				renderTarget->frameBufferTextures[i].texture->Release();
				renderTarget->frameBufferTextures[i].texture = nullptr;
			}
		}

		delete[] renderTarget->frameBufferTextures;
		renderTarget->frameBufferTextures = nullptr;
	}

	// render targetviews

	if (renderTarget->renderTargetViews)
	{
		for (int i = 0; i < numColorBuffers; i++)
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

	// depth

	// depth texture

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

	// depth stencil view

	if (renderTarget->depthStencilView)
	{
		renderTarget->depthStencilView->Release();
		renderTarget->depthStencilView = nullptr;
	}

	if (renderTarget)
	{
		delete renderTarget;

		renderTarget = nullptr;
	}

	if (!CreateRenderTarget(width, height, 1, TEX_FORMAT_RGBA16F, true, 3, nullptr, false))
	{
		return false;
	}


	return true;
}

void GBuffer::RenderSceneObjects(Scene* scene)
{
    if (!scene || !DeviceContext)
        return;

    for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
    {
        SceneObject* object = scene->GetObject(i);

        if (!object)
            continue;

        Mesh* sceneMesh = object->GetMesh();

        if (!sceneMesh)
            continue;

        if (!sceneMesh->GetInputLayout() || !sceneMesh->GetVertexBuffer() || !sceneMesh->GetIndexBuffer())
            continue;


		// Physics

		Physics* physics = scene->GetPhysics();

		if (physics)
		{
			btRigidBody* body = physics->GetRigidBody(i);

			if (body)
			{
				if (physics->UpdatePhysicsConstantBuffer(body))
				{
					ID3D11Buffer* physicsBuffer = physics->GetPhysicsConstantBuffer();

					DeviceContext->VSSetConstantBuffers(3, 1, &physicsBuffer);
				}
			}
		}	


        // States

        DeviceContext->RSSetState(sceneMesh->GetRasterizerState());

        DeviceContext->OMSetDepthStencilState(sceneMesh->GetDepthStencilState(), 0);

        float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

        DeviceContext->OMSetBlendState(sceneMesh->GetBlendState(), blendFactor, 0xFFFFFFFF);


        // Input layout

        DeviceContext->IASetInputLayout(sceneMesh->GetInputLayout());

        UINT stride = sizeof(float) * 3;
        UINT offset = 0;

        ID3D11Buffer* vertexBuffer = sceneMesh->GetVertexBuffer();

        DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

        if (sceneMesh->GetTexcoordBuffer())
        {
            stride = sizeof(float) * 2;

            ID3D11Buffer* texcoordBuffer = sceneMesh->GetTexcoordBuffer();

            DeviceContext->IASetVertexBuffers(1, 1, &texcoordBuffer, &stride, &offset);
        }

        if (sceneMesh->GetNormalBuffer())
        {
            stride = sizeof(float) * 3;

            ID3D11Buffer* normalBuffer = sceneMesh->GetNormalBuffer();

            DeviceContext->IASetVertexBuffers(2, 1, &normalBuffer, &stride, &offset);
        }

        if (sceneMesh->GetTangentBuffer())
        {
            stride = sizeof(float) * 4;

            ID3D11Buffer* tangentBuffer = sceneMesh->GetTangentBuffer();

            DeviceContext->IASetVertexBuffers(3, 1, &tangentBuffer, &stride, &offset);
        }

        DeviceContext->IASetIndexBuffer(sceneMesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);

        DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // Mesh data
		
        const std::vector<Group>& groups	 	= sceneMesh->GetGroups();

        const std::vector<Materials>& materials = sceneMesh->GetMaterials();

        const std::vector<Texture*>& textures 	= sceneMesh->GetTextures();


        if (materials.empty())
            continue;

        for (unsigned int g = 0; g < groups.size(); g++)
        {
            const Group& currentGroup = groups.at(g);

            for (unsigned int j = 0; j < currentGroup.subGroup.size(); j++)
            {
                const auto& subGroup = currentGroup.subGroup.at(j);

                const Materials& currentMaterial = (subGroup.materialIndex < materials.size()) ? materials.at(subGroup.materialIndex) : materials.at(0);

                // Color texture

                if (currentMaterial.has_map_Kd && currentMaterial.index_map_Kd < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_Kd);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }


                // Normal texture

                if (currentMaterial.has_map_bump && currentMaterial.index_map_bump < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_bump);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(NORMAL_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(NORMAL_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(NORMAL_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(NORMAL_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }

                // Specular texture

                if (currentMaterial.has_map_Ks && currentMaterial.index_map_Ks < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_Ks);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(SPECULAR_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(SPECULAR_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(SPECULAR_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(SPECULAR_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }

                UINT indexCount = (UINT)subGroup.triangles.size() * 3;

                UINT startIndexLocation = subGroup.stride * 3;

                DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
            }
        }

		// unbind

		ID3D11ShaderResourceView *nullSRV[16] = {};

		int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;


		DeviceContext->VSSetShaderResources(0, numViews, nullSRV);

		DeviceContext->GSSetShaderResources(0, numViews, nullSRV);

		DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
    }
}

void GBuffer::RenderToGBuffer(void)
{
	// code

	if (!renderer)
	{
		return;
	}

	// render target
	if (renderTarget == nullptr)
	{
		std::cout << "Its nullptr" << std::endl;
	}

	if (renderTarget != nullptr)
	{

		DeviceContext->RSSetViewports(1, &renderTarget->viewport);

		if (renderTarget->numColorBuffers <= 1 || !renderTarget->renderTargetViews[1])
		{
			std::cout << "Error: Cannot bind RTV at index 1!" << std::endl;

			return;
		}

		DeviceContext->OMSetRenderTargets(2, &renderTarget->renderTargetViews[1], renderTarget->depthStencilView);

		for (int j = 0; j < renderTarget->numColorBuffers; j++)
		{
			if (!renderTarget->renderTargetViews[j])
			{
				std::cout << "RTV " << j << " is null" << std::endl;

				continue; // or return false
			}

			DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[j], Color(0.0f,0.0f,0.0f,0.0f) );
		}

		DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, 1.0f, 0);


		// shader

		ShaderManager* shaderManager = renderer->GetShaderManager();

		if (!shaderManager)
		{
			return;
		}

		ShaderProgram *gbufferShader = shaderManager->Get(GBUFFER_SHADER);


		DeviceContext->VSSetShader(gbufferShader->vertexShader, nullptr, 0);

		DeviceContext->GSSetShader(0, nullptr, 0); // without this output is not as expected. Need to ss

		DeviceContext->PSSetShader(gbufferShader->pixelShader, nullptr, 0);


		// set shader params

		Scene *scene = renderer->GetScene();

		if (!scene)
		{
			return;
		}
		
		Camera *camera = scene->GetCamera();

		ID3D11Buffer *buffer = camera->GetConstantBuffer();
		
		DeviceContext->VSSetConstantBuffers(0, 1, &buffer);

		DeviceContext->GSSetConstantBuffers(0, 1, &buffer);

		DeviceContext->PSSetConstantBuffers(0, 1, &buffer);


		RenderSceneObjects(scene);
	}
}

D3D11_VIEWPORT *GBuffer::GetViewport()
{
    return &viewport;
}

RenderTarget *GBuffer::GetRenderTarget()
{
    return renderTarget;
}


int GBuffer::GetNumColorBuffers() const
{
    return numColorBuffers;
}


void GBuffer::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}


void GBuffer::Deallocate()
{

    if (renderTarget)
    {
        ID3D11SamplerState *sampler = nullptr;

        if (renderTarget->depthStencilTexture)
        {
            sampler = renderTarget->depthStencilTexture->sampler;
        }
        else if (renderTarget->frameBufferTextures && renderTarget->numColorBuffers > 0)
        {
            sampler = renderTarget->frameBufferTextures[0].sampler;
        }

        if (renderTarget->frameBufferTextures)
        {
            for (int i = 0; i < renderTarget->numColorBuffers; i++)
            {
                if (renderTarget->frameBufferTextures[i].shaderResourceView)
                {
                    renderTarget->frameBufferTextures[i].shaderResourceView->Release();
                    renderTarget->frameBufferTextures[i].shaderResourceView = nullptr;
                }

                if (renderTarget->frameBufferTextures[i].texture)
                {
                    renderTarget->frameBufferTextures[i].texture->Release();
                    renderTarget->frameBufferTextures[i].texture = nullptr;
                }
            }

            delete[] renderTarget->frameBufferTextures;
            renderTarget->frameBufferTextures = nullptr;
        }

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

        // Depth texture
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

        if (renderTarget->depthStencilView)
        {
            renderTarget->depthStencilView->Release();
            renderTarget->depthStencilView = nullptr;
        }

        if (sampler)
        {
           	sampler->Release();

			sampler = nullptr;
        }

        delete renderTarget;
        renderTarget = nullptr;
    }

    numColorBuffers = 0;
}