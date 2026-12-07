#include "stdafx.h"
#include "LampLight.h"
#include "Structinfo.h"
#include "Scene.h"
#include "Camera.h"
#include "Renderer.h"
#include <new>



// Prepare LampLight properties and GPU constant buffer.
bool LampLight::PrepareLampLight(
    const Vector3D& position,
    const Vector3D& ambient,
    const Vector3D& diffuse,
    const Vector3D& specular,
    float constant,
    float linear,
    float quadratic)
{
    if (!Device)
    {
        return false;
    }

    lightPosition = position;
    ambientLight = ambient;
    diffuseLight = diffuse;
    specularLight = specular;

    constantAtt = constant;
    linearAtt = linear;
    quadraticAtt = quadratic;

    if (constantBuffer)
    {
        constantBuffer->Release();
        constantBuffer = nullptr;
    }

    D3D11_BUFFER_DESC bufferDesc = {};
    bufferDesc.ByteWidth = sizeof(LAMP_LIGHT_CBUFFER);
    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = Device->CreateBuffer(&bufferDesc, nullptr, &constantBuffer);

    if (FAILED(hr))
    {
        return false;
    }

    UpdateLampLightConstantBuffer();

    return true;
}


// Upload LampLight properties to the GPU constant buffer.

void LampLight::UpdateLampLightConstantBuffer()
{
    if (!constantBuffer || !DeviceContext)
    {
        return;
    }

    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    HRESULT hr = DeviceContext->Map(constantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    if (FAILED(hr))
    {
        return;
    }

    LAMP_LIGHT_CBUFFER* bufferData = static_cast<LAMP_LIGHT_CBUFFER*>(mappedResource.pData);

    ZeroMemory(bufferData, sizeof(LAMP_LIGHT_CBUFFER));

    bufferData->lampLightCount = 1;

    bufferData->lampLight.ambientLight = ambientLight;

    bufferData->lampLight.constantAtt = constantAtt;

    bufferData->lampLight.diffuseLight = diffuseLight;

    bufferData->lampLight.linearAtt = linearAtt;

    bufferData->lampLight.specularLight = specularLight;

    bufferData->lampLight.quadraticAtt = quadraticAtt;

    bufferData->lampLight.lightPosition = lightPosition;

    bufferData->lampLight.padding = 0.0f;

    DeviceContext->Unmap(constantBuffer, 0);
}


// Prepare the separate LampLight HDR render target.

bool LampLight::PreparePipeline(int width, int height)
{
    if (!Device || width <= 0 || height <= 0)
        return false;

    DeallocateRenderTarget(lampLightRenderTarget);

    lampLightRenderTarget = new RenderTarget();
    if (!lampLightRenderTarget)
    {
        return false;
    }

    RenderTarget* target = lampLightRenderTarget;

    target->width = width;
    target->height = height;
    target->depth = 1;
    target->depthStencil = false;
    target->numColorBuffers = 1;
    target->clearMask = COLOR_CLEAR_BIT | DEPTH_CLEAR_BIT;;

    target->viewport.TopLeftX = 0.0f;
    target->viewport.TopLeftY = 0.0f;
    target->viewport.Width = static_cast<float>(width);
    target->viewport.Height = static_cast<float>(height);
    target->viewport.MinDepth = 0.0f;
    target->viewport.MaxDepth = 1.0f;

    target->frameBufferTextures = new Texture[1]();
    if (!target->frameBufferTextures)
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    target->renderTargetViews = new ID3D11RenderTargetView*[1]();
    if (!target->renderTargetViews)
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    // HDR texture: render-target and shader-resource binding.
    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = static_cast<UINT>(width);
    textureDesc.Height = static_cast<UINT>(height);
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    textureDesc.SampleDesc.Count = 1;
    textureDesc.SampleDesc.Quality = 0;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    ID3D11Texture2D* texture = nullptr;

    HRESULT hr = Device->CreateTexture2D(&textureDesc, nullptr, &texture);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);

        return false;
    }

    target->frameBufferTextures[0].texture = texture;

    // Separate depth-stencil texture

    target->depthStencilTexture = new Texture();

    if (!target->depthStencilTexture)
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = static_cast<UINT>(width);
    depthDesc.Height = static_cast<UINT>(height);
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    ID3D11Texture2D* depthTexture = nullptr;

    hr = Device->CreateTexture2D(&depthDesc, nullptr, &depthTexture);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    target->depthStencilTexture->texture = depthTexture;

    // Depth-stencil view

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format = depthDesc.Format;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;

    hr = Device->CreateDepthStencilView(depthTexture, &dsvDesc, &target->depthStencilView);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    // Shader-resource view.
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = textureDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    hr = Device->CreateShaderResourceView(
        texture,
        &srvDesc,
        &target->frameBufferTextures[0].shaderResourceView);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    // Render-target view.
    hr = Device->CreateRenderTargetView(
        texture,
        nullptr,
        &target->renderTargetViews[0]);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    // Linear-clamp sampler for sampling this texture in the composite pass.
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    samplerDesc.MipLODBias = 0.0f;
    samplerDesc.MaxAnisotropy = 1;
    samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    samplerDesc.MinLOD = 0.0f;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    hr = Device->CreateSamplerState(
        &samplerDesc,
        &target->frameBufferTextures[0].sampler);

    if (FAILED(hr))
    {
        DeallocateRenderTarget(lampLightRenderTarget);
        return false;
    }

    return true;
}


