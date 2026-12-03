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


#include "stdafx.h"
#include "Smoke.h"
#include <cstdlib>
#include "Structinfo.h"
#include "render_states.h"
#include "Renderer.h"
#include <cmath>



bool Smoke::Prepare()
{
    particles.resize(MAX_PARTICLES);

    for (unsigned int i = 0; i < MAX_PARTICLES; i++)
    {
        particles[i].active = false;
    }

    emitter.position = Vector3D(0.0f, 0.0f, 10.0f);

    emitter.spawnRate = 20.0f;
    emitter.particleLifetime = 3.0f;
    emitter.particleSpeed = 0.5f;

    emitter.spawnAccumulator = 0.0f;

    // Vertex buffer
    D3D11_BUFFER_DESC vertexBufferDesc = {};
    vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    vertexBufferDesc.ByteWidth = sizeof(SMOKE_VERTEX) * MAX_PARTICLES * 4;
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(Device->CreateBuffer(&vertexBufferDesc, nullptr, &vertexBuffer)))
    {
        return false;
    }

    // Generate quad indices
    unsigned int indices[MAX_PARTICLES * 6];

    for (unsigned int i = 0; i < MAX_PARTICLES; i++)
    {
        unsigned int vertex = i * 4;
        unsigned int index = i * 6;

        indices[index + 0] = vertex + 0;
        indices[index + 1] = vertex + 1;
        indices[index + 2] = vertex + 2;

        indices[index + 3] = vertex + 0;
        indices[index + 4] = vertex + 2;
        indices[index + 5] = vertex + 3;
    }

    // Index buffer
    D3D11_BUFFER_DESC indexBufferDesc = {};
    indexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    indexBufferDesc.ByteWidth = sizeof(unsigned int) * MAX_PARTICLES * 6;
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    indexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(Device->CreateBuffer(&indexBufferDesc, nullptr, &indexBuffer)))
    {
        return false;
    }

    if (!CreateSmokeTexture())
        return false;

    if (!CreateSmokeSampler())
        return false;

    if (!CreateBlendState())
        return false;

    if (!CreateDepthStencilState())
        return false;

    if (!CreateRasterizerState())
        return false;
        
    return true;
}



bool Smoke::CreateSmokeSampler()
{
    D3D11_SAMPLER_DESC samplerDesc = {};

    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;

    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;

    samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;

    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    HRESULT hr = Device->CreateSamplerState(
        &samplerDesc,
        &smokeSampler
    );

    return SUCCEEDED(hr);
}

bool Smoke::CreateSmokeTexture()
{
    const unsigned int textureSize = 128;

    unsigned char pixels[textureSize * textureSize];

    for (unsigned int y = 0; y < textureSize; y++)
    {
        for (unsigned int x = 0; x < textureSize; x++)
        {
            float u = (x + 0.5f) / textureSize * 2.0f - 1.0f;
            float v = (y + 0.5f) / textureSize * 2.0f - 1.0f;

            float distance = sqrtf(u * u + v * v);

            float alpha = 1.0f - distance;

            if (alpha < 0.0f)
                alpha = 0.0f;

            alpha *= alpha;

            pixels[y * textureSize + x] =
                (unsigned char)(alpha * 255.0f);
        }
    }

    D3D11_TEXTURE2D_DESC textureDesc = {};

    textureDesc.Width = textureSize;
    textureDesc.Height = textureSize;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R8_UNORM;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_IMMUTABLE;
    textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA textureData = {};
    textureData.pSysMem = pixels;
    textureData.SysMemPitch = textureSize;

    ID3D11Texture2D* texture = nullptr;

    if (FAILED(Device->CreateTexture2D(
        &textureDesc,
        &textureData,
        &texture)))
    {
        return false;
    }

    HRESULT hr = Device->CreateShaderResourceView(
        texture,
        nullptr,
        &smokeTextureSRV
    );

    texture->Release();

    if (FAILED(hr))
        return false;

    return true;
}

