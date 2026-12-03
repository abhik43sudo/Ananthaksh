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


#pragma once

#include <vector>
#include "Vector3D.h"
#include "Vector2D.h"

class Renderer;

struct SMOKE_PARTICLE
{
    Vector3D position;
    Vector3D velocity;

    float lifetime;
    float maxLifetime;

    float size;
    float opacity;

    bool active;
};

struct SMOKE_EMITTER
{
    Vector3D position;

    float spawnRate;
    float particleLifetime;
    float particleSpeed;

    float spawnAccumulator;
};

struct SMOKE_VERTEX
{
    float position[3];
    float texCoords[2];
    float opacity;
};

class Smoke
{
private:

    Renderer *renderer = nullptr;

    static const unsigned int MAX_PARTICLES = 200;

    SMOKE_EMITTER emitter;

    std::vector<SMOKE_PARTICLE> particles;

    void SpawnParticle();

    ID3D11Buffer* vertexBuffer = nullptr;
    ID3D11Buffer* indexBuffer = nullptr;

    unsigned int maxVertexCount = MAX_PARTICLES * 4;
    unsigned int maxIndexCount = MAX_PARTICLES * 6;

    ID3D11ShaderResourceView* smokeTextureSRV = nullptr;
    ID3D11SamplerState* smokeSampler = nullptr;

    bool CreateSmokeTexture();

    bool CreateSmokeSampler();

    ID3D11BlendState* blendState = nullptr;

    bool CreateBlendState();

    ID3D11DepthStencilState* depthStencilState = nullptr;

    bool CreateDepthStencilState();

    ID3D11RasterizerState* rasterizerState = nullptr;

    bool CreateRasterizerState();

public:

    void SetRenderer(Renderer* renderer);

    bool Prepare();
    void Update(float deltaTime);
    void Render();
    void Deallocate();

    void GenerateBillboardVertices(const Vector3D& cameraRight, const Vector3D& cameraUp, SMOKE_VERTEX* vertices, unsigned int& vertexCount, unsigned int* indices, unsigned int& indexCount);


};