void LampLight::Resize(int width, int height)
{
    if (width <= 0 || height <= 0)
        return;

    PreparePipeline(width, height);
}


// Set LampLight position and refresh its constant buffer.

void LampLight::SetLampLightPosition(const Vector3D& position)
{
    lightPosition = position;

    UpdateLampLightConstantBuffer();
}


// Getters
Vector3D* LampLight::GetLampLightPosition()
{
    return &lightPosition;
}

const Vector3D& LampLight::GetAmbientLight() const
{
    return ambientLight;
}

const Vector3D& LampLight::GetDiffuseLight() const
{
    return diffuseLight;
}

const Vector3D& LampLight::GetSpecularLight() const
{
    return specularLight;
}

float LampLight::GetConstantAttenuation() const
{
    return constantAtt;
}

float LampLight::GetLinearAttenuation() const
{
    return linearAtt;
}

float LampLight::GetQuadraticAttenuation() const
{
    return quadraticAtt;
}


ID3D11Buffer* LampLight::GetConstantBuffer() const
{
    return constantBuffer;
}


Texture* LampLight::GetLampLightTexture()
{
    if (!lampLightRenderTarget ||
        !lampLightRenderTarget->frameBufferTextures ||
        lampLightRenderTarget->numColorBuffers < 1)
        return nullptr;

    return &lampLightRenderTarget->frameBufferTextures[0];
}


RenderTarget* LampLight::GetLampLightRenderTarget() const
{
    return lampLightRenderTarget;
}


// Release the resources owned by a render target.
void LampLight::DeallocateRenderTarget(RenderTarget*& renderTarget)
{
    if (!renderTarget)
        return;

    if (renderTarget->frameBufferTextures)
    {
        for (int i = 0; i < renderTarget->numColorBuffers; ++i)
        {
            Texture& texture = renderTarget->frameBufferTextures[i];

            if (texture.sampler)
            {
                texture.sampler->Release();
                texture.sampler = nullptr;
            }

            if (texture.shaderResourceView)
            {
                texture.shaderResourceView->Release();
                texture.shaderResourceView = nullptr;
            }

            if (texture.texture)
            {
                texture.texture->Release();
                texture.texture = nullptr;
            }
        }

        delete[] renderTarget->frameBufferTextures;
        renderTarget->frameBufferTextures = nullptr;
    }

    if (renderTarget->renderTargetViews)
    {
        for (int i = 0; i < renderTarget->numColorBuffers; ++i)
        {
            if (renderTarget->renderTargetViews[i])
            {
                renderTarget->renderTargetViews[i]->Release();
                renderTarget->renderTargetViews[i] = nullptr;
            }
        }

        delete[] renderTarget->renderTargetViews;
        renderTarget->renderTargetViews = nullptr;
    }

    // Release separate depth-stencil resources.

    if (renderTarget->depthStencilView)
    {
        renderTarget->depthStencilView->Release();
        renderTarget->depthStencilView = nullptr;
    }

    if (renderTarget->depthStencilTexture)
    {
        if (renderTarget->depthStencilTexture->texture)
        {
            renderTarget->depthStencilTexture->texture->Release();
            renderTarget->depthStencilTexture->texture = nullptr;
        }

        delete renderTarget->depthStencilTexture;
        renderTarget->depthStencilTexture = nullptr;
    }

    delete renderTarget;
    renderTarget = nullptr;
}

