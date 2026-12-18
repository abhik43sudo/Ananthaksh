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

#include "DirectionalLight.h"
#include "stdafx.h"
#include <iostream>
#include <cstring>
#include <cfloat>
#include <stdexcept>
#include "Structinfo.h"
#include "Renderer.h"

void DirectionalLight::CalculateMatrices()
{
	// get light-position

	Scene *scene = renderer->GetScene();

	if (!scene)
    return;
	
	Camera *camera = scene->GetCamera();

	float distance 		= camera->GetNearFarClipDistance() * frustumRatio * 0.5f;
	Vector3D center 	= camera->GetPosition() + camera->GetDirection() * distance;
	Vector3D position 	= center - (lightDirection * frustumRadius);

	
	// calculate shadowViewProjMatrix
	Matrix4x4 transMatrix, rotMatrix, shadowViewMatrix;
	transMatrix.SetTranslation(position);
	rotMatrix.SetRotation(lightDirection);
	shadowViewMatrix = transMatrix * rotMatrix;
	shadowViewMatrix = shadowViewMatrix.GetInverse();
	shadowViewProjMatrix = shadowProjMatrix * shadowViewMatrix;



	// prevent flickering of shadow map when main camera is moving
	Vector3D shadowOrigin(0.0f, 0.0f, 0.0f);
	shadowOrigin = shadowViewProjMatrix * shadowOrigin;
	float shadowMapSize = SHADOW_MAP_WIDTH;
	invShadowMapSize = 1.0f / shadowMapSize;
	shadowOrigin *= shadowMapSize * 0.5f;
	Vector3D roundedOrigin = shadowOrigin.GetFloored();
	Vector3D roundOffset = roundedOrigin - shadowOrigin;
	roundOffset *= 2.0f * invShadowMapSize;
	Matrix4x4 roundedShadowProjMatrix = shadowProjMatrix;
	roundedShadowProjMatrix.entries[12] += roundOffset.x;
	roundedShadowProjMatrix.entries[13] += roundOffset.y;
	shadowViewProjMatrix = roundedShadowProjMatrix * shadowViewMatrix;

	// calculate shadowViewProjTexMatrix
	shadowViewProjTexMatrix = shadowTexMatrix * shadowViewProjMatrix;
}


void DirectionalLight::CalculateFrustum()
{
	// get corners of camera frustum in view-space

	Scene *scene = renderer->GetScene();

	if (!scene)
    return;

	Camera *camera = scene->GetCamera();

	Vector3D frustumCornersVS[8] =
		{
			Vector3D(-1.0f, 1.0f, 0.0f),
			Vector3D(1.0f, 1.0f, 0.0f),
			Vector3D(1.0f, -1.0f, 0.0f),
			Vector3D(-1.0f, -1.0f, 0.0f),
			Vector3D(-1.0f, 1.0f, 1.0f),
			Vector3D(1.0f, 1.0f, 1.0f),
			Vector3D(1.0f, -1.0f, 1.0f),
			Vector3D(-1.0f, -1.0f, 1.0f)
		};


	
	std::cout << std::endl;

	for (int i = 0; i < 8; i++)
	{
		frustumCornersVS[i] = camera->GetCameraInvProjMatrix() * frustumCornersVS[i];	
	}

	// Get corners of shadow frustum in view space

	Vector3D shadowFrustumCornersVS[8];
	for (int j = 0; j < 4; j++)
	{
		Vector3D cornerRay = frustumCornersVS[j + 4] - frustumCornersVS[j];
		Vector3D farCornerRay = cornerRay * frustumRatio;
		shadowFrustumCornersVS[j] = frustumCornersVS[j];
		shadowFrustumCornersVS[j + 4] = frustumCornersVS[j] + farCornerRay;
	}


	// calculate radius of bounding-sphere for the shadow frustum
	
	Vector3D centerVS(0.0f, 0.0f, 0.0f);
	
	for (int j = 0; j < 8; j++)
	{
		centerVS += shadowFrustumCornersVS[j];
	}
	
	centerVS /= 8.0f;


	frustumRadius = 0.0f;
	for (int j = 0; j < 8; j++)
	{
		float distance = (shadowFrustumCornersVS[j] - centerVS).GetLength();
		if (distance > frustumRadius)
			frustumRadius = distance;
	}


	// calculate shadowProjMatrix
	shadowProjMatrix.SetOrtho(-frustumRadius, frustumRadius, -frustumRadius, frustumRadius, 0.2f, frustumRadius * 2.0f);

}