void Smoke::GenerateBillboardVertices(const Vector3D& cameraRight, const Vector3D& cameraUp, SMOKE_VERTEX* vertices, unsigned int& vertexCount, unsigned int* indices, unsigned int& indexCount)
{
    vertexCount = 0;
    indexCount = 0;

    for (unsigned int i = 0; i < particles.size(); i++)
    {
        SMOKE_PARTICLE& particle = particles[i];

        if (!particle.active)
            continue;

        Vector3D right = cameraRight * (particle.size * 0.5f);
        Vector3D up = cameraUp * (particle.size * 0.5f);

        Vector3D corners[4];

        corners[0] = particle.position - right + up;
        corners[1] = particle.position + right + up;
        corners[2] = particle.position + right - up;
        corners[3] = particle.position - right - up;

        float texCoords[4][2] =
        {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        for (unsigned int j = 0; j < 4; j++)
        {
            vertices[vertexCount].position[0] = corners[j].x;
            vertices[vertexCount].position[1] = corners[j].y;
            vertices[vertexCount].position[2] = corners[j].z;

            vertices[vertexCount].texCoords[0] = texCoords[j][0];
            vertices[vertexCount].texCoords[1] = texCoords[j][1];

            vertices[vertexCount].opacity = particle.opacity;

            vertexCount++;
        }

        unsigned int baseVertex = vertexCount - 4;

        indices[indexCount++] = baseVertex + 0;
        indices[indexCount++] = baseVertex + 1;
        indices[indexCount++] = baseVertex + 2;

        indices[indexCount++] = baseVertex + 0;
        indices[indexCount++] = baseVertex + 2;
        indices[indexCount++] = baseVertex + 3;
    }
}

void Smoke::SpawnParticle()
{
    for (unsigned int i = 0; i < particles.size(); i++)
    {
        if (!particles[i].active)
        {
            particles[i].position = emitter.position;

            float randomX = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
            float randomZ = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;

            particles[i].velocity = Vector3D(
                randomX * 0.15f,
                emitter.particleSpeed,
                randomZ * 0.15f
            );

            particles[i].lifetime = emitter.particleLifetime;
            particles[i].maxLifetime = emitter.particleLifetime;

            particles[i].size = 0.2f;
            particles[i].opacity = 1.0f;

            particles[i].active = true;

            return;
        }
    }
}

bool Smoke::CreateBlendState()
{
    D3D11_BLEND_DESC blendDesc = {};

    blendDesc.RenderTarget[0].BlendEnable = TRUE;

    blendDesc.RenderTarget[0].SrcBlend =
        D3D11_BLEND_SRC_ALPHA;

    blendDesc.RenderTarget[0].DestBlend =
        D3D11_BLEND_INV_SRC_ALPHA;

    blendDesc.RenderTarget[0].BlendOp =
        D3D11_BLEND_OP_ADD;

    blendDesc.RenderTarget[0].SrcBlendAlpha =
        D3D11_BLEND_ONE;

    blendDesc.RenderTarget[0].DestBlendAlpha =
        D3D11_BLEND_INV_SRC_ALPHA;

    blendDesc.RenderTarget[0].BlendOpAlpha =
        D3D11_BLEND_OP_ADD;

    blendDesc.RenderTarget[0].RenderTargetWriteMask =
        D3D11_COLOR_WRITE_ENABLE_ALL;

    return SUCCEEDED(Device->CreateBlendState(
        &blendDesc,
        &blendState
    ));
}

bool Smoke::CreateDepthStencilState()
{
    D3D11_DEPTH_STENCIL_DESC depthDesc = {};

    depthDesc.DepthEnable = TRUE;

    // Test against existing scene depth.
    depthDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

    // Smoke must not write depth.
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;

    depthDesc.StencilEnable = FALSE;

    HRESULT hr = Device->CreateDepthStencilState(
        &depthDesc,
        &depthStencilState
    );

    return SUCCEEDED(hr);
}

bool Smoke::CreateRasterizerState()
{
    D3D11_RASTERIZER_DESC rasterizerDesc = {};

    rasterizerDesc.FillMode = D3D11_FILL_SOLID;
    rasterizerDesc.CullMode = D3D11_CULL_NONE;

    rasterizerDesc.FrontCounterClockwise = FALSE;

    rasterizerDesc.DepthBias = 0;
    rasterizerDesc.DepthBiasClamp = 0.0f;
    rasterizerDesc.SlopeScaledDepthBias = 0.0f;

    rasterizerDesc.DepthClipEnable = TRUE;
    rasterizerDesc.ScissorEnable = FALSE;
    rasterizerDesc.MultisampleEnable = FALSE;
    rasterizerDesc.AntialiasedLineEnable = FALSE;

    return SUCCEEDED(Device->CreateRasterizerState(
        &rasterizerDesc,
        &rasterizerState
    ));
}

void Smoke::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}



