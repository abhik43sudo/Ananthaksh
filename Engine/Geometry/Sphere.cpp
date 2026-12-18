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


#include "Sphere.h"

#include <new>
#include <stdexcept>
#include <iostream>
#include <cmath>

bool Sphere::CreateUnitSphere()
{

	Vector3D *sphereVertices = nullptr;
	int *sphereIndices = nullptr;

	ID3DBlob *pID3DBlob_VertexShaderCode = nullptr;
	ID3DBlob *pID3DBlob_PixelShaderCode = nullptr;

	try
	{
		int tesselation = 18;
		numVertices = 2 + (((tesselation / 2) - 2) * (tesselation / 2) * 4);
		numIndices = ((tesselation) * 6) + (((tesselation / 2) - 2) * (tesselation / 2) * 12);

		sphereVertices = new Vector3D[numVertices];
		sphereIndices = new int[numIndices];

		if (!sphereVertices || !sphereIndices)
			throw std::bad_alloc();

		// vertices

		int vertexIndex = 0;
		Vector3D vertex;
		Vector4D theta;

		sphereVertices[vertexIndex++].Set(0.0f, -1.0f, 0.0f);

		for (int i = 1; i < tesselation / 2 - 1; i++)
		{
			theta.x = ((i * TWOPI) / tesselation) - PIDIV2;
			float sinThetaX = sin(theta.x);
			float cosThetaX = cos(theta.x);
			theta.y = (((i + 1) * TWOPI) / tesselation) - PIDIV2;
			float sinThetaY = sin(theta.y);
			float cosThetaY = cos(theta.y);
			for (int j = 0; j < tesselation; j += 2)
			{
				theta.z = (j * TWOPI) / tesselation;
				float sinThetaZ = sin(theta.z);
				float cosThetaZ = cos(theta.z);
				theta.w = ((j + 1) * TWOPI) / tesselation;
				float sinThetaW = sin(theta.w);
				float cosThetaW = cos(theta.w);
				vertex.x = cosThetaX * cosThetaZ;
				vertex.y = sinThetaX;
				vertex.z = cosThetaX * sinThetaZ;
				sphereVertices[vertexIndex++] = vertex;
				vertex.x = cosThetaY * cosThetaZ;
				vertex.y = sinThetaY;
				vertex.z = cosThetaY * sinThetaZ;
				sphereVertices[vertexIndex++] = vertex;
				vertex.x = cosThetaY * cosThetaW;
				vertex.y = sinThetaY;
				vertex.z = cosThetaY * sinThetaW;
				sphereVertices[vertexIndex++] = vertex;
				vertex.x = cosThetaX * cosThetaW;
				vertex.y = sinThetaX;
				vertex.z = cosThetaX * sinThetaW;
				sphereVertices[vertexIndex++] = vertex;
			}
		}

		sphereVertices[vertexIndex++].Set(0.0f, 1.0f, 0.0f);

		// create indices

		// create lower cap indices
		int index = 0;
		vertexIndex = 1;

		for (int i = 0; i < tesselation; i++)
		{
			sphereIndices[index++] = 0;
			sphereIndices[index++] = vertexIndex;
			if ((i % 2) == 0)
				vertexIndex += 3;
			else
				vertexIndex += 1;
			sphereIndices[index++] = (i < (tesselation - 1)) ? vertexIndex : 1;
		}

		// create middle sphere indices
		vertexIndex = 1;

		for (int i = 1; i < tesselation / 2 - 1; i++)
		{
			int startIndex = vertexIndex;
			for (int j = 0; j < tesselation / 2; j++)
			{
				sphereIndices[index++] = vertexIndex++;
				sphereIndices[index++] = vertexIndex++;
				sphereIndices[index++] = vertexIndex;
				sphereIndices[index++] = vertexIndex++;
				sphereIndices[index++] = vertexIndex++;
				sphereIndices[index++] = vertexIndex - 4;
				int nextIndex = (j == (tesselation / 2 - 1)) ? startIndex : vertexIndex;
				sphereIndices[index++] = vertexIndex - 1;
				sphereIndices[index++] = vertexIndex - 2;
				sphereIndices[index++] = nextIndex + 1;
				sphereIndices[index++] = nextIndex + 1;
				sphereIndices[index++] = nextIndex;
				sphereIndices[index++] = vertexIndex - 1;
			}
		}

		// create upper cap indices
		int lastIndex = vertexIndex;
		vertexIndex -= 2;

		for (int i = 0; i < tesselation; i++)
		{
			sphereIndices[index++] = lastIndex;
			sphereIndices[index++] = vertexIndex;
			if ((i % 2) == 0)
				vertexIndex -= 1;
			else
				vertexIndex -= 3;
			sphereIndices[index++] = (i < (tesselation - 1)) ? vertexIndex : (lastIndex - 2);
		}

		// CPU Arrays

		vertices = new float[numVertices * 3];

		// vertices
		for (int i = 0, j = 0; i < numVertices; ++i)
		{

			vertices[j] = sphereVertices[i].x;
			vertices[j + 1] = sphereVertices[i].y;
			vertices[j + 2] = sphereVertices[i].z;

			j += 3;
		}

		indices = new int[numIndices];

		for (int i = 0; i < numIndices; i++)
		{
			// indices
			indices[i] = sphereIndices[i];
		}

		// buffers

		// vertex buffer

		D3D11_BUFFER_DESC vbDesc = {};
		vbDesc.Usage = D3D11_USAGE_DEFAULT;
		vbDesc.ByteWidth = sizeof(Vector3D) * numVertices;
		vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

		D3D11_SUBRESOURCE_DATA vbData = {};
		vbData.pSysMem = sphereVertices;

		if (Device->CreateBuffer(&vbDesc, &vbData, &vertexBuffer) != S_OK)
		{
			throw std::runtime_error("CreateBuffer(vertex) failed");
		}

		// DeviceContext->UpdateSubresource(vertexBuffer,0,nullptr,sphereVertices,0,0);

		// index buffer

		D3D11_BUFFER_DESC vbDesc1 = {};
		vbDesc1.Usage = D3D11_USAGE_DEFAULT;
		vbDesc1.ByteWidth = sizeof(int) * numIndices;
		vbDesc1.BindFlags = D3D11_BIND_INDEX_BUFFER;

		D3D11_SUBRESOURCE_DATA vbData1 = {};
		vbData1.pSysMem = sphereIndices;

		if (Device->CreateBuffer(&vbDesc1, &vbData1, &indexBuffer) != S_OK)
		{
			throw std::runtime_error("CreateBuffer(index) failed");
		}

		// DeviceContext->UpdateSubresource(indexBuffer,0,nullptr,sphereIndices,0,0);

		// shaders

		unsigned int vs = 0;
		unsigned int ps = 0;

		vs = LoadShader::LoadVertexShader("./media/shaders/sphere/baseT.vsh", &pID3DBlob_VertexShaderCode, &vertexShader);
		if (!vs)
		{
			throw std::runtime_error("Vertex shader load failed");
		}

		// input layout

		D3D11_INPUT_ELEMENT_DESC inputElementDesc[1] = {};
		inputElementDesc[0].SemanticName = "POSITION";
		inputElementDesc[0].SemanticIndex = 0;
		inputElementDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
		inputElementDesc[0].InputSlot = 0;
		inputElementDesc[0].AlignedByteOffset = 0;
		inputElementDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
		inputElementDesc[0].InstanceDataStepRate = 0;

		if (Device->CreateInputLayout(inputElementDesc, _ARRAYSIZE(inputElementDesc),
									  pID3DBlob_VertexShaderCode->GetBufferPointer(),
									  pID3DBlob_VertexShaderCode->GetBufferSize(),
									  &inputLayout) != S_OK)
		{
			throw std::runtime_error("CreateInputLayout failed");
		}

		// cleanup

		delete[] vertices;
		vertices = nullptr;
		delete[] indices;
		indices = nullptr;
		delete[] sphereVertices;
		sphereVertices = nullptr;
		delete[] sphereIndices;
		sphereIndices = nullptr;

		if (pID3DBlob_VertexShaderCode)
			pID3DBlob_VertexShaderCode->Release();
		if (pID3DBlob_PixelShaderCode)
			pID3DBlob_PixelShaderCode->Release();

		return true;
	}
	catch (const std::exception &e)
	{
		delete[] vertices;
		delete[] indices;
		delete[] sphereVertices;
		delete[] sphereIndices;

		if (pID3DBlob_VertexShaderCode)
			pID3DBlob_VertexShaderCode->Release();
		if (pID3DBlob_PixelShaderCode)
			pID3DBlob_PixelShaderCode->Release();

		std::cout << "Create Unit Spehere Failed" << std::endl;
		std::cerr << e.what() << '\n';
		std::cout << e.what() << std::endl;

		return false;
	}

}