void DirectionalLight::UpdateUniformBuffer()
{
	try
	{
		D3D11_MAPPED_SUBRESOURCE MappedResource;

		if (DeviceContext->Map(uniformBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &MappedResource) != S_OK)
		{
			throw std::runtime_error("Failed to map direct light buffer");
		}

		DIR_LIGHT_CBUFFER *constantBuffer = (DIR_LIGHT_CBUFFER *)MappedResource.pData;
		constantBuffer->dirLightDirection = lightDirection;
		constantBuffer->dirLightMultiplier = directLightMultiplier;
		constantBuffer->dirLightColor.x = directLightColor.r;
		constantBuffer->dirLightColor.y = directLightColor.g;
		constantBuffer->dirLightColor.z = directLightColor.b;
		constantBuffer->dirLightColor.w = directLightColor.a;
		constantBuffer->shadowViewProjMatrix = shadowViewProjMatrix;
		constantBuffer->shadowViewProjTexMatrix = shadowViewProjTexMatrix;
		constantBuffer->invShadowMapSize = invShadowMapSize;

		DeviceContext->Unmap(uniformBuffer, 0);
	}
	catch (const std::exception &e)
	{
		std::cout << "Point light Buffer Failed." << std::endl;
		std::cerr << e.what() << '\n';
		std::cout << e.what() << std::endl;
	}
}

void DirectionalLight::UpdateDirLight()
{
	CalculateMatrices();
	UpdateUniformBuffer();
}

