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

#include "Mesh.h"

// STL data
const std::vector<Group>& Mesh::GetGroups() const { return pGroups; }
const std::vector<Materials>& Mesh::GetMaterials() const { return pMaterials; }
const std::vector<Texture*>& Mesh::GetTextures() const { return pTextures; }

const std::vector<Vertex>& Mesh::GetVertices() const { return pVertices; }
const std::vector<Vertex>& Mesh::GetNormals() const { return pNormals; }
const std::vector<TexCoord>& Mesh::GetTexcoords() const { return pTexcoords; }
const std::vector<Triangle>& Mesh::GetTriangles() const { return pTriangles; }

const std::vector<float>& Mesh::GetSerializedVertices() const { return sVertices; }
const std::vector<float>& Mesh::GetSerializedNormals() const { return sNormals; }
const std::vector<float>& Mesh::GetSerializedMaterials() const { return sMaterials; }
const std::vector<float>& Mesh::GetSerializedTexcoords() const { return sTexcoords; }
const std::vector<float>& Mesh::GetAtlasTexcoords() const { return sAtlasTexcoords; }
const std::vector<unsigned int>& Mesh::GetIndices() const { return sIndices; }
const std::vector<float>& Mesh::GetTangents() const { return sTangents; }

// D3D resources
ID3D11InputLayout* Mesh::GetInputLayout() const { return inputLayout; }
// ID3D11VertexShader* Mesh::GetVertexShader() const { return vertexShader; }
// ID3D11PixelShader* Mesh::GetPixelShader() const { return pixelShader; }
// ID3D11GeometryShader* Mesh::GetGeometryShader() const { return geometryShader; }

ID3D11Buffer* Mesh::GetVertexBuffer() const { return vertexBuffer; }
ID3D11Buffer* Mesh::GetNormalBuffer() const { return normalBuffer; }
ID3D11Buffer* Mesh::GetIndexBuffer() const { return indexBuffer; }
ID3D11Buffer* Mesh::GetTexcoordBuffer() const { return texcoordBuffer; }
ID3D11Buffer* Mesh::GetTangentBuffer() const { return tangentBuffer; }
ID3D11Buffer* Mesh::GetColorBuffer() const { return colorBuffer; }
ID3D11Buffer* Mesh::GetNoneBuffer() const { return none; }

ID3D11RasterizerState* Mesh::GetRasterizerState() const { return rasterizerState; }
ID3D11DepthStencilState* Mesh::GetDepthStencilState() const { return depthStencilState; }
ID3D11BlendState* Mesh::GetBlendState() const { return blendState; }

// Counts and bounds
int Mesh::GetNumVertices() const { return numVertices; }
int Mesh::GetNumIndices() const { return numIndices; }
const BSphere& Mesh::GetBoundingSphere() const { return bsphere; }

// Transform values
float Mesh::GetX() const { return X; }
float Mesh::GetY() const { return Y; }
float Mesh::GetZ() const { return Z; }
float Mesh::GetScale() const { return scale; }
float Mesh::GetRotationAngleX() const { return rotationAngleX; }
float Mesh::GetRotationAngleY() const { return rotationAngleY; }
float Mesh::GetRotationAngleZ() const { return rotationAngleZ; }

// Instances and atlas data
int Mesh::GetNumInstances() const { return numInstances; }
const std::vector<Instance>& Mesh::GetInstances() const { return pInstances; }
unsigned int Mesh::GetAtlasWidth() const { return pAtlasWidth; }
unsigned int Mesh::GetAtlasHeight() const { return pAtlasHeight; }
unsigned int Mesh::GetAtlasTexture() const { return pAtlasTexture; }
unsigned int Mesh::GetNumPixels() const { return pNumPixels; }
unsigned int Mesh::GetVaoPixels() const { return vao_pixels; }
unsigned int Mesh::GetVboPixelsPosition() const { return vbo_pixels_position; }

const float* Mesh::GetAABB() const { return AABB; }
const Vector4D* Mesh::GetOriginalAABBCorners() const { return mOriginalAABBCorners; }

// used std::mov

void Mesh::SetGroups(std::vector<Group> value)
{
    pGroups = std::move(value);
}

void Mesh::SetMaterials(std::vector<Materials> value)
{
    pMaterials = std::move(value);
}

void Mesh::SetTextures(std::vector<Texture*> value)
{
    pTextures = std::move(value);
}

void Mesh::SetVertices(std::vector<Vertex> value)
{
    pVertices = std::move(value);
}

void Mesh::SetNormals(std::vector<Vertex> value)
{
    pNormals = std::move(value);
}

void Mesh::SetTexcoords(std::vector<TexCoord> value)
{
    pTexcoords = std::move(value);
}

void Mesh::SetTriangles(std::vector<Triangle> value)
{
    pTriangles = std::move(value);
}

