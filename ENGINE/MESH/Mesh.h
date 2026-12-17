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

#ifndef MESH_H
#define MESH_H

#include <vector>
#include <d3d11.h>

#include "Structinfo.h"

class Mesh
{
private:
    std::vector<Group>          pGroups;
    std::vector<Materials>      pMaterials;
    std::vector<Texture*>       pTextures;

    std::vector<Vertex>         pVertices;
    std::vector<Vertex>         pNormals;
    std::vector<TexCoord>       pTexcoords;
    std::vector<Triangle>       pTriangles;

    std::vector<float>          sVertices;
    std::vector<float>          sNormals;
    std::vector<float>          sMaterials;
    std::vector<float>          sTexcoords;
    std::vector<float>          sAtlasTexcoords;
    std::vector<unsigned int>   sIndices;
    std::vector<float>          sTangents;

    ID3D11InputLayout*          inputLayout = nullptr;
    // ID3D11VertexShader*         vertexShader = nullptr;
    // ID3D11PixelShader*          pixelShader = nullptr;
    // ID3D11GeometryShader*       geometryShader = nullptr;

    int                         numVertices = 0;
    int                         numIndices = 0;

    ID3D11Buffer*               vertexBuffer = nullptr;
    ID3D11Buffer*               normalBuffer = nullptr;
    ID3D11Buffer*               indexBuffer = nullptr;
    ID3D11Buffer*               texcoordBuffer = nullptr;
    ID3D11Buffer*               tangentBuffer = nullptr;
    ID3D11Buffer*               colorBuffer = nullptr;
    ID3D11Buffer*               none = nullptr;

    BSphere                     bsphere;

    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float scale = 1.0f;

    float rotationAngleX = 0.0f;
    float rotationAngleY = 0.0f;
    float rotationAngleZ = 0.0f;

    int numInstances = 0;

    std::vector<Instance>       pInstances;

    unsigned int pAtlasWidth = 0;
    unsigned int pAtlasHeight = 0;
    unsigned int pAtlasTexture = 0;
    unsigned int pNumPixels = 0;
    unsigned int vao_pixels = 0;
    unsigned int vbo_pixels_position = 0;

    float                       AABB[6] = {};
    Vector4D                    mOriginalAABBCorners[8] = {};

    ID3D11RasterizerState*      rasterizerState = nullptr;
    ID3D11DepthStencilState*    depthStencilState = nullptr;
    ID3D11BlendState*           blendState = nullptr;

public:
    void Deallocate();

    // STL data: expose read-only access.
    const std::vector<Group>& GetGroups() const;
    const std::vector<Materials>& GetMaterials() const;
    const std::vector<Texture*>& GetTextures() const;

    const std::vector<Vertex>& GetVertices() const;
    const std::vector<Vertex>& GetNormals() const;
    const std::vector<TexCoord>& GetTexcoords() const;
    const std::vector<Triangle>& GetTriangles() const;

    const std::vector<float>& GetSerializedVertices() const;
    const std::vector<float>& GetSerializedNormals() const;
    const std::vector<float>& GetSerializedMaterials() const;
    const std::vector<float>& GetSerializedTexcoords() const;
    const std::vector<float>& GetAtlasTexcoords() const;
    const std::vector<unsigned int>& GetIndices() const;
    const std::vector<float>& GetTangents() const;

    // D3D resources.
    ID3D11InputLayout* GetInputLayout() const;
    ID3D11VertexShader* GetVertexShader() const;
    ID3D11PixelShader* GetPixelShader() const;
    ID3D11GeometryShader* GetGeometryShader() const;

    ID3D11Buffer* GetVertexBuffer() const;
    ID3D11Buffer* GetNormalBuffer() const;
    ID3D11Buffer* GetIndexBuffer() const;
    ID3D11Buffer* GetTexcoordBuffer() const;
    ID3D11Buffer* GetTangentBuffer() const;
    ID3D11Buffer* GetColorBuffer() const;
    ID3D11Buffer* GetNoneBuffer() const;

    ID3D11RasterizerState* GetRasterizerState() const;
    ID3D11DepthStencilState* GetDepthStencilState() const;
    ID3D11BlendState* GetBlendState() const;

    // Counts and bounds.
    int GetNumVertices() const;
    int GetNumIndices() const;
    const BSphere& GetBoundingSphere() const;

    // Transform values.
    float GetX() const;
    float GetY() const;
    float GetZ() const;
    float GetScale() const;
    float GetRotationAngleX() const;
    float GetRotationAngleY() const;
    float GetRotationAngleZ() const;

    // Instances and atlas data.
    int GetNumInstances() const;
    const std::vector<Instance>& GetInstances() const;
    unsigned int GetAtlasWidth() const;
    unsigned int GetAtlasHeight() const;
    unsigned int GetAtlasTexture() const;
    unsigned int GetNumPixels() const;
    unsigned int GetVaoPixels() const;
    unsigned int GetVboPixelsPosition() const;

    const float* GetAABB() const;
    const Vector4D* GetOriginalAABBCorners() const;


    void SetGroups(std::vector<Group> value);
    void SetMaterials(std::vector<Materials> value);
    void SetTextures(std::vector<Texture*> value);

    void SetVertices(std::vector<Vertex> value);
    void SetNormals(std::vector<Vertex> value);
    void SetTexcoords(std::vector<TexCoord> value);
    void SetTriangles(std::vector<Triangle> value);
    void SetTangents(std::vector<float> tangents);

    void SetSerializedMaterials(const std::vector<float>&);
    void SetSerializedVertices(const std::vector<float>&);
    void SetSerializedTexcoords(const std::vector<float>&);
    void SetSerializedNormals(const std::vector<float>&);
    void SetIndices(const std::vector<unsigned int>&);

    void SetNumVertices(unsigned int);
    void SetNumIndices(unsigned int);

    void SetVertexShader(ID3D11VertexShader*);
    void SetPixelShader(ID3D11PixelShader*);
    void SetInputLayout(ID3D11InputLayout*);

    void SetVertexBuffer(ID3D11Buffer*);
    void SetTexcoordBuffer(ID3D11Buffer*);
    void SetNormalBuffer(ID3D11Buffer*);
    void SetTangentBuffer(ID3D11Buffer*);
    void SetIndexBuffer(ID3D11Buffer*);

    void SetRasterizerState(ID3D11RasterizerState*);
    void SetDepthStencilState(ID3D11DepthStencilState*);
    void SetBlendState(ID3D11BlendState*);

    void SetX(float value);
    void SetY(float value);
    void SetZ(float value);
    void SetScale(float value);

    void SetRotationAngleX(float value);
    void SetRotationAngleY(float value);
    void SetRotationAngleZ(float value);

    void SetNumInstances(unsigned int count);
    void SetInstances(const std::vector<Instance>& instances);

};

#endif