bool DirectionalLight::PreparePipeline(const Vector3D &direction, const Color &color, float multiplier)
{

	// code

	// Light data

	lightDirection = direction.GetNormalized();

	
	directLightColor = color;
	directLightMultiplier = multiplier;
	hasShadow = true;

	frustumRatio = 0.18f; // portion of complete shadow frustum, that will be used

	shadowTexMatrix.Set(
		0.5f, 0.0f, 0.0f, 0.0f,
		0.0f, 0.5f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.5f, 0.5f, 0.0f, 1.0f);

	CalculateFrustum();
	CalculateMatrices();

	// shader for direct illumination

	{

		D3D11_BUFFER_DESC bd;
		ZeroMemory(&bd, sizeof(D3D11_BUFFER_DESC));
		bd.Usage = D3D11_USAGE_DYNAMIC;
		bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		bd.ByteWidth = sizeof(DIR_LIGHT_CBUFFER);
		bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		if (Device->CreateBuffer(&bd, nullptr, &uniformBuffer) != S_OK)
		{
			std::cout << "Failed To Create Dir Light Uniform Buffer" << std::endl;
			return false;
		}

		UpdateUniformBuffer();

		// rasterizer state

		D3D11_RASTERIZER_DESC rasterDesc;
		ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
		rasterDesc.FillMode = D3D11_FILL_SOLID;
		rasterDesc.CullMode = D3D11_CULL_BACK;
		rasterDesc.FrontCounterClockwise = true;
		rasterDesc.ScissorEnable = false;
		rasterDesc.MultisampleEnable = false;

		if (Device->CreateRasterizerState(&rasterDesc, &ratserizerState) != S_OK)
		{
			std::cout << "Failed To Create Dir Light Rasterizer State" << std::endl;
			return false;
		}

		// depth stencil state

		D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
		depthStencilDesc.DepthEnable = true;
		depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
		depthStencilDesc.StencilEnable = false;
		depthStencilDesc.StencilReadMask = ~0;
		depthStencilDesc.StencilWriteMask = ~0;
		depthStencilDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
		depthStencilDesc.BackFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.BackFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR_SAT;
		depthStencilDesc.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
		depthStencilDesc.BackFace.StencilFunc = D3D11_COMPARISON_ALWAYS;

		if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState) != S_OK)
		{
			std::cout << "Failed To Create Depth Stencil State" << std::endl;
			return false;
		}

		// blend state

		D3D11_BLEND_DESC blendStateDesc;
		ZeroMemory(&blendStateDesc, sizeof(D3D11_BLEND_DESC));
		blendStateDesc.AlphaToCoverageEnable = FALSE;
		blendStateDesc.IndependentBlendEnable = FALSE;
		blendStateDesc.RenderTarget[0].BlendEnable = true;
		blendStateDesc.RenderTarget[0].SrcBlend = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlend = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOp = (D3D11_BLEND_OP)D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].SrcBlendAlpha = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlendAlpha = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOpAlpha = (D3D11_BLEND_OP)D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

		if (Device->CreateBlendState(&blendStateDesc, &blendState) != S_OK)
		{
			std::cout << "Failed To Create Blend State" << std::endl;
			return false;
		}
	}

	// SHADOW MAP

	{
		// sampler

		DX11_SAMPLER *shadowMapSampler = nullptr;

		try
		{
			shadowMapSampler = new DX11_SAMPLER;
		}
		catch (...)
		{

			std::cout << "Failed to create sampler" << std::endl;
			return false;
		}

		D3D11_SAMPLER_DESC samplerDesc;
		ZeroMemory(&samplerDesc, sizeof(samplerDesc));
		samplerDesc.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
		samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
		samplerDesc.MipLODBias = 0.0f;
		samplerDesc.MaxAnisotropy = 2;
		samplerDesc.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
		memcpy(samplerDesc.BorderColor, Color(0.0f, 0.0f, 0.0f, 0.0f), sizeof(Color));
		samplerDesc.MinLOD = (-FLT_MAX + FLT_MAX) * 0.5f;
		samplerDesc.MaxLOD = (FLT_MAX + FLT_MAX) * 0.5f;
		if (Device->CreateSamplerState(&samplerDesc, &shadowMapSampler->sampler) != S_OK)
		{
			if (shadowMapSampler)
				delete shadowMapSampler;

			std::cout << "Failed to shadow map sampler" << std::endl;

			return false;
		}

		// shader for shadow map generation

		ID3DBlob *pID3DBlob_VertexShaderCode = nullptr;
		ID3DBlob *pID3DBlob_PixelShaderCode = nullptr;

		unsigned int vs = 0;
		unsigned int ps = 0;

		vs = LoadShader::LoadVertexShader("./media/shaders/dirlight/shadowMapDir.vsh", &pID3DBlob_VertexShaderCode, &vertexShader_ShadowMap);
		if (!vs)
		{
			std::cout << "Failed to create vertex shader" << std::endl;
			return false;
		}

		ps = LoadShader::LoadPixelShader("./media/shaders/dirlight/shadowMapTest.fsh", &pID3DBlob_PixelShaderCode, &pixelShader_ShadowMapTest);
		if (!ps)
		{
			std::cout << "Failed to create pixel shader" << std::endl;
			return false;
		}

		// rasterizer state

		D3D11_RASTERIZER_DESC rasterDesc;
		ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
		rasterDesc.FillMode = D3D11_FILL_SOLID;
		rasterDesc.CullMode = D3D11_CULL_FRONT;
		rasterDesc.FrontCounterClockwise = TRUE;
		rasterDesc.ScissorEnable = false;
		rasterDesc.MultisampleEnable = false;
		rasterDesc.DepthBias = 1000;
		rasterDesc.SlopeScaledDepthBias = 2.0;
		rasterDesc.DepthBiasClamp = 0.0f;
		if (Device->CreateRasterizerState(&rasterDesc, &ratserizerState_ShadowMap) != S_OK)
		{
			std::cout << "Failed to create rasterizer state" << std::endl;
			return false;
		}

		// depth stencil state

		// stencilRef = 1;
		D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
		ZeroMemory(&depthStencilDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
		depthStencilDesc.DepthEnable = true;
		depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) true;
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
		if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_ShadowMap) != S_OK)
		{
			std::cout << "Failed to create depth stencil state" << std::endl;
			return false;
		}

		// blend state

		D3D11_BLEND_DESC blendStateDesc;
		ZeroMemory(&blendStateDesc, sizeof(D3D11_BLEND_DESC));
		blendStateDesc.AlphaToCoverageEnable = FALSE;
		blendStateDesc.IndependentBlendEnable = FALSE;
		blendStateDesc.RenderTarget[0].BlendEnable = false;
		blendStateDesc.RenderTarget[0].SrcBlend = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlend = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOp = (D3D11_BLEND_OP)D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].SrcBlendAlpha = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].DestBlendAlpha = (D3D11_BLEND)D3D11_BLEND_ONE;
		blendStateDesc.RenderTarget[0].BlendOpAlpha = (D3D11_BLEND_OP)D3D11_BLEND_OP_ADD;
		blendStateDesc.RenderTarget[0].RenderTargetWriteMask = 0;
		if (Device->CreateBlendState(&blendStateDesc, &blendState_ShadowMap) != S_OK)
		{
			std::cout << "Failed to create blend state" << std::endl;
			return false;
		}

		// viewport

		viewport_ShadowMap.TopLeftX = 0.0f;
		viewport_ShadowMap.TopLeftY = 0.0f;
		viewport_ShadowMap.Width = (float)SHADOW_MAP_WIDTH;
		viewport_ShadowMap.Height = (float)SHADOW_MAP_HEIGHT;
		viewport_ShadowMap.MinDepth = 0.0f;
		viewport_ShadowMap.MaxDepth = 1.0f;

		shadowMapDepthStencilTexture = new Texture;

		D3D11_TEXTURE2D_DESC textureDesc;
		ZeroMemory(&textureDesc, sizeof(textureDesc));
		textureDesc.Width = SHADOW_MAP_WIDTH;
		textureDesc.Height = SHADOW_MAP_HEIGHT;
		textureDesc.ArraySize = 1;
		textureDesc.MipLevels = 1;
		textureDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Usage = D3D11_USAGE_DEFAULT;
		textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
		textureDesc.CPUAccessFlags = 0;
		textureDesc.MiscFlags = 0;
		textureDesc.CPUAccessFlags = 0;
		textureDesc.MiscFlags = 0;
		if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&shadowMapDepthStencilTexture->texture) != S_OK)
		{
			std::cout << "Failed to create shadow map texture" << std::endl;
			return false;
		}

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		srvDesc.Texture2D.MostDetailedMip = 0;
		if (Device->CreateShaderResourceView(shadowMapDepthStencilTexture->texture, &srvDesc, &shadowMapDepthStencilTexture->shaderResourceView) != S_OK)
		{
			std::cout << "Failed to create shadow map shader resource view" << std::endl;
			return false;
		}

		shadowMapDepthStencilTexture->sampler = shadowMapSampler->sampler;

		D3D11_DEPTH_STENCIL_VIEW_DESC descDSV;
		ZeroMemory(&descDSV, sizeof(descDSV));
		descDSV.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		descDSV.Texture2D.MipSlice = 0;
		if (Device->CreateDepthStencilView(shadowMapDepthStencilTexture->texture, &descDSV, &depthStencilView_ShadowMap) != S_OK)
		{
			std::cout << "Failed to create shadow map depth stencil view" << std::endl;
			return false;
		}

		ZeroMemory(&depthStencilDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
		depthStencilDesc.DepthEnable = false;
		depthStencilDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
		depthStencilDesc.StencilEnable = false;

		if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_ShadowMapTest) != S_OK)
		{
			std::cout << "Failed to create shadow map depth stencil state" << std::endl;
			return false;
		}

		D3D11_SAMPLER_DESC sampDesc = {};
		sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; // Linear filtering
		sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;   // Clamp to avoid border artifacts
		sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
		sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
		sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
		sampDesc.MinLOD = 0;
		sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

		if (Device->CreateSamplerState(&sampDesc, &sampler_Linear_ShadowMapTest) != S_OK)
		{
			std::cout << "Failed to create shadow map test sampler" << std::endl;
			return false;
		}
	}

	return true;
}

