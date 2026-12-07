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

#include "PointLightShadowmap.h"
#include "ShaderManager.h"
#include "Structinfo.h"
#include "stdafx.h"
#include "Renderer.h"



void PointLightShadowmap::UpdatePointLightShadowMapBuffer(int face)
{
    // code

    D3D11_MAPPED_SUBRESOURCE MappedResource;

    if (DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &MappedResource) != S_OK)
    {
        std::cout << "Failed to map point light buffer" << std::endl;
        
        return;
    }

    POINT_LIGHT_SHADOW_MAP_CBUFFER *pointLightShadowMapConstantBuffer = (POINT_LIGHT_SHADOW_MAP_CBUFFER *)MappedResource.pData;

    pointLightShadowMapConstantBuffer->shadowMapViewProjMatrix_PointLightShadowMap = XMMatrixTranspose(shadowMapViewMatrix_PointLight[face] * shadowMapProjMatrix_PointLight);

    DeviceContext->Unmap(constantBuffer, 0);
}

void PointLightShadowmap::UpdatePointFaceIndexBuffer(int face)
{
    // code

    D3D11_MAPPED_SUBRESOURCE MappedResource;

    if (DeviceContext->Map(faceIndexConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &MappedResource) != S_OK)
    {
        std::cout << "Failed to map point light face index buffer" << std::endl;
        return;
    }

    FACE_INDEX_CBUFFER *constantBuffer = (FACE_INDEX_CBUFFER *)MappedResource.pData;

    constantBuffer->faceIndex = face;

    DeviceContext->Unmap(faceIndexConstantBuffer, 0);
}

void PointLightShadowmap::PrepareShadowMapBuffers(void)
{

    // Light constant buffer

    D3D11_BUFFER_DESC bDesc;
    memset(&bDesc, 0, sizeof(D3D11_BUFFER_DESC));
    bDesc.ByteWidth = sizeof(POINT_LIGHT_SHADOW_MAP_CBUFFER);
    bDesc.Usage = D3D11_USAGE_DYNAMIC;
    bDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    bDesc.MiscFlags = 0;
    bDesc.StructureByteStride = 0;

    if (Device->CreateBuffer(&bDesc, nullptr, &constantBuffer) != S_OK)
    {
        std::cout << "Failed to create point light shadow map constant buffer" << std::endl;
        return;
    }

    for (int i = 0; i < 6; i++)
        UpdatePointLightShadowMapBuffer(i);

    // Face index buffer

    memset(&bDesc, 0, sizeof(D3D11_BUFFER_DESC));
    bDesc.ByteWidth = sizeof(FACE_INDEX_CBUFFER);
    bDesc.Usage = D3D11_USAGE_DYNAMIC;
    bDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    bDesc.MiscFlags = 0;
    bDesc.StructureByteStride = 0;

    if (Device->CreateBuffer(&bDesc, nullptr, &faceIndexConstantBuffer) != S_OK)
    {
        std::cout << "Failed to create point light shadow map constant buffer" << std::endl;
        return;
    }

    for (int i = 0; i < 6; i++)
        UpdatePointFaceIndexBuffer(i);
}

void PointLightShadowmap::PrepareMatrices()
{
    if (!renderer)
        return;

    Scene *scene = renderer->GetScene();

    if (!scene)
        return;

    PointLight *pointLight = scene->GetPointLight();

    shadowMapProjMatrix_PointLight = XMMatrixPerspectiveFovLH(XM_PIDIV2, 1.0f, 0.1f, pointLight->GetLightRadius());

    XMFLOAT3 temp(pointLight->GetLightPosition()->x, pointLight->GetLightPosition()->y, pointLight->GetLightPosition()->z);

    XMVECTOR pos = XMLoadFloat3(&temp);

    // shadowMapViewMatrix_PointLight[0] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 1,  0,  0,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[1] = XMMatrixLookAtLH(pos, pos + XMVectorSet(-1,  0,  0,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[2] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  1,  0,  0 ), XMVectorSet( 0,  0, -1,  0 ));
    // shadowMapViewMatrix_PointLight[3] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0, -1,  0,  0 ), XMVectorSet( 0,  0,  1,  0 ));
    // shadowMapViewMatrix_PointLight[4] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  0,  1,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[5] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  0, -1,  0 ), XMVectorSet( 0,  1,  0,  0 ));

    shadowMapViewMatrix_PointLight[0] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 1,  0,  0,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[1] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet(-1,  0,  0,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[2] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  1,  0,  0 )),
        XMVectorSet( 0,  0, -1,  0 )
    );

    shadowMapViewMatrix_PointLight[3] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0, -1,  0,  0 )),
        XMVectorSet( 0,  0,  1,  0 )
    );

    shadowMapViewMatrix_PointLight[4] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  0,  1,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[5] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  0, -1,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );
}

