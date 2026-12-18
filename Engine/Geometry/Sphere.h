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


#ifndef SPHERE_H
#define SPHERE_H

#include "stdafx.h"
#include "LoadShader.h"
#include "Vector3D.h"
#include "Vector4D.h"

class Sphere
{
public:
    bool CreateUnitSphere();
    void Deallocate();

    ID3D11InputLayout* GetInputLayout() const;
    ID3D11VertexShader* GetVertexShader() const;
    ID3D11PixelShader* GetPixelShader() const;

    ID3D11Buffer* GetVertexBuffer() const;
    ID3D11Buffer* GetIndexBuffer() const;

    int GetNumVertices() const;
    int GetNumIndices() const;

private:
    ID3D11InputLayout* inputLayout = nullptr;
    ID3D11VertexShader* vertexShader = nullptr;
    ID3D11PixelShader* pixelShader = nullptr;

    int numVertices = 0;
    int numIndices = 0;

    ID3D11Buffer* vertexBuffer = nullptr;
    ID3D11Buffer* indexBuffer = nullptr;

    float* vertices = nullptr;
    int* indices = nullptr;
};

#endif