void LampLight::RenderSceneObjects(Scene* scene)
{
    if (!scene || !DeviceContext)
        return;

    for (unsigned int i = 0; i < scene->GetObjectCount(); i++)
    {
        SceneObject* object = scene->GetObject(i);

        if (!object)
            continue;

        Mesh* sceneMesh = object->GetMesh();

        if (!sceneMesh)
            continue;

        if (!sceneMesh->GetInputLayout() || !sceneMesh->GetVertexBuffer() || !sceneMesh->GetIndexBuffer())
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


        // States

        DeviceContext->RSSetState(sceneMesh->GetRasterizerState());

        DeviceContext->OMSetDepthStencilState(sceneMesh->GetDepthStencilState(), 0);

        float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

        DeviceContext->OMSetBlendState(sceneMesh->GetBlendState(), blendFactor, 0xFFFFFFFF);


        // Input layout

        DeviceContext->IASetInputLayout(sceneMesh->GetInputLayout());

        UINT stride = sizeof(float) * 3;
        UINT offset = 0;

        ID3D11Buffer* vertexBuffer = sceneMesh->GetVertexBuffer();

        DeviceContext->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);

        if (sceneMesh->GetTexcoordBuffer())
        {
            stride = sizeof(float) * 2;

            ID3D11Buffer* texcoordBuffer = sceneMesh->GetTexcoordBuffer();

            DeviceContext->IASetVertexBuffers(1, 1, &texcoordBuffer, &stride, &offset);
        }

        if (sceneMesh->GetNormalBuffer())
        {
            stride = sizeof(float) * 3;

            ID3D11Buffer* normalBuffer = sceneMesh->GetNormalBuffer();

            DeviceContext->IASetVertexBuffers(2, 1, &normalBuffer, &stride, &offset);
        }

        if (sceneMesh->GetTangentBuffer())
        {
            stride = sizeof(float) * 4;

            ID3D11Buffer* tangentBuffer = sceneMesh->GetTangentBuffer();

            DeviceContext->IASetVertexBuffers(3, 1, &tangentBuffer, &stride, &offset);
        }

        DeviceContext->IASetIndexBuffer(sceneMesh->GetIndexBuffer(), DXGI_FORMAT_R32_UINT, 0);

        DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        // Mesh data
        const std::vector<Group>& groups	 	= sceneMesh->GetGroups();

        const std::vector<Materials>& materials = sceneMesh->GetMaterials();

        const std::vector<Texture*>& textures 	= sceneMesh->GetTextures();


        if (materials.empty())
            continue;

        for (unsigned int g = 0; g < groups.size(); g++)
        {
            const Group& currentGroup = groups.at(g);

            for (unsigned int j = 0; j < currentGroup.subGroup.size(); j++)
            {
                const auto& subGroup = currentGroup.subGroup.at(j);

                const Materials& currentMaterial = (subGroup.materialIndex < materials.size()) ? materials.at(subGroup.materialIndex) : materials.at(0);

                // Color texture

                if (currentMaterial.has_map_Kd && currentMaterial.index_map_Kd < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_Kd);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(COLOR_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(COLOR_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(COLOR_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }


                // Normal texture

                if (currentMaterial.has_map_bump && currentMaterial.index_map_bump < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_bump);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(NORMAL_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(NORMAL_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(NORMAL_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(NORMAL_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }

                // Specular texture

                if (currentMaterial.has_map_Ks && currentMaterial.index_map_Ks < textures.size())
                {
                    Texture* texture = textures.at(currentMaterial.index_map_Ks);

                    if (texture && texture->shaderResourceView)
                    {
                        DeviceContext->VSSetShaderResources(SPECULAR_TEX_BP, 1, &texture->shaderResourceView);

                        DeviceContext->PSSetShaderResources(SPECULAR_TEX_BP, 1, &texture->shaderResourceView);

                        if (texture->sampler)
                        {
                            DeviceContext->VSSetSamplers(SPECULAR_TEX_BP, 1, &texture->sampler);

                            DeviceContext->PSSetSamplers(SPECULAR_TEX_BP, 1, &texture->sampler);
                        }
                    }
                }

                UINT indexCount = (UINT)subGroup.triangles.size() * 3;

                UINT startIndexLocation = subGroup.stride * 3;

                DeviceContext->DrawIndexed(indexCount, startIndexLocation, 0);
            }
        }

		// unbind

		ID3D11ShaderResourceView *nullSRV[16] = {};

		int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;


		DeviceContext->VSSetShaderResources(0, numViews, nullSRV);

		DeviceContext->GSSetShaderResources(0, numViews, nullSRV);

		DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
    }
}

void LampLight::RenderLampLight()
{
    if (!renderer || !lampLightRenderTarget || !constantBuffer || !DeviceContext)
        return;

    // Scene
    Scene* scene = renderer->GetScene();

    if (!scene)
        return;

    // Render target validation
    RenderTarget* target = lampLightRenderTarget;

    if (!target->renderTargetViews ||
        !target->renderTargetViews[0] ||
        !target->depthStencilView)
        return;

    // Viewport
    DeviceContext->RSSetViewports(1, &target->viewport);

    // Bind LampLight render target and depth buffer
    DeviceContext->OMSetRenderTargets(1, &target->renderTargetViews[0], target->depthStencilView);


    // Clear render target
    const float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    DeviceContext->ClearRenderTargetView(target->renderTargetViews[0], clearColor);

    // Clear depth and stencil
    DeviceContext->ClearDepthStencilView(target->depthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    // Shader manager
    ShaderManager* shaderManager = renderer->GetShaderManager();

    if (!shaderManager)
    {
        return;
    }

    // LampLight shader
    // Register LAMP_LIGHT_SHADER in ShaderManager.
    ShaderProgram* lampLightShader = shaderManager->Get(LAMP_LIGHT_SHADER);

    if (!lampLightShader)
    {
        return;
    }

    DeviceContext->VSSetShader(lampLightShader->vertexShader, nullptr, 0);

    DeviceContext->PSSetShader(lampLightShader->pixelShader,  nullptr, 0);

    // Camera constant buffer
    Camera* camera = scene->GetCamera();

    if (!camera)
    {
        return;
    }


    ID3D11Buffer* cameraBuffer = camera->GetConstantBuffer();

    if (cameraBuffer)
    {
        DeviceContext->VSSetConstantBuffers(0, 1, &cameraBuffer);
        DeviceContext->PSSetConstantBuffers(0, 1, &cameraBuffer);
    }

    // LampLight constant buffer (PS b1)
    DeviceContext->PSSetConstantBuffers(1, 1, &constantBuffer);

    // Render scene geometry
    RenderSceneObjects(scene);

    // Unbind shader resources to avoid resource hazards
    ID3D11ShaderResourceView* nullSRV[16] = {};

    int numViews = NUM_TEXTURE_BP + NUM_STRUCTURED_BUFFER_BP;

    DeviceContext->VSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->GSSetShaderResources(0, numViews, nullSRV);
    DeviceContext->PSSetShaderResources(0, numViews, nullSRV);
}

bool LampLight::SetRenderer(Renderer* renderer)
{
    if (!renderer)
    {
        return false;
    }

    this->renderer = renderer;

    return true;
}


void LampLight::Deallocate()
{
    if (constantBuffer)
    {
        constantBuffer->Release();
        constantBuffer = nullptr;
    }

    DeallocateRenderTarget(lampLightRenderTarget);
}