void PointLightShadowmap::UpdateShadowMapMatrices()
{
    if (!renderer)
        return;

    Scene *scene = renderer->GetScene();

    if (!scene)
        return;

    PointLight *pointLight = scene->GetPointLight();

    shadowMapProjMatrix_PointLight = XMMatrixPerspectiveFovLH(XM_PIDIV2, 1.0f, 0.1f, pointLight->GetLightRadius());

    XMFLOAT3 temp(pointLight->GetLightPosition()->x, pointLight->GetLightPosition()->y, pointLight->GetLightPosition()->z);

    XMVECTOR pos = XMLoadFloat3(&temp);

    // shadowMapViewMatrix_PointLight[0] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 1,  0,  0,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[1] = XMMatrixLookAtLH(pos, pos + XMVectorSet(-1,  0,  0,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[2] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  1,  0,  0 ), XMVectorSet( 0,  0, -1,  0 ));
    // shadowMapViewMatrix_PointLight[3] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0, -1,  0,  0 ), XMVectorSet( 0,  0,  1,  0 ));
    // shadowMapViewMatrix_PointLight[4] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  0,  1,  0 ), XMVectorSet( 0,  1,  0,  0 ));
    // shadowMapViewMatrix_PointLight[5] = XMMatrixLookAtLH(pos, pos + XMVectorSet( 0,  0, -1,  0 ), XMVectorSet( 0,  1,  0,  0 ));

    shadowMapViewMatrix_PointLight[0] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 1,  0,  0,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[1] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet(-1,  0,  0,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[2] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  1,  0,  0 )),
        XMVectorSet( 0,  0, -1,  0 )
    );

    shadowMapViewMatrix_PointLight[3] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0, -1,  0,  0 )),
        XMVectorSet( 0,  0,  1,  0 )
    );

    shadowMapViewMatrix_PointLight[4] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  0,  1,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    shadowMapViewMatrix_PointLight[5] = XMMatrixLookAtLH(
        pos,
        XMVectorAdd(pos, XMVectorSet( 0,  0, -1,  0 )),
        XMVectorSet( 0,  1,  0,  0 )
    );

    for (int i = 0; i < 6; i++)
        UpdatePointLightShadowMapBuffer(i);
}

void PointLightShadowmap::PreparePointLightShadowMapRenderTarget(void)
{
    // code

    // cube map texture

    D3D11_TEXTURE2D_DESC textureDesc;
    memset(&textureDesc, 0, sizeof(D3D11_TEXTURE2D_DESC));
    textureDesc.Width = POINT_LIGHT_SHADOW_MAP_RES;
    textureDesc.Height = POINT_LIGHT_SHADOW_MAP_RES;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 6;                     // ONE point light
    textureDesc.Format = DXGI_FORMAT_R32_TYPELESS; // DXGI_FORMAT_R16_TYPELESS;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    textureDesc.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;
    textureDesc.SampleDesc.Quality = 0;

    ID3D11Texture2D *shadowMapTexture = nullptr;

    if (Device->CreateTexture2D(&textureDesc, nullptr, &shadowMapTexture) != S_OK)
    {
        std::cout << "Failed to create shadow map cube texture" << std::endl;
        return;
    }

    // depth stencil view

    for (UINT i = 0; i < 6; ++i)
    {
        D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc;
        memset(&dsvDesc, 0, sizeof(D3D11_DEPTH_STENCIL_VIEW_DESC));
        dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
        dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.FirstArraySlice = i;
        dsvDesc.Texture2DArray.ArraySize = 1;

        if (Device->CreateDepthStencilView(shadowMapTexture, &dsvDesc, &pointLightShadowMap_DepthStencilView[i]) != S_OK)
        {
            std::cout << "Failed to create shadow map depth stencil view" << std::endl;
            return;
        }
    }

    // shader resource view

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
    memset(&srvDesc, 0, sizeof(D3D11_SHADER_RESOURCE_VIEW_DESC));
    srvDesc.Format = DXGI_FORMAT_R32_FLOAT;                  // DXGI_FORMAT_R16_UNORM;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE; // D3D11_SRV_DIMENSION_TEXTURECUBEARRAY;
    srvDesc.TextureCube.MipLevels = 1;

    if (Device->CreateShaderResourceView(shadowMapTexture, &srvDesc, &shaderResourceView) != S_OK)
    {
        std::cout << "Failed to create shadow map shader resource view" << std::endl;
        return;
    }

    // view port
    memset(&viewport, 0, sizeof(D3D11_VIEWPORT));
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = (float)POINT_LIGHT_SHADOW_MAP_RES;
    viewport.Height = (float)POINT_LIGHT_SHADOW_MAP_RES;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
}

