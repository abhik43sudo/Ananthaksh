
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

#include "Renderer.h"
#include "stdafx.h"
#include <fstream>
#include <chrono>


static std::ofstream rendererLog;



bool Renderer::Prepare(void)
{
    if (!activeScene)
    {
        return false;
    }


    // Shader Manager

    shaderManager.SetRenderer(this);

    shaderManager.Initialize();
   

    // Scene
    
    activeScene->PrepareActiveScene(this, &meshLoader, &meshRenderer);


    // Screen Quad

    quad.PreparePipeline(windowWidth, windowHeight);


    // GBuffer

	gbuffer.SetRenderer(this);

    gbuffer.PreparePipeline(SCREEN_WIDTH, SCREEN_HEIGHT, 1, TEX_FORMAT_RGBA16F, true, 3);


	// Point Light Shadow Map

	pointLightShadowmap.SetRenderer(this);
    
    pointLightShadowmap.PreparePipeline();




    // God Rays

    godRays.SetRenderer(this);

    godRays.PreparePipeline(windowWidth, windowHeight);


	// Voxel

	voxel.SetRenderer(this);

    voxel.PreparePipeline();


    // Grid Illumination

	gridIllum.SetRenderer(this);

    gridIllum.PreparePipeline();


    // Light Propagation
    
    lightPropagate.SetRenderer(this);

    lightPropagate.PreparePipeline();


    
    // Global Illumination

    globalIllum.SetRenderer(this);

    globalIllum.PreparePipeline();


    // Final Processor
    
    finalProcessor.SetRenderer(this);

    finalProcessor.PreparePipeline(windowWidth, windowHeight);


    // Picker

    picker.SetRenderer(this);


    pipelineReady = true;

    return true;
}
   


void Renderer::Render(void)
{
    if (!activeScene)
    {
        return;
    }


    // Delta Time

    using Clock = std::chrono::steady_clock;

    static auto previousTime = Clock::now();

    auto currentTime = Clock::now();

    float deltaTime = std::chrono::duration<float>(currentTime - previousTime).count();

    previousTime = currentTime;


    // Physics

    if (activeScene->GetPhysics())
    {
        activeScene->GetPhysics()->Update(deltaTime);
    }


    // Wireframe

    if (renderMode == RENDER_MODE_WIREFRAME)
    {
        activeScene->RenderMeshOnly(this);

        return;
    }


    // GBuffer

    gbuffer.RenderToGBuffer();


    // GBuffer Visualization

    if (renderMode == RENDER_MODE_GBUFFER_ALBEDO)
    {
        Texture* colorTexture = &gbuffer.GetRenderTarget()->frameBufferTextures[1];

        finalProcessor.RenderPostProcess(colorTexture);

        return;
    }

    if (renderMode == RENDER_MODE_GBUFFER_NORMAL_MAP)
    {
        Texture* colorTexture = &gbuffer.GetRenderTarget()->frameBufferTextures[2];

        finalProcessor.RenderPostProcess(colorTexture);

        return;
    }


    // Voxel

    if (renderMode == RENDER_MODE_VOXEL)
    {
        voxel.UpdateVoxelGrid();
        voxel.FillVoxelFineGrid();
        voxel.FillVoxelCoarseGrid();
        voxel.VisualizeVoxelGrid();

        Texture* colorTexture = &gbuffer.GetRenderTarget()->frameBufferTextures[0];

        finalProcessor.RenderPostProcess(colorTexture);

        return;
    }


    // Illumination Rendering Pipeline


    // Point Light

    activeScene->GetPointLight()->UpdatePointLight();

    pointLightShadowmap.RenderPointLightShadowMaps();

    pointLightShadowmap.RenderWithPointLight();

    

    // Lamp Light

    activeScene->GetLampLight()->UpdateLampLightConstantBuffer();

    activeScene->GetLampLight()->RenderLampLight();


    // Voxel

    voxel.UpdateVoxelGrid();

    voxel.FillVoxelFineGrid();

    voxel.FillVoxelCoarseGrid();


    // Directional Light

    activeScene->GetDirectionalLight()->UpdateDirLight();

    activeScene->GetDirectionalLight()->RenderShdowMaps();

    activeScene->GetDirectionalLight()->RenderWithDirLight();



    // God Rays

    godRays.GenerateOcclusionMask();

    godRays.RenderRadialBlur();


    // Grid Illumination

    gridIllum.IlluminateFineGridPointLight();

    gridIllum.IlluminateCoarseGridPointLight();


    gridIllum.IlluminateFineGridDirLight();

    gridIllum.IlluminateCoarseGridDirLight();


    // Light Propagation

    lightPropagate.PropogateLightFineGrid();

    lightPropagate.PropogateLightCoarseGrid();


    // Global Illumination

    globalIllum.RenderGlobalIllum();

    globalIllum.RenderClearPass();


    // Final Processing

    Texture* colorTexture = &gbuffer.GetRenderTarget()->frameBufferTextures[0];

    if (renderMode == RENDER_MODE_EFFECT)
    {
        Texture* godRaysTexture = godRays.GetGodRaysTexture();

        finalProcessor.RenderPostProcess(colorTexture, godRaysTexture);

        return;
    }
    
    if (renderMode == RENDER_MODE_LAMP_LIGHT)
    {
        Texture* lampLightTexture = activeScene->GetLampLight()->GetLampLightTexture();

        finalProcessor.RenderPostProcess(colorTexture, lampLightTexture);

        return;
    }

    finalProcessor.RenderPostProcess(colorTexture);

}