void Mesh::SetTangents(std::vector<float> tangents)
{
    sTangents = std::move(tangents);
}

// Serialized data
void Mesh::SetSerializedMaterials(const std::vector<float>& materials)
{
    sMaterials = materials;
}

void Mesh::SetSerializedVertices(const std::vector<float>& vertices)
{
    sVertices = vertices;
}

void Mesh::SetSerializedTexcoords(const std::vector<float>& texcoords)
{
    sTexcoords = texcoords;
}

void Mesh::SetSerializedNormals(const std::vector<float>& normals)
{
    sNormals = normals;
}

void Mesh::SetIndices(const std::vector<unsigned int>& indices)
{
    sIndices = indices;
}

// Counts
void Mesh::SetNumVertices(unsigned int count)
{
    numVertices = count;
}

void Mesh::SetNumIndices(unsigned int count)
{
    numIndices = count;
}

// Shaders
// void Mesh::SetVertexShader(ID3D11VertexShader* shader)
// {
//     vertexShader = shader;
// }

// void Mesh::SetPixelShader(ID3D11PixelShader* shader)
// {
//     pixelShader = shader;
// }

// Input layout
void Mesh::SetInputLayout(ID3D11InputLayout* layout)
{
    inputLayout = layout;
}

// Buffers
void Mesh::SetVertexBuffer(ID3D11Buffer* buffer)
{
    vertexBuffer = buffer;
}

void Mesh::SetTexcoordBuffer(ID3D11Buffer* buffer)
{
    texcoordBuffer = buffer;
}

void Mesh::SetNormalBuffer(ID3D11Buffer* buffer)
{
    normalBuffer = buffer;
}

void Mesh::SetTangentBuffer(ID3D11Buffer* buffer)
{
    tangentBuffer = buffer;
}

void Mesh::SetIndexBuffer(ID3D11Buffer* buffer)
{
    indexBuffer = buffer;
}

// States
void Mesh::SetRasterizerState(ID3D11RasterizerState* state)
{
    rasterizerState = state;
}

void Mesh::SetDepthStencilState(ID3D11DepthStencilState* state)
{
    depthStencilState = state;
}

void Mesh::SetBlendState(ID3D11BlendState* state)
{
    blendState = state;
}

// Transform
void Mesh::SetX(float value)
{
    X = value;
}

void Mesh::SetY(float value)
{
    Y = value;
}

void Mesh::SetZ(float value)
{
    Z = value;
}

void Mesh::SetScale(float value)
{
    scale = value;
}

void Mesh::SetRotationAngleX(float value)
{
    rotationAngleX = value;
}

void Mesh::SetRotationAngleY(float value)
{
    rotationAngleY = value;
}

void Mesh::SetRotationAngleZ(float value)
{
    rotationAngleZ = value;
}

// Instances
void Mesh::SetNumInstances(unsigned int count)
{
    numInstances = count;
}

void Mesh::SetInstances(const std::vector<Instance>& instances)
{
    pInstances = instances;
}

void Mesh::Deallocate()
{
    if (vertexBuffer) { vertexBuffer->Release(); vertexBuffer = nullptr; }
    if (normalBuffer) { normalBuffer->Release(); normalBuffer = nullptr; }
    if (indexBuffer) { indexBuffer->Release(); indexBuffer = nullptr; }
    if (texcoordBuffer) { texcoordBuffer->Release(); texcoordBuffer = nullptr; }
    if (tangentBuffer) { tangentBuffer->Release(); tangentBuffer = nullptr; }
    if (colorBuffer) { colorBuffer->Release(); colorBuffer = nullptr; }
    if (none) { none->Release(); none = nullptr; }

    if (inputLayout) { inputLayout->Release(); inputLayout = nullptr; }
    // if (vertexShader) { vertexShader->Release(); vertexShader = nullptr; }
    // if (pixelShader) { pixelShader->Release(); pixelShader = nullptr; }
    // if (geometryShader) { geometryShader->Release(); geometryShader = nullptr; }

    if (rasterizerState) { rasterizerState->Release(); rasterizerState = nullptr; }
    if (depthStencilState) { depthStencilState->Release(); depthStencilState = nullptr; }
    if (blendState) { blendState->Release(); blendState = nullptr; }

    for (Texture* texture : pTextures)
    {
        if (!texture)
            continue;

        if (texture->shaderResourceView)
        {
            texture->shaderResourceView->Release();
            texture->shaderResourceView = nullptr;
        }

        if (texture->texture)
        {
            texture->texture->Release();
            texture->texture = nullptr;
        }

        if (texture->unorderedAccessView)
        {
            texture->unorderedAccessView->Release();
            texture->unorderedAccessView = nullptr;
        }

        // Delete the wrapper, not the shared sampler state.
        delete texture->sampler;
        texture->sampler = nullptr;

        delete texture;
    }

    pTextures.clear();
}