void PointLightShadowmap::PrepareStates(void)
{
    // states

    D3D11_RASTERIZER_DESC rsDesc;
    memset(&rsDesc, 0, sizeof(D3D11_RASTERIZER_DESC));
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_NONE; // IMPORTANT
    rsDesc.FrontCounterClockwise = FALSE;
    rsDesc.DepthClipEnable = TRUE;
    rsDesc.DepthBias = 1000; // tweak
    rsDesc.DepthBiasClamp = 0.0f;
    rsDesc.SlopeScaledDepthBias = 1.0f; // tweak
    rsDesc.ScissorEnable = FALSE;
    rsDesc.MultisampleEnable = FALSE;
    rsDesc.AntialiasedLineEnable = FALSE;

    if (Device->CreateRasterizerState(&rsDesc, &rasterizerState) != S_OK)
    {
        std::cout << "Failed to create rasterizer state" << std::endl;
        return;
    }

    D3D11_DEPTH_STENCIL_DESC dsDesc;
    memset(&dsDesc, 0, sizeof(D3D11_DEPTH_STENCIL_DESC));
    dsDesc.DepthEnable = TRUE;                          // Enable depth testing
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; // Write all depth
    dsDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;     // Pass if incoming depth <= existing
    dsDesc.StencilEnable = FALSE;                       // No stencil for point light shadows
    dsDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    dsDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;
    dsDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    dsDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    dsDesc.BackFace = dsDesc.FrontFace; // Same for back faces

    if (Device->CreateDepthStencilState(&dsDesc, &depthStencilState) != S_OK)
    {
        std::cout << "Failed to create depth stencil state" << std::endl;
        return;
    }

    D3D11_BLEND_DESC blendDesc;
    memset(&blendDesc, 0, sizeof(D3D11_BLEND_DESC));
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = FALSE;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = 0;

    if (Device->CreateBlendState(&blendDesc, &blendState) != S_OK)
    {
        throw std::runtime_error("Failed to create blend state");
    }

    D3D11_SAMPLER_DESC sampDesc;
    memset(&sampDesc, 0, sizeof(D3D11_SAMPLER_DESC));
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.MipLODBias = 0.0f;
    sampDesc.MaxAnisotropy = 1;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    sampDesc.BorderColor[0] = 0.0f;
    sampDesc.BorderColor[1] = 0.0f;
    sampDesc.BorderColor[2] = 0.0f;
    sampDesc.BorderColor[3] = 0.0f;
    sampDesc.MinLOD = 0.0f;
    sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

    if (Device->CreateSamplerState(&sampDesc, &pointClampSampler) != S_OK)
    {
        throw std::runtime_error("Failed to create shadow map test sampler state");
    }

    memset(&sampDesc, 0, sizeof(D3D11_SAMPLER_DESC));
    sampDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;

    if (Device->CreateSamplerState(&sampDesc, &shadowMapSampler) != S_OK)
    {
        throw std::runtime_error("Failed to create shadow map test sampler state");
    }

    memset(&rsDesc, 0, sizeof(D3D11_RASTERIZER_DESC));
    rsDesc.FillMode = D3D11_FILL_SOLID; // standard fill
    rsDesc.CullMode = D3D11_CULL_NONE;  // disable culling, show all
    rsDesc.FrontCounterClockwise = FALSE;
    rsDesc.DepthClipEnable = TRUE; // standard clip space clipping
    rsDesc.ScissorEnable = FALSE;
    rsDesc.MultisampleEnable = FALSE;
    rsDesc.AntialiasedLineEnable = FALSE;

    if (Device->CreateRasterizerState(&rsDesc, &shadowMapVisRasterizerState_PointLight) != S_OK)
    {
        throw std::runtime_error("Failed to create shadow map vis rasterizer state");
    }

    memset(&dsDesc, 0, sizeof(D3D11_DEPTH_STENCIL_DESC));
    dsDesc.DepthEnable = FALSE;                          // no depth test
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO; // don't write depth
    dsDesc.StencilEnable = FALSE;

    if (Device->CreateDepthStencilState(&dsDesc, &shadowMapVisDepthStencilState_PointLight) != S_OK)
    {
        throw std::runtime_error("Failed to create shadow map vis depth stencil state");
    }

    memset(&blendDesc, 0, sizeof(D3D11_BLEND_DESC));
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = FALSE; // no blending
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    if (Device->CreateBlendState(&blendDesc, &shadowMapVisBlendState_PointLight) != S_OK)
    {
        throw std::runtime_error("Failed to create shadow map vis blend state");
    }


}

