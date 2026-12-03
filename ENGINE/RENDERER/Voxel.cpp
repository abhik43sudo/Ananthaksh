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

#include "Voxel.h"
#include "stdafx.h"
#include "Structinfo.h"
#include "Renderer.h"

void Voxel::UpdateGrid(int gridType)
{
	if (!renderer)
    return;

		if (gridType != FINE_GRID && gridType != COARSE_GRID)
		{
			throw std::runtime_error("UpdateGrid: Invalid gridType");
		}

		// Calculate Center Of Grid

			if (gridHalfExtents[gridType] <= 0.0f)
			{
				throw std::runtime_error("UpdateGrid: gridHalfExtents must be > 0");
			}


			Vector3D tmpGridPosition;
			
			Scene *scene = renderer->GetScene();

			if (!scene)
				return;
			
			Camera *camera = scene->GetCamera();
			
			if (gridType == FINE_GRID)
			{
				tmpGridPosition = camera->GetPosition() + (camera->GetDirection() * 0.5f * gridHalfExtents[FINE_GRID]);
			}
			else
			{
				tmpGridPosition = camera->GetPosition() + (camera->GetDirection() * (gridHalfExtents[COARSE_GRID] - 0.5f * gridHalfExtents[COARSE_GRID]));
			}

			gridPositions[gridType].Set(tmpGridPosition);


		// Snap To Grid
		// Calculate Center Of Grid That Is Snapped To The Grid-Cell Extents

			Vector3D tmpSnappedGridPosition;
			tmpSnappedGridPosition = tmpGridPosition;
			tmpSnappedGridPosition *= gridCellSizes.GetElements()[gridType * 2 + 1];
			tmpSnappedGridPosition.Floor();
			tmpSnappedGridPosition *= gridCellSizes.GetElements()[gridType * 2];
			snappedGridPositions[gridType].Set(tmpSnappedGridPosition);


		// Build View-Proj Matrices

			// back to front
			{
				Vector3D translate = -tmpSnappedGridPosition - Vector3D(0.0f, 0.0f, gridHalfExtents[gridType]);
				Matrix4x4 gridTransMatrix;
				gridTransMatrix.SetTranslation(translate);
				gridViewProjMatrices[gridType * 3] = gridProjMatrices[gridType] * gridTransMatrix;
			}

			// right to left
			{
				Vector3D translate = -tmpSnappedGridPosition - Vector3D(gridHalfExtents[gridType], 0.0f, 0.0f);
				Matrix4x4 gridTransMatrix;
				gridTransMatrix.SetTranslation(translate);
				Matrix4x4 gridXRotMatrix;
				gridXRotMatrix.SetRotation(Vector3D(0.0f, 1.0f, 0.0f), 90.0f);
				Matrix4x4 gridViewMatrix;
				gridViewMatrix = gridXRotMatrix * gridTransMatrix;
				gridViewProjMatrices[gridType * 3 + 1] = gridProjMatrices[gridType] * gridViewMatrix;
			}

			// top to down
			{
				Vector3D translate = -tmpSnappedGridPosition - Vector3D(0.0f, gridHalfExtents[gridType], 0.0f);
				Matrix4x4 gridTransMatrix;
				gridTransMatrix.SetTranslation(translate);
				Matrix4x4 gridYRotMatrix;
				gridYRotMatrix.SetRotation(Vector3D(1.0f, 0.0f, 0.0f), 90.0f);
				Matrix4x4 gridViewMatrix;
				gridViewMatrix = gridYRotMatrix * gridTransMatrix;
				gridViewProjMatrices[gridType * 3 + 2] = gridProjMatrices[gridType] * gridViewMatrix;
			}


		// Upload Constant Buffer

			D3D11_MAPPED_SUBRESOURCE MappedResource;

			if (DeviceContext->Map(uniformBuffer_Grid, 0, D3D11_MAP_WRITE_DISCARD, 0, &MappedResource) != S_OK)
			{
				throw std::runtime_error("UpdateGrid: Failed to map uniformBuffer_Grid");
			}

			VOXEL_CBUFFER *constantBuffer = (VOXEL_CBUFFER *)MappedResource.pData;
			constantBuffer->gridViewProjMatrices[0] = gridViewProjMatrices[0];
			constantBuffer->gridViewProjMatrices[1] = gridViewProjMatrices[1];
			constantBuffer->gridViewProjMatrices[2] = gridViewProjMatrices[2];
			constantBuffer->gridViewProjMatrices[3] = gridViewProjMatrices[3];
			constantBuffer->gridViewProjMatrices[4] = gridViewProjMatrices[4];
			constantBuffer->gridViewProjMatrices[5] = gridViewProjMatrices[5];
			constantBuffer->gridCellSizes 			= gridCellSizes;
			constantBuffer->gridPositions[0] 		= gridPositions[0];
			constantBuffer->gridPositions[1] 		= gridPositions[1];
			constantBuffer->snappedGridPositions[0] = snappedGridPositions[0];
			constantBuffer->snappedGridPositions[1] = snappedGridPositions[1];

			DeviceContext->Unmap(uniformBuffer_Grid, 0);

	
	// debug
	// std::cout << std::endl;
	// std::cout << "-------------------------" << std::endl;
	// std::cout << "Direction - Update Grid ---------------" << std::endl;
	// std::cout << "-------------------------" << std::endl;
	// std::cout << "x - " << direction_Camera.x << std::endl;
	// std::cout << "y - " << direction_Camera.y << std::endl;
	// std::cout << "z - " << direction_Camera.z << std::endl;
	// std::cout << "-------------------------" << std::endl;
}

