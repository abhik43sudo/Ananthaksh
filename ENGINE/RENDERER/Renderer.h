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

#ifndef RENDERER_H
#define RENDERER_H

#include "Quad.h"
#include "Voxel.h"
#include "PointLightShadowmap.h"
#include "GBuffer.h"
#include "FinalProcessor.h"
#include "GridIllum.h"
#include "LightPropagate.h"


#include "MeshLoader.h"
#include "MeshRenderer.h"
#include "GlobalIllum.h"

#include "Scene.h"
#include "Picker.h"
#include "ShaderManager.h"
#include "GodRays.h"
#include "Smoke.h"
#include "PathManager.h"


    enum RENDER_MODE
    {
        RENDER_MODE_ILLUMINATED = 0,
        RENDER_MODE_GBUFFER_ALBEDO,
        RENDER_MODE_GBUFFER_NORMAL_MAP,
        RENDER_MODE_VOXEL,
        RENDER_MODE_WIREFRAME,
        RENDER_MODE_LAMP_LIGHT,
        RENDER_MODE_POINT_LIGHT,
        RENDER_MODE_DIRECT_LIGHT,
        RENDER_MODE_EFFECT
    };

class Renderer
{
private:

    // Rendering components
    Quad quad;
    Voxel voxel;
    PointLightShadowmap pointLightShadowmap;
    GBuffer gbuffer;
    FinalProcessor finalProcessor;
    GridIllum gridIllum;
    LightPropagate lightPropagate;


    MeshLoader meshLoader;
    MeshRenderer meshRenderer;
    GlobalIllum globalIllum;
    Picker picker;
    ShaderManager shaderManager;

    GodRays godRays;
    Smoke smoke;

 

    // Non-owning reference to the active Scene
    Scene* activeScene = nullptr;
    
    PathManager *pathManager = nullptr;


    int width = 0;
    int height = 0;

    RENDER_MODE renderMode = RENDER_MODE_ILLUMINATED;

    bool InitializeLog();
    
    bool pipelineReady = false;
    
public:

    // Lifecycle
    bool Prepare(void);
    void Render(void);
    void Deallocate(void);


    // Scene access
    void SetScene(Scene* scene);
    Scene* GetScene();

    // Rendering component access
    Quad* GetQuad();
    Voxel* GetVoxel();
    PointLightShadowmap* GetPointLightShadowmap();
    GBuffer* GetGBuffer();
    FinalProcessor* GetFinalProcessor();
    GridIllum* GetGridIllum();
    LightPropagate* GetLightPropagate();


    MeshLoader* GetMeshLoader();
    MeshRenderer* GetMeshRenderer();
    Picker* GetPicker();
    ShaderManager* GetShaderManager();

    void SetPathManager(PathManager* pManager);
    PathManager* GetPathManager() const;


    bool ActivateScene(Scene* scene);

    int Pick(float mouseX, float mouseY);

    void Resize(int width, int height);

    void SetRenderMode(RENDER_MODE mode);
};

#endif
