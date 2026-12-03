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

#include "MeshRenderer.h"
#include "Mesh.h"
#include "LoadShader.h"


bool MeshRenderer::PrepareToRender(Mesh *mesh)
{
    if (!mesh)
        return false;

    sortArrays(mesh);

    return createLayoutAndBuffers(mesh);
}

bool MeshRenderer::createLayoutAndBuffers(Mesh *mesh)
{
    if (!mesh)
    {
        std::cout << "createLayoutAndBuffers: mesh is null\n";
        return false;
    }

    if (!Device || !DeviceContext)
    {
        std::cout << "createLayoutAndBuffers: Device/context not initialized\n";
        return false;
    }

    const std::vector<float>& vertices = mesh->GetSerializedVertices();
    const std::vector<float>& texcoords = mesh->GetSerializedTexcoords();
    const std::vector<float>& normals = mesh->GetSerializedNormals();
    const std::vector<float>& tangents = mesh->GetTangents();
    const std::vector<unsigned int>& indices = mesh->GetIndices();

    if (vertices.empty() || texcoords.empty() || normals.empty() ||
        tangents.empty() || indices.empty())
        return false;

    ID3DBlob* vertexShaderCode = nullptr;
    ID3DBlob* pixelShaderCode = nullptr;
    ID3D11VertexShader* meshVertexShader = nullptr;
    ID3D11PixelShader* meshPixelShader = nullptr;
    ID3D11InputLayout* inputLayout = nullptr;

    if (!LoadShader::LoadVertexShader(
            "./media/shaders/gbuffer/gbuffer.vsh",
            &vertexShaderCode,
            &meshVertexShader))
        return false;

    if (!LoadShader::LoadPixelShader(
            "./media/shaders/gbuffer/gbuffer.fsh",
            &pixelShaderCode,
            &meshPixelShader))
    {
        if (vertexShaderCode) vertexShaderCode->Release();
        if (meshVertexShader) meshVertexShader->Release();
        return false;
    }

    D3D11_INPUT_ELEMENT_DESC inputElementDesc[4] = {};

    inputElementDesc[0].SemanticName = "POSITION";
    inputElementDesc[0].SemanticIndex = 0;
    inputElementDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    inputElementDesc[0].InputSlot = 0;
    inputElementDesc[0].AlignedByteOffset = 0;
    inputElementDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    inputElementDesc[0].InstanceDataStepRate = 0;

    inputElementDesc[1].SemanticName = "TEXCOORD";
    inputElementDesc[1].SemanticIndex = 0;
    inputElementDesc[1].Format = DXGI_FORMAT_R32G32_FLOAT;
    inputElementDesc[1].InputSlot = 1;
    inputElementDesc[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
    inputElementDesc[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    inputElementDesc[1].InstanceDataStepRate = 0;

    inputElementDesc[2].SemanticName = "NORMAL";
    inputElementDesc[2].SemanticIndex = 0;
    inputElementDesc[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    inputElementDesc[2].InputSlot = 2;
    inputElementDesc[2].AlignedByteOffset = 0;
    inputElementDesc[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    inputElementDesc[2].InstanceDataStepRate = 0;

    inputElementDesc[3].SemanticName = "TANGENT";
    inputElementDesc[3].SemanticIndex = 0;
    inputElementDesc[3].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    inputElementDesc[3].InputSlot = 3;
    inputElementDesc[3].AlignedByteOffset = 0;
    inputElementDesc[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
    inputElementDesc[3].InstanceDataStepRate = 0;

    if (Device->CreateInputLayout(
            inputElementDesc,
            _ARRAYSIZE(inputElementDesc),
            vertexShaderCode->GetBufferPointer(),
            vertexShaderCode->GetBufferSize(),
            &inputLayout) != S_OK)
    {
        vertexShaderCode->Release();
        pixelShaderCode->Release();
        meshVertexShader->Release();
        meshPixelShader->Release();
        return false;
    }

    vertexShaderCode->Release();
    pixelShaderCode->Release();



    ID3D11Buffer* vertexBuffer   = nullptr;
    ID3D11Buffer* texcoordBuffer = nullptr;
    ID3D11Buffer* normalBuffer   = nullptr;
    ID3D11Buffer* tangentBuffer  = nullptr;
    ID3D11Buffer* indexBuffer    = nullptr;

    auto createFloatBuffer = [this](const std::vector<float>& data, ID3D11Buffer** buffer) -> bool
    {
        if (data.empty())
            return false;

        D3D11_BUFFER_DESC desc = {};
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.ByteWidth = static_cast<UINT>(sizeof(float) * data.size());
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        if (Device->CreateBuffer(&desc, nullptr, buffer) != S_OK)
            return false;

        D3D11_MAPPED_SUBRESOURCE mapped = {};
        if (DeviceContext->Map(*buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped) != S_OK)
        {
            (*buffer)->Release();
            *buffer = nullptr;
            return false;
        }

        memcpy(mapped.pData, data.data(), sizeof(float) * data.size());
        DeviceContext->Unmap(*buffer, 0);
        return true;
    };

    if (!createFloatBuffer(vertices, &vertexBuffer) ||
        !createFloatBuffer(texcoords, &texcoordBuffer) ||
        !createFloatBuffer(normals, &normalBuffer) ||
        !createFloatBuffer(tangents, &tangentBuffer))
    {
        if (vertexBuffer) vertexBuffer->Release();
        if (texcoordBuffer) texcoordBuffer->Release();
        if (normalBuffer) normalBuffer->Release();
        if (tangentBuffer) tangentBuffer->Release();
        if (inputLayout) inputLayout->Release();
        if (meshVertexShader) meshVertexShader->Release();
        if (meshPixelShader) meshPixelShader->Release();
        return false;
    }

    D3D11_BUFFER_DESC indexDesc = {};
    indexDesc.Usage = D3D11_USAGE_DYNAMIC;
    indexDesc.ByteWidth = static_cast<UINT>(sizeof(unsigned int) * indices.size());
    indexDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
    indexDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (Device->CreateBuffer(&indexDesc, nullptr, &indexBuffer) != S_OK)
        return false;

    D3D11_MAPPED_SUBRESOURCE mappedIndices = {};
    if (DeviceContext->Map(indexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedIndices) != S_OK)
    {
        indexBuffer->Release();
        return false;
    }

    memcpy(mappedIndices.pData, indices.data(), sizeof(unsigned int) * indices.size());
    DeviceContext->Unmap(indexBuffer, 0);

    D3D11_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.CullMode = D3D11_CULL_NONE;
    rasterDesc.FrontCounterClockwise = TRUE;
    rasterDesc.ScissorEnable = FALSE;
    rasterDesc.MultisampleEnable = FALSE;

    ID3D11RasterizerState* rasterizerState = nullptr;
    if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState) != S_OK)
        return false;

    D3D11_DEPTH_STENCIL_DESC depthDesc = {};
    depthDesc.DepthEnable = TRUE;
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    depthDesc.StencilEnable = FALSE;
    depthDesc.StencilReadMask = D3D11_DEFAULT_STENCIL_READ_MASK;
    depthDesc.StencilWriteMask = D3D11_DEFAULT_STENCIL_WRITE_MASK;
    depthDesc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;
    depthDesc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_INCR_SAT;
    depthDesc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_INCR_SAT;
    depthDesc.FrontFace.StencilFunc = D3D11_COMPARISON_ALWAYS;
    depthDesc.BackFace = depthDesc.FrontFace;

    ID3D11DepthStencilState* depthStencilState = nullptr;
    if (Device->CreateDepthStencilState(&depthDesc, &depthStencilState) != S_OK)
        return false;

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    blendDesc.RenderTarget[0].BlendEnable = FALSE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    ID3D11BlendState* blendState = nullptr;
    if (Device->CreateBlendState(&blendDesc, &blendState) != S_OK)
        return false;

    mesh->SetVertexShader(meshVertexShader);
    mesh->SetPixelShader(meshPixelShader);
    mesh->SetInputLayout(inputLayout);
    mesh->SetVertexBuffer(vertexBuffer);
    mesh->SetTexcoordBuffer(texcoordBuffer);
    mesh->SetNormalBuffer(normalBuffer);
    mesh->SetTangentBuffer(tangentBuffer);
    mesh->SetIndexBuffer(indexBuffer);
    mesh->SetRasterizerState(rasterizerState);
    mesh->SetDepthStencilState(depthStencilState);
    mesh->SetBlendState(blendState);

    return true;
}


void MeshRenderer::sortArrays(Mesh* mesh)
{
    if (mesh == nullptr)
    {
        std::cout << "sortArrays: mesh is null" << std::endl;
        return;
    }

    const std::vector<Group>& groups = mesh->GetGroups();
    const std::vector<Materials>& materials = mesh->GetMaterials();
    const std::vector<Triangle>& triangles = mesh->GetTriangles();
    const std::vector<Vertex>& vertices = mesh->GetVertices();
    const std::vector<Vertex>& normals = mesh->GetNormals();
    const std::vector<TexCoord>& texcoords = mesh->GetTexcoords();

    std::vector<float> serializedMaterials;
    std::vector<float> serializedVertices;
    std::vector<float> serializedTexcoords;
    std::vector<float> serializedNormals;
    std::vector<float> serializedTangents;
    std::vector<unsigned int> serializedIndices;

    // Count triangles that belong to the scene's subgroups.
    size_t totalTriangleCount = 0;

    for (const Group& group : groups)
    {
        for (const auto& subGroup : group.subGroup)
            totalTriangleCount += subGroup.triangles.size();
    }

    const size_t maxRenderVertices = totalTriangleCount * 3;

    serializedMaterials.reserve(maxRenderVertices * 4);
    serializedVertices.reserve(maxRenderVertices * 3);
    serializedTexcoords.reserve(maxRenderVertices * 2);
    serializedNormals.reserve(maxRenderVertices * 3);
    serializedTangents.reserve(maxRenderVertices * 4);
    serializedIndices.reserve(maxRenderVertices);

    // These three accumulators deliberately retain the behavior of the
    // GenerateTanegnts() method that was tested and confirmed by the user.
    vertex pVertex0 = {};
    vertex pVertex1 = {};
    vertex pVertex2 = {};

    float edge1[3] = {};
    float edge2[3] = {};
    float texEdge1[2] = {};
    float texEdge2[2] = {};
    float tangent[3] = {};
    float bitangent[3] = {};

    float det = 0.0f;
    float nDotT = 0.0f;
    float bDotB = 0.0f;
    float tangentLength = 0.0f;

    unsigned int index = 0;

    // Finalize one copied tangent vertex. This is equivalent to the old
    // post-processing loop, but lets us serialize it immediately and avoid
    // storing a separate tangentVertices array.
    auto appendTangent = [&](const vertex& sourceVertex)
    {
        vertex currentVertex = sourceVertex;

        nDotT =
            currentVertex.normal[0] * currentVertex.tangent[0] +
            currentVertex.normal[1] * currentVertex.tangent[1] +
            currentVertex.normal[2] * currentVertex.tangent[2];

        currentVertex.tangent[0] -= currentVertex.normal[0] * nDotT;
        currentVertex.tangent[1] -= currentVertex.normal[1] * nDotT;
        currentVertex.tangent[2] -= currentVertex.normal[2] * nDotT;

        tangentLength =
            sqrtf(
                currentVertex.tangent[0] * currentVertex.tangent[0] +
                currentVertex.tangent[1] * currentVertex.tangent[1] +
                currentVertex.tangent[2] * currentVertex.tangent[2]);

        if (tangentLength > 1e-6f)
        {
            tangentLength = 1.0f / tangentLength;

            currentVertex.tangent[0] *= tangentLength;
            currentVertex.tangent[1] *= tangentLength;
            currentVertex.tangent[2] *= tangentLength;
        }

        bitangent[0] =
            (currentVertex.normal[1] * currentVertex.tangent[2]) -
            (currentVertex.normal[2] * currentVertex.tangent[1]);

        bitangent[1] =
            (currentVertex.normal[2] * currentVertex.tangent[0]) -
            (currentVertex.normal[0] * currentVertex.tangent[2]);

        bitangent[2] =
            (currentVertex.normal[0] * currentVertex.tangent[1]) -
            (currentVertex.normal[1] * currentVertex.tangent[0]);

        bDotB =
            bitangent[0] * currentVertex.bitangent[0] +
            bitangent[1] * currentVertex.bitangent[1] +
            bitangent[2] * currentVertex.bitangent[2];

        currentVertex.tangent[3] = (bDotB < 0.0f) ? 1.0f : -1.0f;

        serializedTangents.push_back(currentVertex.tangent[0]);
        serializedTangents.push_back(currentVertex.tangent[1]);
        serializedTangents.push_back(currentVertex.tangent[2]);
        serializedTangents.push_back(currentVertex.tangent[3]);
    };

    // One traversal prepares render arrays and calculates triangle tangents.
    for (const Group& currentGroup : groups)
    {
        for (const auto& subGroup : currentGroup.subGroup)
        {
            if (materials.empty())
                return;

            if (subGroup.materialIndex >= materials.size())
                continue;

            const Materials& currentMaterial =
                materials[subGroup.materialIndex];

            for (unsigned int triangleIndex : subGroup.triangles)
            {
                if (triangleIndex >= triangles.size())
                    continue;

                const Triangle& triangle = triangles[triangleIndex];

                const unsigned int positionIndices[3] =
                {
                    triangle.vIndices[0],
                    triangle.vIndices[1],
                    triangle.vIndices[2]
                };

                const unsigned int texcoordIndices[3] =
                {
                    triangle.vtIndices[0],
                    triangle.vtIndices[1],
                    triangle.vtIndices[2]
                };

                const unsigned int normalIndices[3] =
                {
                    triangle.vnIndices[0],
                    triangle.vnIndices[1],
                    triangle.vnIndices[2]
                };

                bool validTriangle = true;

                for (int corner = 0; corner < 3; ++corner)
                {
                    if (positionIndices[corner] >= vertices.size() ||
                        texcoordIndices[corner] >= texcoords.size() ||
                        normalIndices[corner] >= normals.size())
                    {
                        validTriangle = false;
                        break;
                    }
                }

                if (!validTriangle)
                    continue;

                // Append material, position, UV, normal and index arrays
                // in exactly the same corner order as the existing sortArrays.
                for (int corner = 0; corner < 3; ++corner)
                {
                    const Vertex& position = vertices[positionIndices[corner]];
                    const TexCoord& texcoord = texcoords[texcoordIndices[corner]];
                    const Vertex& normal = normals[normalIndices[corner]];

                    serializedMaterials.push_back(currentMaterial.diffuse[0]);
                    serializedMaterials.push_back(currentMaterial.diffuse[1]);
                    serializedMaterials.push_back(currentMaterial.diffuse[2]);
                    serializedMaterials.push_back(1.0f);

                    serializedVertices.push_back(position.x);
                    serializedVertices.push_back(position.y);
                    serializedVertices.push_back(position.z);

                    serializedIndices.push_back(index++);

                    serializedTexcoords.push_back(texcoord.x);
                    serializedTexcoords.push_back(texcoord.y);

                    serializedNormals.push_back(normal.x);
                    serializedNormals.push_back(normal.y);
                    serializedNormals.push_back(normal.z);
                }

                // Populate the three tangent calculation vertices.
                // Keep their tangent/bitangent accumulators intact between
                // triangles to preserve the confirmed previous output.
                pVertex0.position[0] = vertices[positionIndices[0]].x;
                pVertex0.position[1] = vertices[positionIndices[0]].y;
                pVertex0.position[2] = vertices[positionIndices[0]].z;

                pVertex0.normal[0] = normals[normalIndices[0]].x;
                pVertex0.normal[1] = normals[normalIndices[0]].y;
                pVertex0.normal[2] = normals[normalIndices[0]].z;

                pVertex0.texCoord[0] = texcoords[texcoordIndices[0]].x;
                pVertex0.texCoord[1] = texcoords[texcoordIndices[0]].y;

                pVertex1.position[0] = vertices[positionIndices[1]].x;
                pVertex1.position[1] = vertices[positionIndices[1]].y;
                pVertex1.position[2] = vertices[positionIndices[1]].z;

                pVertex1.normal[0] = normals[normalIndices[1]].x;
                pVertex1.normal[1] = normals[normalIndices[1]].y;
                pVertex1.normal[2] = normals[normalIndices[1]].z;

                pVertex1.texCoord[0] = texcoords[texcoordIndices[1]].x;
                pVertex1.texCoord[1] = texcoords[texcoordIndices[1]].y;

                pVertex2.position[0] = vertices[positionIndices[2]].x;
                pVertex2.position[1] = vertices[positionIndices[2]].y;
                pVertex2.position[2] = vertices[positionIndices[2]].z;

                pVertex2.normal[0] = normals[normalIndices[2]].x;
                pVertex2.normal[1] = normals[normalIndices[2]].y;
                pVertex2.normal[2] = normals[normalIndices[2]].z;

                pVertex2.texCoord[0] = texcoords[texcoordIndices[2]].x;
                pVertex2.texCoord[1] = texcoords[texcoordIndices[2]].y;

                // Calculate triangle face tangent and bitangent.
                edge1[0] = pVertex1.position[0] - pVertex0.position[0];
                edge1[1] = pVertex1.position[1] - pVertex0.position[1];
                edge1[2] = pVertex1.position[2] - pVertex0.position[2];

                edge2[0] = pVertex2.position[0] - pVertex0.position[0];
                edge2[1] = pVertex2.position[1] - pVertex0.position[1];
                edge2[2] = pVertex2.position[2] - pVertex0.position[2];

                texEdge1[0] = pVertex1.texCoord[0] - pVertex0.texCoord[0];
                texEdge1[1] = pVertex1.texCoord[1] - pVertex0.texCoord[1];

                texEdge2[0] = pVertex2.texCoord[0] - pVertex0.texCoord[0];
                texEdge2[1] = pVertex2.texCoord[1] - pVertex0.texCoord[1];

                det = texEdge1[0] * texEdge2[1] -
                      texEdge2[0] * texEdge1[1];

                if (fabsf(det) < 1e-6f)
                {
                    tangent[0] = 1.0f;
                    tangent[1] = 0.0f;
                    tangent[2] = 0.0f;

                    bitangent[0] = 0.0f;
                    bitangent[1] = 1.0f;
                    bitangent[2] = 0.0f;
                }
                else
                {
                    det = 1.0f / det;

                    tangent[0] =
                        (texEdge2[1] * edge1[0] -
                         texEdge1[1] * edge2[0]) * det;

                    tangent[1] =
                        (texEdge2[1] * edge1[1] -
                         texEdge1[1] * edge2[1]) * det;

                    tangent[2] =
                        (texEdge2[1] * edge1[2] -
                         texEdge1[1] * edge2[2]) * det;

                    bitangent[0] =
                        (-texEdge2[0] * edge1[0] +
                          texEdge1[0] * edge2[0]) * det;

                    bitangent[1] =
                        (-texEdge2[0] * edge1[1] +
                          texEdge1[0] * edge2[1]) * det;

                    bitangent[2] =
                        (-texEdge2[0] * edge1[2] +
                          texEdge1[0] * edge2[2]) * det;
                }

                // Preserve the tested cumulative tangent behavior.
                for (int axis = 0; axis < 3; ++axis)
                {
                    pVertex0.tangent[axis] += tangent[axis];
                    pVertex0.bitangent[axis] += bitangent[axis];

                    pVertex1.tangent[axis] += tangent[axis];
                    pVertex1.bitangent[axis] += bitangent[axis];

                    pVertex2.tangent[axis] += tangent[axis];
                    pVertex2.bitangent[axis] += bitangent[axis];
                }

                // These are copies, just as they were when pushed into the
                // old tangent vertex buffer. Finalize each copy immediately.
                appendTangent(pVertex0);
                appendTangent(pVertex1);
                appendTangent(pVertex2);
            }
        }
    }

    // Store all prepared render data in Mesh.
    mesh->SetSerializedMaterials(std::move(serializedMaterials));
    mesh->SetSerializedVertices(std::move(serializedVertices));
    mesh->SetSerializedTexcoords(std::move(serializedTexcoords));
    mesh->SetSerializedNormals(std::move(serializedNormals));
    mesh->SetTangents(std::move(serializedTangents));
    mesh->SetIndices(std::move(serializedIndices));

    mesh->SetNumVertices(static_cast<unsigned int>(serializedVertices.size()));
    mesh->SetNumIndices(static_cast<unsigned int>(serializedIndices.size()));
}



void MeshRenderer::Deallocate()
{

}