void Voxel::UpdateVoxelGrid(void)
{
	// update data for each grid
	for (int i = 0; i < 2; i++)
		UpdateGrid(i);
}

bool Voxel::PreparePipeline()
{
	try
	{
		// commonly used objects
		{
			// define and set the constant buffer
			D3D11_BUFFER_DESC bd;
			ZeroMemory(&bd, sizeof(D3D11_BUFFER_DESC));
			bd.Usage = D3D11_USAGE_DYNAMIC;
			bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
			bd.ByteWidth = sizeof(VOXEL_CBUFFER);
			bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
			if (Device->CreateBuffer(&bd, nullptr, &uniformBuffer_Grid) != S_OK)
				return false;

			gridHalfExtents[FINE_GRID] = 1000.0f;
			gridHalfExtents[COARSE_GRID] = 1600.0f;

			gridCellSizes.x = gridHalfExtents[FINE_GRID] / 16.0f;
			gridCellSizes.y = 1.0f / gridCellSizes.x;
			gridCellSizes.z = gridHalfExtents[COARSE_GRID] / 16.0f;
			gridCellSizes.w = 1.0f / gridCellSizes.z;

			// for generating the voxel-grids, the scene geometry is rendered with orthographic projection
			for (int i = 0; i < 2; i++)
			{
				gridProjMatrices[i].SetOrtho(-gridHalfExtents[i], gridHalfExtents[i], -gridHalfExtents[i], gridHalfExtents[i], 0.0f, 2.0f * gridHalfExtents[i]);
			}
		}

		// objects used for generating the voxel-grids

		{
			// states

			D3D11_RASTERIZER_DESC rasterDesc;
			ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
			rasterDesc.FillMode = D3D11_FILL_SOLID;
			rasterDesc.CullMode = D3D11_CULL_NONE;
			rasterDesc.FrontCounterClockwise = TRUE;
			rasterDesc.ScissorEnable = false;
			rasterDesc.MultisampleEnable = false;
			if (Device->CreateRasterizerState(&rasterDesc, &ratserizerState_Grid) != S_OK)
			{
				throw std::runtime_error("CreateRasterizerState(voxelGrid) failed");
			}

			D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
			ZeroMemory(&depthStencilDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
			depthStencilDesc.DepthEnable = false;
			depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) false;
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
			if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_Grid) != S_OK)
			{
				throw std::runtime_error("CreateDepthStencilState(voxelGrid) failed");
			}

			D3D11_BLEND_DESC blendStateDesc;
			ZeroMemory(&blendStateDesc, sizeof(D3D11_BLEND_DESC));
			blendStateDesc.AlphaToCoverageEnable = FALSE;
			blendStateDesc.IndependentBlendEnable = FALSE;
			blendStateDesc.RenderTarget[0].BlendEnable = false;
			blendStateDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].RenderTargetWriteMask = 0;
			if (Device->CreateBlendState(&blendStateDesc, &blendState_Grid) != S_OK)
			{
				throw std::runtime_error("CreateBlendState(voxelGrid) failed");
			}

			// viewport

			viewport_GridRT.TopLeftX = 0.0f;
			viewport_GridRT.TopLeftY = 0.0f;
			viewport_GridRT.Width = (float)64;
			viewport_GridRT.Height = (float)64;
			viewport_GridRT.MinDepth = 0.0f;
			viewport_GridRT.MaxDepth = 1.0f;

			// render target view - like FBO

			ID3D11Resource *gridRTFBOTexture = nullptr;

			// create texture renderable
			D3D11_TEXTURE2D_DESC textureDesc;
			ZeroMemory(&textureDesc, sizeof(textureDesc));
			textureDesc.Width = 64;
			textureDesc.Height = 64;
			textureDesc.ArraySize = 1;
			textureDesc.Format = (DXGI_FORMAT)TEX_FORMAT_RGB8;
			textureDesc.SampleDesc.Count = 1;
			textureDesc.SampleDesc.Quality = 0;
			textureDesc.Usage = D3D11_USAGE_DEFAULT;
			textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
			textureDesc.CPUAccessFlags = 0;
			textureDesc.MiscFlags = 0;
			if (Device->CreateTexture2D(&textureDesc, nullptr, (ID3D11Texture2D **)&gridRTFBOTexture) != S_OK)
			{
				throw std::runtime_error("CreateTexture2D(gridRT) failed");
			}

			// shader resource view

			ID3D11ShaderResourceView *gridRTShaderResourceView;

			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
			srvDesc.Format = textureDesc.Format;
			srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;
			srvDesc.Texture2D.MostDetailedMip = 0;
			if (Device->CreateShaderResourceView(gridRTFBOTexture, &srvDesc, &gridRTShaderResourceView) != S_OK)
			{
				throw std::runtime_error("CreateShaderResourceView(gridRT) failed");
			}

			if (Device->CreateRenderTargetView(gridRTFBOTexture, nullptr, &renderTargetViews_GridRT) != S_OK)
			{
				throw std::runtime_error("CreateRenderTargetView(gridRT) failed");
			}



			// structured buffer

			{

				// fine grid

				D3D11_BUFFER_DESC bufferDesc;
				bufferDesc.ByteWidth = 6 * sizeof(float) * 32 * 32 * 32;
				bufferDesc.Usage = D3D11_USAGE_DEFAULT;
				bufferDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
				bufferDesc.CPUAccessFlags = 0;
				bufferDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
				bufferDesc.StructureByteStride = 6 * sizeof(float);
				if (Device->CreateBuffer(&bufferDesc, nullptr, &structuredBuffer_FineGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateBuffer Fine Grid"));
				}

				D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc;
				uavDesc.Format = DXGI_FORMAT_UNKNOWN;
				uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
				uavDesc.Buffer.FirstElement = 0;
				uavDesc.Buffer.Flags = 0;
				uavDesc.Buffer.NumElements = 32 * 32 * 32;
				if (Device->CreateUnorderedAccessView(structuredBuffer_FineGrid, &uavDesc, &unorderedAccessView_FineGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateUAV Fine Grid"));
				}

				ZeroMemory(&srvDesc, sizeof(srvDesc));
				srvDesc.Format = DXGI_FORMAT_UNKNOWN;
				srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
				srvDesc.Buffer.ElementOffset = 0;
				srvDesc.Buffer.ElementWidth = 32 * 32 * 32;
				if (Device->CreateShaderResourceView(structuredBuffer_FineGrid, &srvDesc, &shaderResourceView_FineGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateSRV Fine Grid"));
				}

				// coarse grid

				ZeroMemory(&bufferDesc, sizeof(bufferDesc));
				bufferDesc.ByteWidth = 6 * sizeof(float) * 32 * 32 * 32;
				bufferDesc.Usage = D3D11_USAGE_DEFAULT;
				bufferDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
				bufferDesc.CPUAccessFlags = 0;
				bufferDesc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
				bufferDesc.StructureByteStride = 6 * sizeof(float);
				if (Device->CreateBuffer(&bufferDesc, nullptr, &structuredBuffer_CoarseGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateBuffer Coarse Grid"));
				}

				ZeroMemory(&uavDesc, sizeof(uavDesc));
				uavDesc.Format = DXGI_FORMAT_UNKNOWN;
				uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
				uavDesc.Buffer.FirstElement = 0;
				uavDesc.Buffer.Flags = 0;
				uavDesc.Buffer.NumElements = 32 * 32 * 32;
				if (Device->CreateUnorderedAccessView(structuredBuffer_CoarseGrid, &uavDesc, &unorderedAccessView_CoarseGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateUAV Coarse Grid"));
				}

				ZeroMemory(&srvDesc, sizeof(srvDesc));
				srvDesc.Format = DXGI_FORMAT_UNKNOWN;
				srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
				srvDesc.Buffer.ElementOffset = 0;
				srvDesc.Buffer.ElementWidth = 32 * 32 * 32;
				if (Device->CreateShaderResourceView(structuredBuffer_CoarseGrid, &srvDesc, &shaderResourceView_CoarseGrid) != S_OK)
				{
					throw std::runtime_error(std::string("CreateSRV Coarse Grid"));
				}
			}
		}

		// Voxel Vis States
		{
			// Non Cull RS
			D3D11_RASTERIZER_DESC rasterDesc;
			ZeroMemory(&rasterDesc, sizeof(D3D11_RASTERIZER_DESC));
			rasterDesc.FillMode = D3D11_FILL_SOLID;
			rasterDesc.CullMode = D3D11_CULL_NONE;
			rasterDesc.FrontCounterClockwise = TRUE;
			rasterDesc.ScissorEnable = false;
			rasterDesc.MultisampleEnable = false;
			if (Device->CreateRasterizerState(&rasterDesc, &rasterizerState_Vis) != S_OK)
			{
				throw std::runtime_error("CreateRasterizerState(voxelVis) failed");
			}

			// depth
			D3D11_DEPTH_STENCIL_DESC depthStencilDesc;
			depthStencilDesc.DepthEnable = false;
			depthStencilDesc.DepthWriteMask = (D3D11_DEPTH_WRITE_MASK) false;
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
			if (Device->CreateDepthStencilState(&depthStencilDesc, &depthStencilState_Vis) != S_OK)
			{
				throw std::runtime_error("CreateDepthStencilState(voxelVis) failed");
			}

			// blend
			D3D11_BLEND_DESC blendStateDesc;
			ZeroMemory(&blendStateDesc, sizeof(D3D11_BLEND_DESC));
			blendStateDesc.AlphaToCoverageEnable = FALSE;
			blendStateDesc.IndependentBlendEnable = FALSE;
			blendStateDesc.RenderTarget[0].BlendEnable = false;
			blendStateDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
			blendStateDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
			blendStateDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
			if (Device->CreateBlendState(&blendStateDesc, &blendState_Vis) != S_OK)
			{
				throw std::runtime_error("CreateBlendState(voxelVis) failed");
			}


		}
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << '\n';
		std::cout << "PrepareVoxelGrid ERROR:" << std::endl;
		std::cout << e.what() << std::endl;
	}

	UpdateVoxelGrid();

	return true;
}


void Voxel::RenderSceneObjects(Scene* scene)
{

		
		if (!scene)
			return;

		for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
		{
			SceneObject *object = scene->GetObject(i);

			if (!object)
				continue;

			Mesh *sceneMesh = object->GetMesh();

			if (!sceneMesh->GetVertexBuffer() || !sceneMesh->GetIndexBuffer())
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

			ID3D11Buffer *vertexBuffer = sceneMesh->GetVertexBuffer();

			DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

			if (sceneMesh->GetTexcoordBuffer())
			{
				stride = sizeof(float) * 2;
				offset = 0;

				ID3D11Buffer *texcoordBuffer = sceneMesh->GetTexcoordBuffer();

				DeviceContext->IASetVertexBuffers(1, 1, &texcoordBuffer, &stride, &offset);
			}

			if (sceneMesh->GetNormalBuffer())
			{
				stride = sizeof(float) * 3;
				offset = 0;

				ID3D11Buffer *normalBuffer = sceneMesh->GetNormalBuffer();

				DeviceContext->IASetVertexBuffers(2, 1, &normalBuffer, &stride, &offset);
			}

			if (sceneMesh->GetTangentBuffer())
			{
				stride = sizeof(float) * 4;
				offset = 0;

				ID3D11Buffer *tangentBuffer = sceneMesh->GetTangentBuffer();

				DeviceContext->IASetVertexBuffers(3, 1, &tangentBuffer, &stride, &offset);
			}

			DeviceContext->IASetIndexBuffer(sceneMesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);

			DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

			const std::vector<Group>& groups 		= sceneMesh->GetGroups();

			const std::vector<Materials>& materials = sceneMesh->GetMaterials();

			const std::vector<Texture*>& textures 	= sceneMesh->GetTextures();

			for (unsigned int g = 0; g < groups.size(); g++)
			{
				const Group& currentGroup = groups.at(g);

				for (unsigned int j = 0; j < currentGroup.subGroup.size(); j++)
				{
					const auto& subGroup = currentGroup.subGroup.at(j);

					if (materials.empty())
						continue;

					Materials currentMaterial = materials.at(0);

					if (subGroup.materialIndex < materials.size())
					{
						currentMaterial = materials.at(subGroup.materialIndex);
					}

					if (currentMaterial.has_map_Kd)
					{
						if (currentMaterial.index_map_Kd < textures.size())
						{
							Texture* texture = textures.at(currentMaterial.index_map_Kd);

							if (texture)
							{
								DeviceContext->VSSetShaderResources(COLOR_TEX_BP,  1, &texture->shaderResourceView);

								DeviceContext->PSSetShaderResources( COLOR_TEX_BP, 1, &texture->shaderResourceView);

								DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);

								DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);
							}
						}
					}

					DeviceContext->IASetPrimitiveTopology((D3D11_PRIMITIVE_TOPOLOGY)TRIANGLES_PRIMITIVE);

					UINT indexCount = (UINT)subGroup.triangles.size() * 3;

					UINT startIndexLocation = subGroup.stride * 3;

					DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
				}
			}
		}
}