void DirectionalLight::RenderSceneObjects(Scene* scene)
{
    if (!scene)
        return;

    for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
    {
        SceneObject* object = scene->GetObject(i);

        if (!object)
            continue;

        Mesh* sceneMesh = object->GetMesh();

        if (!sceneMesh)
            continue;

        if (!sceneMesh->GetInputLayout() ||
            !sceneMesh->GetVertexBuffer() ||
            !sceneMesh->GetIndexBuffer())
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


        DeviceContext->IASetInputLayout(sceneMesh->GetInputLayout());

        UINT stride = sizeof(float) * 3;
        UINT offset = 0;

        ID3D11Buffer* vertexBuffer = sceneMesh->GetVertexBuffer();

        DeviceContext->IASetVertexBuffers(
            0, 1, &vertexBuffer, &stride, &offset);

        if (sceneMesh->GetTexcoordBuffer())
        {
            stride = sizeof(float) * 2;
            offset = 0;

            ID3D11Buffer* texcoordBuffer = sceneMesh->GetTexcoordBuffer();

            DeviceContext->IASetVertexBuffers(1, 1, &texcoordBuffer, &stride, &offset);
        }

        if (sceneMesh->GetNormalBuffer())
        {
            stride = sizeof(float) * 3;
            offset = 0;

            ID3D11Buffer* normalBuffer = sceneMesh->GetNormalBuffer();

            DeviceContext->IASetVertexBuffers(2, 1, &normalBuffer, &stride, &offset);
        }

        if (sceneMesh->GetTangentBuffer())
        {
            stride = sizeof(float) * 4;
            offset = 0;

            ID3D11Buffer* tangentBuffer = sceneMesh->GetTangentBuffer();

            DeviceContext->IASetVertexBuffers(3, 1, &tangentBuffer, &stride, &offset);
        }

        DeviceContext->IASetIndexBuffer(sceneMesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);

        DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        const std::vector<Group>& groups = sceneMesh->GetGroups();

        for (unsigned int g = 0; g < groups.size(); g++)
        {
            const Group& currentGroup = groups.at(g);

            for (unsigned int j = 0; j < currentGroup.subGroup.size(); j++)
            {
                const auto& subGroup = currentGroup.subGroup.at(j);

                UINT indexCount = (UINT)subGroup.triangles.size() * 3;

                UINT startIndexLocation = subGroup.stride * 3;

                DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
            }
        }
    }
}