bool PointLightShadowmap::PreparePipeline()
{

    PrepareMatrices();

    PrepareShadowMapBuffers();

    PreparePointLightShadowMapRenderTarget();

    PrepareStates();

    return true;
}


void PointLightShadowmap::RenderSceneObjects(Scene* scene)
{
    if (!scene)
        return;

    for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
    {
        SceneObject* object = scene->GetObject(i);
        if (!object)
            continue;

        Mesh* mesh = object->GetMesh();
        if (!mesh || !mesh->GetInputLayout() || !mesh->GetVertexBuffer() || !mesh->GetIndexBuffer())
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

        DeviceContext->IASetInputLayout(mesh->GetInputLayout());

        UINT stride = sizeof(float) * 3;
        UINT offset = 0;
        ID3D11Buffer* vertexBuffer = mesh->GetVertexBuffer();
        DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
        DeviceContext->IASetIndexBuffer(mesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);
        DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        const std::vector<Group>& groups = mesh->GetGroups();
        for (const Group& group : groups)
        {
            for (const auto& subGroup : group.subGroup)
            {
                UINT indexCount = (UINT)subGroup.triangles.size() * 3;
                UINT startIndexLocation = subGroup.stride * 3;
                DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
            }
        }
    }
}

void PointLightShadowmap::RenderSceneObjectsWithMaterials(Scene* scene)
{
    if (!scene)
        return;

    for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
    {
        SceneObject* object = scene->GetObject(i);
        if (!object)
            continue;

        Mesh* mesh = object->GetMesh();
        if (!mesh || !mesh->GetInputLayout() || !mesh->GetVertexBuffer() || !mesh->GetIndexBuffer())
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
        
        DeviceContext->RSSetState(mesh->GetRasterizerState());
        DeviceContext->OMSetDepthStencilState(mesh->GetDepthStencilState(), 0);

        float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        DeviceContext->OMSetBlendState(mesh->GetBlendState(), blendFactor, 0xFFFFFFFF);

        DeviceContext->IASetInputLayout(mesh->GetInputLayout());

        UINT stride = sizeof(float) * 3;
        UINT offset = 0;
        ID3D11Buffer* vertexBuffer = mesh->GetVertexBuffer();
        DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

        if (mesh->GetTexcoordBuffer())
        {
            stride = sizeof(float) * 2;
            ID3D11Buffer* buffer = mesh->GetTexcoordBuffer();
            DeviceContext->IASetVertexBuffers(1, 1, &buffer, &stride, &offset);
        }
        if (mesh->GetNormalBuffer())
        {
            stride = sizeof(float) * 3;
            ID3D11Buffer* buffer = mesh->GetNormalBuffer();
            DeviceContext->IASetVertexBuffers(2, 1, &buffer, &stride, &offset);
        }
        if (mesh->GetTangentBuffer())
        {
            stride = sizeof(float) * 4;
            ID3D11Buffer* buffer = mesh->GetTangentBuffer();
            DeviceContext->IASetVertexBuffers(3, 1, &buffer, &stride, &offset);
        }

        DeviceContext->IASetIndexBuffer(mesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);
        DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        const std::vector<Group>& groups = mesh->GetGroups();
        const std::vector<Materials>& materials = mesh->GetMaterials();
        const std::vector<Texture*>& textures = mesh->GetTextures();
        if (materials.empty())
            continue;

        for (const Group& group : groups)
        {
            for (const auto& subGroup : group.subGroup)
            {
                const Materials& material = subGroup.materialIndex < materials.size() ? materials[subGroup.materialIndex] : materials[0];

                // Bind a material texture only when its index and resources are valid.
                
                auto bindTexture = [&textures](bool hasMap, unsigned int textureIndex, UINT slot)
                {
                    if (!hasMap || textureIndex >= textures.size())
                        return;

                    Texture* texture = textures[textureIndex];
                    if (!texture || !texture->shaderResourceView)
                        return;

                    DeviceContext->VSSetShaderResources(slot, 1, &texture->shaderResourceView);
                    DeviceContext->PSSetShaderResources(slot, 1, &texture->shaderResourceView);

                    if (texture->sampler)
                    {
                        DeviceContext->VSSetSamplers(slot, 1, &texture->sampler);
                        DeviceContext->PSSetSamplers(slot, 1, &texture->sampler);
                    }
                };

                bindTexture(material.has_map_Kd,    material.index_map_Kd,      COLOR_TEX_BP);
                bindTexture(material.has_map_bump,  material.index_map_bump,    NORMAL_TEX_BP);
                bindTexture(material.has_map_Ks,    material.index_map_Ks,      SPECULAR_TEX_BP);

                DeviceContext->PSSetShaderResources(3, 1, &shaderResourceView);
                DeviceContext->PSSetSamplers(3, 1, &shadowMapSampler);

                UINT indexCount = (UINT)subGroup.triangles.size() * 3;
                UINT startIndexLocation = subGroup.stride * 3;
                DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
            }
        }

        ID3D11ShaderResourceView* nullSRV[16] = {};
        int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;
        DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
        DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
        DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
    }
}