void Voxel::FillVoxelFineGrid()
{

	if (!renderer)
    return;

		if (!ratserizerState_Grid || !depthStencilState_Grid || !blendState_Grid)
            throw std::runtime_error("Voxel grid states not initialized");

        if (!unorderedAccessView_FineGrid)
            throw std::runtime_error("Fine grid UAV is nullptr");

        if (!renderTargetViews_GridRT)
            throw std::runtime_error("Grid render target view is nullptr");

        if (!uniformBuffer_Grid)
            throw std::runtime_error("Voxel grid constant buffer is nullptr");


		// states

		DeviceContext->RSSetState(ratserizerState_Grid);
		DeviceContext->OMSetDepthStencilState(depthStencilState_Grid, 0);
		DeviceContext->OMSetBlendState(blendState_Grid, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


		// render target

		DeviceContext->RSSetViewports(1, &viewport_GridRT);


		// structured buffers

		ID3D11UnorderedAccessView *sbUnorderedAccessViews = unorderedAccessView_FineGrid;

		DeviceContext->OMSetRenderTargetsAndUnorderedAccessViews(
			1, // rtConfigDesc.numColorBuffers,
			//&gridRT->renderTargetViews[0], //surface.renderTarget->renderTargetViews[rtConfigDesc.firstColorBufferIndex],
			&renderTargetViews_GridRT,
			false, // gridRT->depthStencilView,
			1,	   // rtConfigDesc.numColorBuffers,
			1,	   // rtConfigDesc.numStructuredBuffers,
			&sbUnorderedAccessViews,
			nullptr);

		DeviceContext->ClearRenderTargetView(renderTargetViews_GridRT, CLEAR_COLOR);

		if (depthStencilState_Grid)
		{
			DeviceContext->ClearDepthStencilView(false, 3, CLEAR_DEPTH, CLEAR_STENCIL);
		}

		// shader

		ShaderManager* shaderManager = renderer->GetShaderManager();

		if (!shaderManager)
    	return;

		ShaderProgram* fineGridShader = shaderManager->Get(VOXEL_FINE_GRID_SHADER);

			
		DeviceContext->VSSetShader(fineGridShader->vertexShader, 		nullptr, 0);

		DeviceContext->GSSetShader(fineGridShader->geometryShader, 		nullptr, 0);

		DeviceContext->PSSetShader(fineGridShader->pixelShader, 		nullptr, 0);


		// custom  buffers

		DeviceContext->VSSetConstantBuffers(0, 1, &uniformBuffer_Grid);
		
		DeviceContext->GSSetConstantBuffers(0, 1, &uniformBuffer_Grid);
		
		DeviceContext->PSSetConstantBuffers(0, 1, &uniformBuffer_Grid);

		
		Scene *scene = renderer->GetScene();

		RenderSceneObjects(scene);


		// 	for (unsigned int g = 0; g < sceneMesh->pGroups.size(); g++)
		// 	{
		// 		Group currentGroup = sceneMesh->pGroups.at(g);
				
		// 		Materials currentMaterial = sceneMesh->pMaterials.at(0);

		// 		for (unsigned int j = 0; j < currentGroup.subGroup.size(); j++)
		// 		{
		// 			if (currentGroup.subGroup.at(j).materialIndex < sceneMesh->pMaterials.size())
		// 			{
		// 				currentMaterial = sceneMesh->pMaterials.at(currentGroup.subGroup.at(j).materialIndex);
		// 			}

		// 			if (currentMaterial.has_map_Kd)
		// 			{
		// 				DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &sceneMesh->pTextures.at(currentMaterial.index_map_Kd)->shaderResourceView);

		// 				DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &sceneMesh->pTextures.at(currentMaterial.index_map_Kd)->shaderResourceView);

		// 				DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &sceneMesh->pTextures.at(currentMaterial.index_map_Kd)->sampler->sampler);

		// 				DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &sceneMesh->pTextures.at(currentMaterial.index_map_Kd)->sampler->sampler);
		// 			}

		// 			DeviceContext->IASetPrimitiveTopology((D3D11_PRIMITIVE_TOPOLOGY)TRIANGLES_PRIMITIVE);

		// 			UINT indexCount = currentGroup.subGroup.at(j).triangles.size() * 3;
		// 			UINT startIndexLocation = currentGroup.subGroup.at(j).stride * 3;

		// 			DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
		// 		}
		// 	}
		// }

		// unbind resources

        ID3D11ShaderResourceView* nullSRV[16] = {};
        int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

		DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
		DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
		DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

void Voxel::FillVoxelCoarseGrid()
{
	if (!renderer)
		return;
	try
	{

		if (!ratserizerState_Grid || !depthStencilState_Grid || !blendState_Grid)
            throw std::runtime_error("Voxel grid states not initialized");

        if (!unorderedAccessView_FineGrid)
            throw std::runtime_error("Fine grid UAV is nullptr");

        if (!renderTargetViews_GridRT)
            throw std::runtime_error("Grid render target view is nullptr");

        if (!uniformBuffer_Grid)
            throw std::runtime_error("Voxel grid constant buffer is nullptr");


		// states

		DeviceContext->RSSetState(ratserizerState_Grid);
		DeviceContext->OMSetDepthStencilState(depthStencilState_Grid, 0);
		DeviceContext->OMSetBlendState(blendState_Grid, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


		// render target

		DeviceContext->RSSetViewports(1, &viewport_GridRT);

		
		// structured buffer
		
		ID3D11UnorderedAccessView *sbUnorderedAccessViews = unorderedAccessView_CoarseGrid;

		DeviceContext->OMSetRenderTargetsAndUnorderedAccessViews(
			1, // rtConfigDesc.numColorBuffers,
			//&gridRT->renderTargetViews[0], //surface.renderTarget->renderTargetViews[rtConfigDesc.firstColorBufferIndex],
			&renderTargetViews_GridRT,
			false, // gridRT->depthStencilView,
			1,	   // rtConfigDesc.numColorBuffers,
			1,	   // rtConfigDesc.numStructuredBuffers,
			&sbUnorderedAccessViews,
			nullptr);

		DeviceContext->ClearRenderTargetView(renderTargetViews_GridRT, CLEAR_COLOR);

		if (depthStencilState_Grid)
		{
			DeviceContext->ClearDepthStencilView(false, 3, CLEAR_DEPTH, CLEAR_STENCIL);
		}


		// shader

		ShaderManager* shaderManager = renderer->GetShaderManager();

		if (!shaderManager)
    	return;

		ShaderProgram* coarseGridShader = shaderManager->Get(VOXEL_COARSE_GRID_SHADER);

		DeviceContext->VSSetShader(coarseGridShader->vertexShader, 	 nullptr, 0);

		DeviceContext->GSSetShader(coarseGridShader->geometryShader, nullptr, 0);

		DeviceContext->PSSetShader(coarseGridShader->pixelShader, 	 nullptr, 0);


		// custom buffers

		DeviceContext->VSSetConstantBuffers(0, 1, &uniformBuffer_Grid);
		DeviceContext->GSSetConstantBuffers(0, 1, &uniformBuffer_Grid);
		DeviceContext->PSSetConstantBuffers(0, 1, &uniformBuffer_Grid);



		Scene *scene = renderer->GetScene();

		RenderSceneObjects(scene);
		

		// unbind resources

        ID3D11ShaderResourceView* nullSRV[16] = {};
        int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

		DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
		DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
		DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << '\n';
		std::cout << e.what() << std::endl;
	}
}

void Voxel::VisualizeVoxelGrid()
{
	// code
	if (!renderer)
    return;

    if (!uniformBuffer_Grid) return;




    RenderTarget* renderTarget = renderer->GetGBuffer()->GetRenderTarget();
    if (!renderTarget) return;


	// states

	DeviceContext->RSSetState(rasterizerState_Vis);
	DeviceContext->OMSetDepthStencilState(depthStencilState_Vis, 0);
	DeviceContext->OMSetBlendState(blendState_Vis, Color(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);


	// render target

	DeviceContext->RSSetViewports(1, &renderTarget->viewport);
	DeviceContext->OMSetRenderTargets(1, &renderTarget->renderTargetViews[0], renderTarget->depthStencilView);
	

	// input layout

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

	ShaderProgram* voxelVisShader = shaderManager->Get(VOXEL_VIS_SHADER);

	DeviceContext->VSSetShader(voxelVisShader->vertexShader, 	nullptr, 0);

	DeviceContext->GSSetShader(voxelVisShader->geometryShader,  nullptr, 0);

	DeviceContext->PSSetShader(voxelVisShader->pixelShader, 	nullptr, 0);



	// shader params

	Scene *scene = renderer->GetScene();

	if (!scene)
		return;
		
	Camera *camera = scene->GetCamera();

	ID3D11Buffer *buffer = camera->GetConstantBuffer();

	DeviceContext->VSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->GSSetConstantBuffers(0, 1, &buffer);
	DeviceContext->PSSetConstantBuffers(0, 1, &buffer);

	DeviceContext->VSSetConstantBuffers(1, 1, &uniformBuffer_Grid);
	DeviceContext->GSSetConstantBuffers(1, 1, &uniformBuffer_Grid);
	DeviceContext->PSSetConstantBuffers(1, 1, &uniformBuffer_Grid);


	// fine grid

	// set custom structured buffers

	if (shaderResourceView_FineGrid)
	{
		DeviceContext->VSSetShaderResources(9, 1, &shaderResourceView_FineGrid);
		DeviceContext->GSSetShaderResources(9, 1, &shaderResourceView_FineGrid);
		DeviceContext->PSSetShaderResources(9, 1, &shaderResourceView_FineGrid);
	}

	if (shaderResourceView_CoarseGrid)
	{
		DeviceContext->VSSetShaderResources(10, 1, &shaderResourceView_CoarseGrid);
		DeviceContext->GSSetShaderResources(10, 1, &shaderResourceView_CoarseGrid);
		DeviceContext->PSSetShaderResources(10, 1, &shaderResourceView_CoarseGrid);
	}


	// normal texture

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

	// draw

	DeviceContext->Draw(2, 0);

	// unbind

    ID3D11ShaderResourceView* nullSRV[16] = {};
    DeviceContext->VSSetShaderResources(0, 16, nullSRV);
    DeviceContext->GSSetShaderResources(0, 16, nullSRV);
    DeviceContext->PSSetShaderResources(0, 16, nullSRV);
}


D3D11_VIEWPORT *Voxel::GetViewport()
{
    return &viewport_GridRT;
}

ID3D11RenderTargetView *Voxel::GetRenderTargetView() const
{
    return renderTargetViews_GridRT;
}

ID3D11RasterizerState *Voxel::GetRasterizerStateVis() const
{
    return rasterizerState_Vis;
}

ID3D11DepthStencilState *Voxel::GetDepthStencilStateVis() const
{
    return depthStencilState_Vis;
}

ID3D11BlendState *Voxel::GetBlendStateVis() const
{
    return blendState_Vis;
}

float *Voxel::GetGridHalfExtents()
{
    return gridHalfExtents;
}

Matrix4x4 *Voxel::GetGridViewProjMatrices()
{
    return gridViewProjMatrices;
}

Vector4D *Voxel::GetGridCellSizes()
{
    return &gridCellSizes;
}

Vector4D *Voxel::GetGridPositions()
{
    return gridPositions;
}

Vector4D *Voxel::GetSnappedGridPositions()
{
    return snappedGridPositions;
}

Matrix4x4 *Voxel::GetGridProjMatrices()
{
    return gridProjMatrices;
}



ID3D11Buffer *Voxel::GetUniformBufferGrid() const
{
    return uniformBuffer_Grid;
}

ID3D11Buffer *Voxel::GetStructuredBufferFineGrid() const
{
    return structuredBuffer_FineGrid;
}

ID3D11UnorderedAccessView *Voxel::GetUnorderedAccessViewFineGrid() const
{
    return unorderedAccessView_FineGrid;
}

ID3D11ShaderResourceView *Voxel::GetShaderResourceViewFineGrid() const
{
    return shaderResourceView_FineGrid;
}

ID3D11Buffer *Voxel::GetStructuredBufferCoarseGrid() const
{
    return structuredBuffer_CoarseGrid;
}

ID3D11UnorderedAccessView *Voxel::GetUnorderedAccessViewCoarseGrid() const
{
    return unorderedAccessView_CoarseGrid;
}

ID3D11ShaderResourceView *Voxel::GetShaderResourceViewCoarseGrid() const
{
    return shaderResourceView_CoarseGrid;
}

ID3D11RasterizerState *Voxel::GetRasterizerStateGrid() const
{
    return ratserizerState_Grid;
}

ID3D11DepthStencilState *Voxel::GetDepthStencilStateGrid() const
{
    return depthStencilState_Grid;
}

ID3D11BlendState *Voxel::GetBlendStateGrid() const
{
    return blendState_Grid;
}

void Voxel::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void Voxel::Deallocate()
{
    if (uniformBuffer_Grid)
    {
        uniformBuffer_Grid->Release();
        uniformBuffer_Grid = nullptr;
    }

    if (structuredBuffer_FineGrid)
    {
        structuredBuffer_FineGrid->Release();
        structuredBuffer_FineGrid = nullptr;
    }

    if (unorderedAccessView_FineGrid)
    {
        unorderedAccessView_FineGrid->Release();
        unorderedAccessView_FineGrid = nullptr;
    }

    if (shaderResourceView_FineGrid)
    {
        shaderResourceView_FineGrid->Release();
        shaderResourceView_FineGrid = nullptr;
    }

    if (structuredBuffer_CoarseGrid)
    {
        structuredBuffer_CoarseGrid->Release();
        structuredBuffer_CoarseGrid = nullptr;
    }

    if (unorderedAccessView_CoarseGrid)
    {
        unorderedAccessView_CoarseGrid->Release();
        unorderedAccessView_CoarseGrid = nullptr;
    }

    if (shaderResourceView_CoarseGrid)
    {
        shaderResourceView_CoarseGrid->Release();
        shaderResourceView_CoarseGrid = nullptr;
    }

    if (renderTargetViews_GridRT)
    {
        renderTargetViews_GridRT->Release();
        renderTargetViews_GridRT = nullptr;
    }


    if (ratserizerState_Grid)
    {
        ratserizerState_Grid->Release();
        ratserizerState_Grid = nullptr;
    }

    if (depthStencilState_Grid)
    {
        depthStencilState_Grid->Release();
        depthStencilState_Grid = nullptr;
    }

    if (blendState_Grid)
    {
        blendState_Grid->Release();
        blendState_Grid = nullptr;
    }

    if (rasterizerState_Vis)
    {
        rasterizerState_Vis->Release();
        rasterizerState_Vis = nullptr;
    }

    if (depthStencilState_Vis)
    {
        depthStencilState_Vis->Release();
        depthStencilState_Vis = nullptr;
    }

    if (blendState_Vis)
    {
        blendState_Vis->Release();
        blendState_Vis = nullptr;
    }
}