void DirectionalLight::RenderShdowMaps(void)
{
	// code

	if (!ratserizerState_ShadowMap ||
		!depthStencilState_ShadowMap ||
		!blendState_ShadowMap)
		return;

	if (!depthStencilView_ShadowMap)
		return;


	if (!uniformBuffer)
		return;


	// states

	DeviceContext->RSSetState(ratserizerState_ShadowMap);

	DeviceContext->OMSetDepthStencilState(depthStencilState_ShadowMap, 0);

	DeviceContext->OMSetBlendState(blendState_ShadowMap, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


	// render target

	DeviceContext->RSSetViewports(1, &viewport_ShadowMap);

	DeviceContext->OMSetRenderTargets(0, 0, depthStencilView_ShadowMap);

	DeviceContext->ClearDepthStencilView(depthStencilView_ShadowMap, D3D11_CLEAR_DEPTH, 1.0f, 0);


	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    {
        return;
    }

	ShaderProgram* dirLightShadowMapShader = shaderManager->Get(DIRECT_LIGHT_SHADOWMAP_SHADER);

	DeviceContext->VSSetShader(dirLightShadowMapShader->vertexShader, nullptr, 0);

	DeviceContext->GSSetShader(nullptr, nullptr, 0);

	DeviceContext->PSSetShader(nullptr, nullptr, 0);



	// SetShaderParams

	DeviceContext->VSSetConstantBuffers(1, 1, &uniformBuffer);

	DeviceContext->PSSetConstantBuffers(1, 1, &uniformBuffer);

	DeviceContext->GSSetConstantBuffers(1, 1, &uniformBuffer);



	Scene *scene = renderer->GetScene();

	RenderSceneObjects(scene);

	

	// UnbindShaderResources();

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

void DirectionalLight::VisualizeShadowMap()
{
	// code

	// states

    DeviceContext->RSSetState(renderer->GetQuad()->GetRasterizerStateWireframe());

    DeviceContext->OMSetDepthStencilState(renderer->GetQuad()->GetDepthStencilState(), 0);

    DeviceContext->OMSetBlendState(renderer->GetQuad()->GetBlendState(), Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


	// render target

	RenderTarget *renderTarget = renderer->GetGBuffer()->GetRenderTarget();

	if (renderTarget)
	{
		DeviceContext->RSSetViewports(1, &renderTarget->viewport);
		DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);
	}




	// buffer

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	ID3D11Buffer *buffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);


	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* quadShader = shaderManager->Get(QUAD_SHADER);


	DeviceContext->VSSetShader(quadShader->vertexShader,   nullptr, 0);

	DeviceContext->GSSetShader(quadShader->geometryShader, nullptr, 0);

	DeviceContext->PSSetShader(pixelShader_ShadowMapTest,  nullptr, 0);


	// shader params

	// color texture

	DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);
	DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);
	DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);

	DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &sampler_Linear_ShadowMapTest);
	DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &sampler_Linear_ShadowMapTest);
	DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &sampler_Linear_ShadowMapTest);

	// render mode

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);

	DeviceContext->Draw(2, 0);

	// unbind

	ID3D11ShaderResourceView *nullSRV[16] = {};
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