void PointLightShadowmap::RenderPointLightShadowMaps(void)
{
    // code

    if (!renderer)
    return;

    DeviceContext->RSSetState(rasterizerState);

    DeviceContext->OMSetDepthStencilState(depthStencilState, 0);

    DeviceContext->OMSetBlendState(blendState, Color(0, 0, 0, 0), 0xFFFFFFFF);


    DeviceContext->RSSetViewports(1, &viewport);


    // shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

    ShaderProgram* pointLightShadowMapShader = shaderManager->Get(POINT_LIGHT_SHADOWMAP_SHADER);

    DeviceContext->VSSetShader(pointLightShadowMapShader->vertexShader, nullptr, 0);

    DeviceContext->PSSetShader(pointLightShadowMapShader->pixelShader,  nullptr, 0);



    for (int face = 0; face < 6; face++)
    {
        DeviceContext->OMSetRenderTargets(0, nullptr, pointLightShadowMap_DepthStencilView[face]);

        DeviceContext->ClearDepthStencilView(pointLightShadowMap_DepthStencilView[face], D3D11_CLEAR_DEPTH, 1.0f, 0);

        //
        UpdatePointLightShadowMapBuffer(face);

        UpdatePointFaceIndexBuffer(face);

        // Constant buffers

        DeviceContext->VSSetConstantBuffers(2, 1, &constantBuffer);


        Scene *scene = renderer->GetScene();

        PointLight *pointLight = scene->GetPointLight();

        ID3D11Buffer *buffer = pointLight->GetUniformBuffer();

        DeviceContext->PSSetConstantBuffers(1, 1, &buffer);


        // Draw
        RenderSceneObjects(scene);
    }

    // Cleanup

    ID3D11ShaderResourceView *nullSRV[16] = {};
    DeviceContext->VSSetShaderResources(0, 16, nullSRV);
    DeviceContext->GSSetShaderResources(0, 16, nullSRV);
    DeviceContext->PSSetShaderResources(0, 16, nullSRV);
}

void PointLightShadowmap::RenderWithPointLight(void)
{   
    if (!renderer)
        return;

    RenderTarget *renderTarget = renderer->GetGBuffer()->GetRenderTarget();

    DeviceContext->RSSetViewports(1, &renderTarget->viewport);
    DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);
    DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, CLEAR_DEPTH, CLEAR_STENCIL);

    Scene *scene = renderer->GetScene();

    if (!scene)
        return;

    PointLight *pointLight = scene->GetPointLight();

    ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

    ShaderProgram* pointLightShader = shaderManager->Get(POINT_LIGHT_SHADER);

    DeviceContext->VSSetShader(pointLightShader->vertexShader, nullptr, 0);

    DeviceContext->PSSetShader(pointLightShader->pixelShader,  nullptr, 0);

		
        
	Camera *camera = scene->GetCamera();

    ID3D11Buffer *cameraBuffer = camera->GetConstantBuffer();

    DeviceContext->VSSetConstantBuffers(0, 1, &cameraBuffer);
    DeviceContext->PSSetConstantBuffers(0, 1, &cameraBuffer);


    ID3D11Buffer *lightBuffer = pointLight->GetUniformBuffer();

    DeviceContext->VSSetConstantBuffers(1, 1, &lightBuffer);
    DeviceContext->PSSetConstantBuffers(1, 1, &lightBuffer);


    RenderSceneObjectsWithMaterials(scene);


    ID3D11ShaderResourceView *nullSRV[16] = {};

    DeviceContext->VSSetShaderResources(0, 16, nullSRV);
    DeviceContext->GSSetShaderResources(0, 16, nullSRV);
    DeviceContext->PSSetShaderResources(0, 16, nullSRV);
}



