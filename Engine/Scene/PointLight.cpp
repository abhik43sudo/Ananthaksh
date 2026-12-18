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

#include "PointLight.h"
#include "stdafx.h"
#include "Renderer.h"
#include "Sphere.h"


void PointLight::CalculatePointLightMatrices()
{
	// slightly increase radius to compensate for low tessellation of the used sphere geometry
	float dilatedRadius = lightRadius+10.0f;

	// calculate worldMatrix of sphere geometry 
	Vector3D scale(dilatedRadius,dilatedRadius,dilatedRadius);
	Matrix4x4 transMatrix,scaleMatrix;
	transMatrix.SetTranslation(lightPosition);
	scaleMatrix.SetScale(scale);
	lightWorldMatrix = transMatrix*scaleMatrix;
}

void PointLight::UpdatePointLightUniformBuffer()
{
	try
	{
		D3D11_MAPPED_SUBRESOURCE MappedResource;

		if (DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &MappedResource) != S_OK)
		{
			throw std::runtime_error("Failed to map point light buffer");
		}

		POINT_LIGHT_CBUFFER *pointLightConstantBuffer = (POINT_LIGHT_CBUFFER *)MappedResource.pData;
		pointLightConstantBuffer->lightPosition  		= lightPosition;
		pointLightConstantBuffer->radius              	= lightRadius;
		pointLightConstantBuffer->color.x             	= lightColor.r;
		pointLightConstantBuffer->color.y             	= lightColor.g;
		pointLightConstantBuffer->color.z             	= lightColor.b;
		pointLightConstantBuffer->color.w             	= lightColor.a;
		pointLightConstantBuffer->worldMatrix         	= lightWorldMatrix;
		pointLightConstantBuffer->multiplier          	= lightMultiplier;
		pointLightConstantBuffer->invShadowMapSize.x  	= 1.0f / (float)POINT_LIGHT_SHADOW_MAP_RES;
		pointLightConstantBuffer->invShadowMapSize.y  	= 1.0f / (float)POINT_LIGHT_SHADOW_MAP_RES;

		DeviceContext->Unmap(constantBuffer, 0);
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		std::cout << e.what() << std::endl;
	}
	

}

bool PointLight::IsSphereInVolume(const Vector3D &position,float radius)
{
  float distance = (lightPosition-position).GetLength();
  if(distance<=(lightRadius+radius))
	  return true;
	return false;
}

void PointLight::UpdatePointLight()
{
	if (!renderer)
	return;

	Scene *scene = renderer->GetScene();

    if (!scene)
        return;

    Camera *camera = scene->GetCamera();

    cameraInVolume = IsSphereInVolume(camera->GetPosition(),10.0f);
	CalculatePointLightMatrices();
	UpdatePointLightUniformBuffer();
}

void PointLight::UpdatePointLightPos(const Vector3D &position)
{
    lightPosition = position;
	CalculatePointLightMatrices();
	UpdatePointLightUniformBuffer();
}