void DirectionalLight::RenderWithDirLight(void)
{
	// code

    if (!uniformBuffer) return;


    if (!ratserizerState ||
        !depthStencilState ||
        !blendState)
        return;

    if (!shadowMapDepthStencilTexture ||
        !shadowMapDepthStencilTexture->shaderResourceView ||
        !shadowMapDepthStencilTexture->sampler)
        return;

    RenderTarget* renderTarget = renderer->GetGBuffer()->GetRenderTarget();
    if (!renderTarget) return;


	// states

	DeviceContext->RSSetState(ratserizerState);
	DeviceContext->OMSetDepthStencilState(depthStencilState, 1);
	DeviceContext->OMSetBlendState(blendState, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


	// render taregt

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);


	// buffer

	UINT stride = sizeof(float) * 5;
	UINT offset = 0;

	DeviceContext->IASetInputLayout(renderer->GetQuad()->GetInputLayout());

	ID3D11Buffer *vertexBuffer = renderer->GetQuad()->GetVertexBuffer();

	DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

	DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);



	// shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    return;

	ShaderProgram* directLightShader = shaderManager->Get(DIRECT_LIGHT_SHADER);


	DeviceContext->VSSetShader(directLightShader->vertexShader, 	nullptr, 0);

	DeviceContext->GSSetShader(directLightShader->geometryShader, 	nullptr, 0);

	DeviceContext->PSSetShader(directLightShader->pixelShader, 		nullptr, 0);



	// SetShaderParams

	Scene *scene = renderer->GetScene();

	if (!scene)
    return;

	Camera *camera = scene->GetCamera();

	ID3D11Buffer *buffer = camera->GetConstantBuffer();

	DeviceContext->VSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->PSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->GSSetConstantBuffers(0, 1, &buffer);

	DeviceContext->VSSetConstantBuffers(1, 1, &uniformBuffer);
	DeviceContext->PSSetConstantBuffers(1, 1, &uniformBuffer);
	DeviceContext->GSSetConstantBuffers(1, 1, &uniformBuffer);


	// set color texture

	Texture *colorTexture = &(renderTarget->frameBufferTextures[1]); // albedoGloss

	if (colorTexture &&
		colorTexture->shaderResourceView &&
		colorTexture->sampler)
	{
		DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(COLOR_TEX_BP, 1, &colorTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);
		DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);
		DeviceContext->GSSetSamplers(COLOR_TEX_BP, 1, &colorTexture->sampler);
	}

	// set normal texture

	Texture *normalTexture = &(renderTarget->frameBufferTextures[2]); // normalDepth

	if (normalTexture &&
		normalTexture->shaderResourceView &&
		normalTexture->sampler)
	{
		DeviceContext->VSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);
		DeviceContext->PSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);
		DeviceContext->GSSetShaderResources(NORMAL_TEX_BP, 1, &normalTexture->shaderResourceView);

		DeviceContext->VSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);
		DeviceContext->PSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);
		DeviceContext->GSSetSamplers(NORMAL_TEX_BP, 1, &normalTexture->sampler);
	}

	// set specular texture

	DeviceContext->VSSetShaderResources(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);
	DeviceContext->PSSetShaderResources(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);
	DeviceContext->GSSetShaderResources(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->shaderResourceView);

	DeviceContext->VSSetSamplers(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->sampler);
	DeviceContext->PSSetSamplers(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->sampler);
	DeviceContext->GSSetSamplers(SPECULAR_TEX_BP, 1, &shadowMapDepthStencilTexture->sampler);


	// draw
	
	DeviceContext->Draw(2, 0);


	// UnbindShaderResources();
    ID3D11ShaderResourceView* nullSRV[16] = {};
    int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

    DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}


