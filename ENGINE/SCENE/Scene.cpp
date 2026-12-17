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

#include "Scene.h"
#include "Renderer.h"
#include "MeshLoader.h"
#include "MeshRenderer.h"
#include "stdafx.h"
#include "PathManager.h"


void Scene::AddObject(const std::string& modelPath)
{
    objects.emplace_back();

    objects.back().SetModelPath(modelPath);
}


bool Scene::PrepareActiveScene(Renderer* renderer, MeshLoader* meshLoader, MeshRenderer* meshRenderer)
{
    if (isPrepared)
    {
        return true;
    }

    if (!renderer || !meshLoader || !meshRenderer)
    {
        return false;
    }


    // Load and prepare scene objects.

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    if (!LoadObjects(meshLoader, meshRenderer, pathManager))
    {
        return false;
    }


    // Camera.

    camera.Create(windowWidth, windowHeight, cameraFOV, cameraNear, cameraFar);


    // Directional Light.
    
    directionalLight.SetRenderer(renderer);

    directionalLight.PreparePipeline(directionalLightPosition, directionalLightColor, directionalLightIntensity);



    // Point Light.

    pointLight.SetRenderer(renderer);

    pointLight.PreparePipeline(pointLightPosition, pointLightRange, pointLightColor, pointLightIntensity);


    // Lamp Light

    lampLight.SetRenderer(renderer);

    lampLight.PreparePipeline(windowWidth, windowHeight);
    
    lampLight.PrepareLampLight(
        lampLightPosition,          // Position
        lampLightAmbient,           // Ambient
        lampLightDiffuse,           // Diffuse
        lampLightSpecular,          // Specular
        lampLightConstant,          // Constant attenuation
        lampLightLinear,            // Linear attenuation
        lampLightQuadratic          // Quadratic attenuation
    );


    // Physics

    physics.Initialize();

    for (unsigned int i = 0; i < GetObjectCount(); ++i)
    {
        SceneObject* object = GetObject(i);

        if (!object)
        {
            return false;
        }

        switch (object->GetPhysicsType())
        {
            case PhysicsType::STATIC:

                physics.CreateStaticMesh(object);

                break;

            case PhysicsType::DYNAMIC:

                physics.CreateDynamicMesh(object, 1.0f);
                
                break;

            case PhysicsType::NONE:
                break;
        }
    }

    // Audio

    audio.Prepare_Audio();

    isPrepared = true;

    return true;
}

bool Scene::LoadObjects(MeshLoader* meshLoader, MeshRenderer* meshRenderer, PathManager* pathManager)
{
    if (!meshLoader || !meshRenderer)
    {
        return false;
    }

    meshLoader->SetPathManager(pathManager);

    for (unsigned int i = 0; i < GetObjectCount(); ++i)
    {
        SceneObject* object = GetObject(i);

        if (!object)
        {
            return false;
        }

        if (!object->Load(meshLoader))
        {
            return false;
        }

        if (!object->Prepare(meshRenderer))
        {
            return false;
        }
    }

    return true;
}

void Scene::RenderMeshOnly(Renderer* renderer)
{

    Quad *quad = renderer->GetQuad();

	DeviceContext->RSSetState(quad->GetRasterizerStateWireframe());

	DeviceContext->OMSetDepthStencilState(quad->GetDepthStencilState(), 0);

	DeviceContext->OMSetBlendState(quad->GetBlendState(), Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);

    RenderTarget *renderTarget = quad->GetRenderTarget();

    DeviceContext->RSSetViewports(1, &renderTarget->viewport);

    DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);

    DeviceContext->ClearRenderTargetView(renderTarget->renderTargetViews[0], CLEAR_COLOR_BLUE);

    DeviceContext->ClearDepthStencilView(renderTarget->depthStencilView, 3, CLEAR_DEPTH, CLEAR_STENCIL);


    ID3D11Buffer *buffer = camera.GetConstantBuffer();

    DeviceContext->VSSetConstantBuffers(0, 1, &buffer);

    DeviceContext->GSSetConstantBuffers(0, 1, &buffer);

    DeviceContext->PSSetConstantBuffers(0, 1, &buffer);



    //  shader

	ShaderManager* shaderManager = renderer->GetShaderManager();

	if (!shaderManager)
    {
        return;
    }

	ShaderProgram* wireframeShader = shaderManager->Get(WIREFRAME_SHADER);

    DeviceContext->VSSetShader(wireframeShader->vertexShader, nullptr, 0);

    DeviceContext->GSSetShader(nullptr, nullptr, 0);

    DeviceContext->PSSetShader(wireframeShader->pixelShader, nullptr, 0);

    RenderSceneObjects();


	ID3D11ShaderResourceView *nullSRV[16] = {};
    
	int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

	DeviceContext->VSSetShaderResources(0, numViews, nullSRV);

	DeviceContext->GSSetShaderResources(0, numViews, nullSRV);

	DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
    
}

void Scene::RenderSceneObjects(void)
{

    for (unsigned int i = 0; i < this->GetObjectCount(); i++)
    {
        SceneObject* object = this->GetObject(i);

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

		Physics* physics = this->GetPhysics();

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

        DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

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



void Scene::SetCameraSettings(float fov, float nearPlane, float farPlane)
{
    cameraFOV = fov;
    cameraNear = nearPlane;
    cameraFar = farPlane;
}


void Scene::SetDirectionalLightSettings(const Vector3D& position, const Color& color, float intensity)
{
    directionalLightPosition = position;
    directionalLightColor = color;
    directionalLightIntensity = intensity;
}


void Scene::SetPointLightSettings(const Vector3D& position, float range, const Color& color, float intensity)
{
    pointLightPosition = position;
    pointLightRange = range;
    pointLightColor = color;
    pointLightIntensity = intensity;
}

void Scene::SetLampLightSettings(
    const Vector3D& position,
    const Vector3D& ambient,
    const Vector3D& diffuse,
    const Vector3D& specular,
    float constant,
    float linear,
    float quadratic)
{
    lampLightPosition = position;
    lampLightAmbient = ambient;
    lampLightDiffuse = diffuse;
    lampLightSpecular = specular;

    lampLightConstant = constant;
    lampLightLinear = linear;
    lampLightQuadratic = quadratic;
}

SceneObject* Scene::GetObject(unsigned int index)
{
    if (index >= objects.size())
    {
        return nullptr;
    }

    return &objects[index];
}


unsigned int Scene::GetObjectCount() const
{
    return static_cast<unsigned int>(objects.size());
}


Camera* Scene::GetCamera()
{
    return &camera;
}


LampLight* Scene::GetLampLight()
{
    return &lampLight;
}


PointLight* Scene::GetPointLight()
{
    return &pointLight;
}

Physics *Scene::GetPhysics()
{
    return &physics;
}

DirectionalLight* Scene::GetDirectionalLight()
{
    return &directionalLight;
}

bool Scene::IsPrepared() const
{
    return isPrepared;
}

void Scene::Resize(unsigned int width, unsigned int height)
{
    if (height == 0)
        return;

    camera.UpdateProjection(width, height);
}

Audio* Scene::GetAudio()
{
    return &audio;
}

void Scene::Deallocate()
{
    for (unsigned int i = 0; i < GetObjectCount(); ++i)
    {
        SceneObject* object = GetObject(i);

        if (object)
        {
            object->Deallocate();
        }
    }

    objects.clear();

    camera.ShutDown();

    pointLight.Deallocate();
    
    lampLight.Deallocate();

    directionalLight.Deallocate();

    audio.Cleanup_Audio();
}