void Sphere::Deallocate()
{
    if (inputLayout)
    {
        inputLayout->Release();
        inputLayout = nullptr;
    }

    if (vertexShader)
    {
        vertexShader->Release();
        vertexShader = nullptr;
    }

    if (pixelShader)
    {
        pixelShader->Release();
        pixelShader = nullptr;
    }

    if (vertexBuffer)
    {
        vertexBuffer->Release();
        vertexBuffer = nullptr;
    }

    if (indexBuffer)
    {
        indexBuffer->Release();
        indexBuffer = nullptr;
    }

    delete[] vertices;
    vertices = nullptr;

    delete[] indices;
    indices = nullptr;

    numVertices = 0;
    numIndices = 0;
}

ID3D11InputLayout* Sphere::GetInputLayout() const
{
    return inputLayout;
}

ID3D11VertexShader* Sphere::GetVertexShader() const
{
    return vertexShader;
}

ID3D11PixelShader* Sphere::GetPixelShader() const
{
    return pixelShader;
}

ID3D11Buffer* Sphere::GetVertexBuffer() const
{
    return vertexBuffer;
}

ID3D11Buffer* Sphere::GetIndexBuffer() const
{
    return indexBuffer;
}

int Sphere::GetNumVertices() const
{
    return numVertices;
}

int Sphere::GetNumIndices() const
{
    return numIndices;
}