Vector3D *DirectionalLight::GetLightDirection() { return &lightDirection; }
float DirectionalLight::GetDirectLightMultiplier() const { return directLightMultiplier; }
Color *DirectionalLight::GetDirectLightColor() { return &directLightColor; }
float DirectionalLight::GetFrustumRatio() const { return frustumRatio; }
bool DirectionalLight::HasShadow() const { return hasShadow; }
float DirectionalLight::GetFrustumRadius() const { return frustumRadius; }
float DirectionalLight::GetInvShadowMapSize() const { return invShadowMapSize; }
Matrix4x4 *DirectionalLight::GetShadowProjMatrix() { return &shadowProjMatrix; }
Matrix4x4 *DirectionalLight::GetShadowViewProjMatrix() { return &shadowViewProjMatrix; }
Matrix4x4 *DirectionalLight::GetShadowViewProjTexMatrix() { return &shadowViewProjTexMatrix; }
Matrix4x4 *DirectionalLight::GetShadowTexMatrix() { return &shadowTexMatrix; }

ID3D11RasterizerState *DirectionalLight::GetRasterizerState() const { return ratserizerState; }
ID3D11BlendState *DirectionalLight::GetBlendState() const { return blendState; }
ID3D11DepthStencilState *DirectionalLight::GetDepthStencilState() const { return depthStencilState; }
Texture *DirectionalLight::GetShadowMapDepthStencilTexture() const { return shadowMapDepthStencilTexture; }
ID3D11RasterizerState *DirectionalLight::GetShadowMapRasterizerState() const { return ratserizerState_ShadowMap; }
ID3D11BlendState *DirectionalLight::GetShadowMapBlendState() const { return blendState_ShadowMap; }
ID3D11DepthStencilState *DirectionalLight::GetShadowMapDepthStencilState() const { return depthStencilState_ShadowMap; }
D3D11_VIEWPORT *DirectionalLight::GetShadowMapViewport() { return &viewport_ShadowMap; }
ID3D11VertexShader *DirectionalLight::GetShadowMapVertexShader() const { return vertexShader_ShadowMap; }
ID3D11DepthStencilView *DirectionalLight::GetShadowMapDepthStencilView() const { return depthStencilView_ShadowMap; }
ID3D11Buffer *DirectionalLight::GetUniformBuffer() const { return uniformBuffer; }
ID3D11PixelShader *DirectionalLight::GetShadowMapTestPixelShader() const { return pixelShader_ShadowMapTest; }
ID3D11DepthStencilState *DirectionalLight::GetShadowMapTestDepthStencilState() const { return depthStencilState_ShadowMapTest; }
ID3D11SamplerState *DirectionalLight::GetShadowMapTestSampler() const { return sampler_Linear_ShadowMapTest; }


void DirectionalLight::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}


void DirectionalLight::Deallocate()
{

    if (ratserizerState)
    {
        ratserizerState->Release();
        ratserizerState = nullptr;
    }

    if (blendState)
    {
        blendState->Release();
        blendState = nullptr;
    }

    if (depthStencilState)
    {
        depthStencilState->Release();
        depthStencilState = nullptr;
    }

    if (uniformBuffer)
    {
        uniformBuffer->Release();
        uniformBuffer = nullptr;
    }

    if (ratserizerState_ShadowMap)
    {
        ratserizerState_ShadowMap->Release();
        ratserizerState_ShadowMap = nullptr;
    }

    if (blendState_ShadowMap)
    {
        blendState_ShadowMap->Release();
        blendState_ShadowMap = nullptr;
    }

    if (depthStencilState_ShadowMap)
    {
        depthStencilState_ShadowMap->Release();
        depthStencilState_ShadowMap = nullptr;
    }

    if (vertexShader_ShadowMap)
    {
        vertexShader_ShadowMap->Release();
        vertexShader_ShadowMap = nullptr;
    }

    if (pixelShader_ShadowMapTest)
    {
        pixelShader_ShadowMapTest->Release();
        pixelShader_ShadowMapTest = nullptr;
    }

    if (depthStencilView_ShadowMap)
    {
        depthStencilView_ShadowMap->Release();
        depthStencilView_ShadowMap = nullptr;
    }

    if (depthStencilState_ShadowMapTest)
    {
        depthStencilState_ShadowMapTest->Release();
        depthStencilState_ShadowMapTest = nullptr;
    }

    if (sampler_Linear_ShadowMapTest)
    {
        sampler_Linear_ShadowMapTest->Release();
        sampler_Linear_ShadowMapTest = nullptr;
    }

    if (shadowMapDepthStencilTexture)
    {
        // Use the texture's existing cleanup method here if it owns
        // the texture resource and shader resource view.
        delete shadowMapDepthStencilTexture;
        shadowMapDepthStencilTexture = nullptr;
    }
}