void Renderer::SetRenderMode(RENDER_MODE mode)
{
    renderMode = mode;
}


void Renderer::Deallocate(void)
{
    voxel.Deallocate();

    gbuffer.Deallocate();

    pointLightShadowmap.Deallocate();

    finalProcessor.Deallocate();

    gridIllum.Deallocate();

    lightPropagate.Deallocate();

    globalIllum.Deallocate();

    meshRenderer.Deallocate();

    quad.Deallocate();

    shaderManager.Deallocate();
}




void Renderer::SetScene(Scene* scene)
{
    activeScene = scene;
}


Scene* Renderer::GetScene()
{
    return activeScene;
}

Quad* Renderer::GetQuad()
{
    return &quad;
}


Voxel* Renderer::GetVoxel()
{
    return &voxel;
}


PointLightShadowmap* Renderer::GetPointLightShadowmap()
{
    return &pointLightShadowmap;
}


GBuffer* Renderer::GetGBuffer()
{
    return &gbuffer;
}


FinalProcessor* Renderer::GetFinalProcessor()
{
    return &finalProcessor;
}

GridIllum* Renderer::GetGridIllum()
{
    return &gridIllum;
}

LightPropagate* Renderer::GetLightPropagate()
{
    return &lightPropagate;
}

MeshLoader* Renderer::GetMeshLoader()
{
    return &meshLoader;
}

MeshRenderer* Renderer::GetMeshRenderer()
{
    return &meshRenderer;
}

ShaderManager* Renderer::GetShaderManager()
{
    return &shaderManager;
}

void Renderer::SetPathManager(PathManager* pManager)
{
    pathManager = pManager;
}

PathManager* Renderer::GetPathManager() const
{
    return pathManager;
}

int Renderer::Pick(float mouseX, float mouseY)
{
    return picker.Pick(mouseX, mouseY);
}

bool Renderer::ActivateScene(Scene* scene)
{
    if (!scene)
    {
        return false;
    }

    if (scene == activeScene)
    {
        return true;
    }

    Scene* previousScene = activeScene;

    activeScene = scene;

    if (!activeScene->IsPrepared())
    {
        if (!activeScene->PrepareActiveScene(this, &meshLoader, &meshRenderer))
        {
            activeScene = previousScene;
            
            return false;
        }
    }

    if (width > 0 && height > 0)
    {
        activeScene->GetCamera()->UpdateProjection(width, height);
    }
            
    return true;
}


void Renderer::Resize(int width, int height)
{
    this->width = width;

    this->height = height;


    finalProcessor.ReleaseBackBuffer();

    quad.ReleaseBackBuffer();


    // Resize the swap chain only here.

    HRESULT hr = SwapChain->ResizeBuffers(1, static_cast<UINT>(width), static_cast<UINT>(height), DXGI_FORMAT_R8G8B8A8_UNORM, 0);

    if (FAILED(hr))
    {
        std::cout << "ResizeBuffers Failed: 0x" << std::hex << hr << std::dec << std::endl;

        return;
    }

    if (!gbuffer.UpdateRenderTarget(width, height))
    {
        std::cout << "GBuffer Update Failed" << std::endl;
        
        return;
    }

    if (!finalProcessor.UpdateRenderTarget(width, height))
    {
        std::cout << "FinalProcessor Update Failed" << std::endl;
        
        return;
    }

    if (activeScene)
    {
        activeScene->GetCamera()->UpdateProjection(width, height);
    }

    if (!quad.UpdateRenderTarget(width, height))
    {
        std::cout << "Quad Update Failed" << std::endl;

        return;
    }

}