bool PointLight::PreparePipeline(const Vector3D &position, float radius, const Color &color, float multiplier)
{
	try
	{
		{
			sphere.CreateUnitSphere();

			lightPosition 	= position;
			lightRadius 		= radius;
			lightColor 		= color;
			lightMultiplier 	= multiplier;
			// hasShadow = false;
			cameraInVolume = true;

			CalculatePointLightMatrices();



			D3D11_BUFFER_DESC bd;
			ZeroMemory(&bd, sizeof(D3D11_BUFFER_DESC));
			bd.Usage = D3D11_USAGE_DYNAMIC;
			bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			bd.ByteWidth = sizeof(POINT_LIGHT_CBUFFER);
			bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			if (Device->CreateBuffer(&bd, nullptr, &constantBuffer) != S_OK)
			{
				throw std::runtime_error(std::string("Create Buffer Point Light"));
			}

			UpdatePointLightUniformBuffer();
		}

		{
			// Back Cull RS
			D3D11_RASTERIZER_DESC rasterDesc;
			ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
			rasterDesc.FillMode = D3D11_FILL_SOLID;
			rasterDesc.CullMode = D3D11_CULL_BACK;
			rasterDesc.FrontCounterClockwise = TRUE;
			rasterDesc.ScissorEnable = false;
			rasterDesc.MultisampleEnable = false;
			if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState_BackCull) != S_OK)
			{
				throw std::runtime_error("CreateRasterizerState Back Cull failed");
			}

			ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
			rasterDesc.FillMode = D3D11_FILL_SOLID;
			rasterDesc.CullMode = D3D11_CULL_FRONT;
			rasterDesc.FrontCounterClockwise = TRUE;
			rasterDesc.ScissorEnable = false;
			rasterDesc.MultisampleEnable = false;
			if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState_FrontCull) != S_OK)
			{
				throw std::runtime_error("CreateRasterizerState Front Cull failed");
			}

			// depth
			D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
			depthStencilDesc.DepthEnable = true;
			depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) true;
			depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
			depthStencilDesc.StencilEnable = true;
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
			if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_NoDepthWrite) != S_OK)
			{
				throw std::runtime_error("CreateDepthStencilState No Depth Write failed");
			}

			ZeroMemory(&depthStencilDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
			depthStencilDesc.DepthEnable = false;
			depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) true;
			depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
			depthStencilDesc.StencilEnable = true;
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
			if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_NoDepthTest) != S_OK)
			{
				throw std::runtime_error("CreateDepthStencilState No Depth Test failed");
			}

			D3D11_BLEND_DESC blendStateDesc;
			ZeroMemory(&blendStateDesc,sizeof(D3D11_BLEND_DESC));
			blendStateDesc.AlphaToCoverageEnable                    = FALSE;
			blendStateDesc.IndependentBlendEnable                   = FALSE;
			blendStateDesc.RenderTarget[0].BlendEnable              = true;
			blendStateDesc.RenderTarget[0].SrcBlend                 = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlend                = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOp                  = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].SrcBlendAlpha            = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlendAlpha           = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOpAlpha             = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].RenderTargetWriteMask    = D3D11_COLOR_WRITE_ENABLE_ALL;
			if (Device->CreateBlendState(&blendStateDesc, &blendState) != S_OK)
			{
				throw std::runtime_error("CreateBlendState  failed");
			}
		}

		UpdatePointLight();

		return true;
	}
	catch (const std::exception &e)
	{
		std::cout << "Prepare Point Light Failed" << std::endl;
		std::cerr << e.what() << '\n';
		std::cout << e.what() << std::endl;
		return false;
	}

	
}

Vector3D *PointLight::GetLightPosition()
{
    return &lightPosition;
}

float PointLight::GetLightRadius() const
{
    return lightRadius;
}

Color *PointLight::GetLightColor()
{
    return &lightColor;
}

Matrix4x4 *PointLight::GetLightWorldMatrix()
{
    return &lightWorldMatrix;
}

float PointLight::GetLightMultiplier() const
{
    return lightMultiplier;
}

bool PointLight::GetCameraInVolume() const
{
    return cameraInVolume;
}


ID3D11Buffer *PointLight::GetUniformBuffer() const
{
    return constantBuffer;
}

ID3D11RasterizerState *PointLight::GetRasterizerStateBackCull() const
{
    return rasterizerState_BackCull;
}

ID3D11RasterizerState *PointLight::GetRasterizerStateFrontCull() const
{
    return rasterizerState_FrontCull;
}

ID3D11DepthStencilState *PointLight::GetDepthStencilStateNoDepthWrite() const
{
    return depthStencilState_NoDepthWrite;
}

ID3D11DepthStencilState *PointLight::GetDepthStencilStateNoDepthTest() const
{
    return depthStencilState_NoDepthTest;
}

ID3D11BlendState *PointLight::GetBlendState() const
{
    return blendState;
}

void PointLight::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void PointLight::Deallocate()
{

	sphere.Deallocate();

    if (constantBuffer)
    {
        constantBuffer->Release();
        constantBuffer = nullptr;
    }

    if (rasterizerState_BackCull)
    {
        rasterizerState_BackCull->Release();
        rasterizerState_BackCull = nullptr;
    }

    if (rasterizerState_FrontCull)
    {
        rasterizerState_FrontCull->Release();
        rasterizerState_FrontCull = nullptr;
    }

    if (depthStencilState_NoDepthWrite)
    {
        depthStencilState_NoDepthWrite->Release();
        depthStencilState_NoDepthWrite = nullptr;
    }

    if (depthStencilState_NoDepthTest)
    {
        depthStencilState_NoDepthTest->Release();
        depthStencilState_NoDepthTest = nullptr;
    }

    if (blendState)
    {
        blendState->Release();
        blendState = nullptr;
    }
}