void Smoke::Render(void)
{
    // Unbind shader resources to avoid RTV/SRV conflicts.


    Scene* scene = renderer->GetScene();

    Camera* camera = scene->GetCamera();



    // Camera vectors
    Vector3D cameraRight = camera->GetRight();

    Vector3D cameraUp    = camera->GetUp();


    // Temporary diagnostic emitter position

    emitter.position = camera->GetPosition() + camera->GetDirection() * 2.0f;


    // Generate billboard vertices

    SMOKE_VERTEX vertices[MAX_PARTICLES * 4];

    unsigned int indices[MAX_PARTICLES * 6];

    unsigned int vertexCount = 0;

    unsigned int indexCount = 0;

    GenerateBillboardVertices(cameraRight, cameraUp, vertices, vertexCount, indices, indexCount);


    // Upload vertices

    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    HRESULT hr = DeviceContext->Map(vertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    if (FAILED(hr))
    {

        return;
    }

    memcpy(mappedResource.pData, vertices, sizeof(SMOKE_VERTEX) * vertexCount);

    DeviceContext->Unmap(vertexBuffer, 0);



    // Upload indices

    hr = DeviceContext->Map(indexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource );

    if (FAILED(hr))
    {

        return;
    }

    memcpy(mappedResource.pData, indices, sizeof(unsigned int) * indexCount);

    DeviceContext->Unmap(indexBuffer, 0);


    // Render states

    float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    DeviceContext->OMSetBlendState(blendState, blendFactor, 0xffffffff);

    DeviceContext->OMSetDepthStencilState(depthStencilState, 0);

    DeviceContext->RSSetState(rasterizerState);


    // Shader

    ShaderManager* shaderManager = renderer->GetShaderManager();

    ShaderProgram* smokeShader = shaderManager->Get(SMOKE_SHADER);


    DeviceContext->IASetInputLayout(smokeShader->inputLayout);

    DeviceContext->VSSetShader(smokeShader->vertexShader, nullptr, 0);

    DeviceContext->PSSetShader(smokeShader->pixelShader, nullptr, 0);


    // Texture and sampler
    
    DeviceContext->PSSetShaderResources(0, 1, &smokeTextureSRV);

    DeviceContext->PSSetSamplers(0, 1, &smokeSampler);


    // Camera constant buffer

    ID3D11Buffer* cameraBuffer = camera->GetConstantBuffer();

    DeviceContext->VSSetConstantBuffers(0, 1, &cameraBuffer);


    // Vertex buffer

    UINT stride = sizeof(SMOKE_VERTEX);
    UINT offset = 0;

    DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

    // Index buffer

    DeviceContext->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R32_UINT, 0);

    DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);


    DeviceContext->DrawIndexed(indexCount, 0, 0);
}



void Smoke::Update(float deltaTime)
{
    // Spawn new particles
    emitter.spawnAccumulator += deltaTime * emitter.spawnRate;

    while (emitter.spawnAccumulator >= 1.0f)
    {
        SpawnParticle();
        emitter.spawnAccumulator -= 1.0f;
    }

    // Update existing particles
    for (unsigned int i = 0; i < particles.size(); i++)
    {
        SMOKE_PARTICLE& particle = particles[i];

        if (!particle.active)
            continue;

        // Update lifetime
        particle.lifetime -= deltaTime;

        if (particle.lifetime <= 0.0f)
        {
            particle.active = false;
            continue;
        }

        // Move particle
        particle.position += particle.velocity * deltaTime;

        float randomX = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
        float randomZ = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;

        particle.velocity.x += randomX * 0.02f * deltaTime;
        particle.velocity.z += randomZ * 0.02f * deltaTime;

        // Calculate normalized age
        float age = 1.0f -
            (particle.lifetime / particle.maxLifetime);

        // Increase particle size
        particle.size = 0.2f + (age * 0.6f);

        // Reduce particle opacity
        particle.opacity = 1.0f - age;
    }
}