Matrix4x4 *PointLightShadowmap::GetShadowMapViewProjMatrix()
{
    return shadowMapViewProjMatrix_PointLightShadowMap;
}

ID3D11DepthStencilView **PointLightShadowmap::GetDepthStencilViews()
{
    return pointLightShadowMap_DepthStencilView;
}

D3D11_VIEWPORT *PointLightShadowmap::GetViewport()
{
    return &viewport;
}

ID3D11Buffer *PointLightShadowmap::GetConstantBuffer() const
{
    return constantBuffer;
}

ID3D11Buffer *PointLightShadowmap::GetFaceIndexConstantBuffer() const
{
    return faceIndexConstantBuffer;
}

Texture *PointLightShadowmap::GetDepthStencilTexture() const
{
    return depthStencilTexture;
}

ID3D11ShaderResourceView *PointLightShadowmap::GetShaderResourceView() const
{
    return shaderResourceView;
}

ID3D11SamplerState *PointLightShadowmap::GetShadowMapSampler() const
{
    return shadowMapSampler;
}

ID3D11RasterizerState *PointLightShadowmap::GetRasterizerState() const
{
    return rasterizerState;
}

ID3D11DepthStencilState *PointLightShadowmap::GetDepthStencilState() const
{
    return depthStencilState;
}

ID3D11BlendState *PointLightShadowmap::GetBlendState() const
{
    return blendState;
}

ID3D11SamplerState *PointLightShadowmap::GetPointClampSampler() const
{
    return pointClampSampler;
}

ID3D11RasterizerState *PointLightShadowmap::GetVisRasterizerState() const
{
    return shadowMapVisRasterizerState_PointLight;
}

ID3D11DepthStencilState *PointLightShadowmap::GetVisDepthStencilState() const
{
    return shadowMapVisDepthStencilState_PointLight;
}

ID3D11BlendState *PointLightShadowmap::GetVisBlendState() const
{
    return shadowMapVisBlendState_PointLight;
}

XMMATRIX *PointLightShadowmap::GetShadowMapViewMatrices()
{
    return shadowMapViewMatrix_PointLight;
}

XMMATRIX *PointLightShadowmap::GetShadowMapProjMatrix()
{
    return &shadowMapProjMatrix_PointLight;
}

void PointLightShadowmap::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void PointLightShadowmap::Deallocate()
{
    for (int i = 0; i < 6; i++)
    {
        if (pointLightShadowMap_DepthStencilView[i])
        {
            pointLightShadowMap_DepthStencilView[i]->Release();
            pointLightShadowMap_DepthStencilView[i] = nullptr;
        }
    }

    if (shaderResourceView)
    {
        shaderResourceView->Release();
        shaderResourceView = nullptr;
    }

    if (constantBuffer)
    {
        constantBuffer->Release();
        constantBuffer = nullptr;
    }

    if (faceIndexConstantBuffer)
    {
        faceIndexConstantBuffer->Release();
        faceIndexConstantBuffer = nullptr;
    }

    if (shadowMapSampler)
    {
        shadowMapSampler->Release();
        shadowMapSampler = nullptr;
    }

    if (pointClampSampler)
    {
        pointClampSampler->Release();
        pointClampSampler = nullptr;
    }

    if (rasterizerState)
    {
        rasterizerState->Release();
        rasterizerState = nullptr;
    }

    if (depthStencilState)
    {
        depthStencilState->Release();
        depthStencilState = nullptr;
    }

    if (blendState)
    {
        blendState->Release();
        blendState = nullptr;
    }

    if (shadowMapVisRasterizerState_PointLight)
    {
        shadowMapVisRasterizerState_PointLight->Release();
        shadowMapVisRasterizerState_PointLight = nullptr;
    }

    if (shadowMapVisDepthStencilState_PointLight)
    {
        shadowMapVisDepthStencilState_PointLight->Release();
        shadowMapVisDepthStencilState_PointLight = nullptr;
    }

    if (shadowMapVisBlendState_PointLight)
    {
        shadowMapVisBlendState_PointLight->Release();
        shadowMapVisBlendState_PointLight = nullptr;
    }
}