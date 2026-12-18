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


#ifndef SHADER_MANAGER_H
#define SHADER_MANAGER_H

#include <vector>
#include <string>
#include "STRUCTINFO.h"


class Renderer;

class ShaderManager
{
private:

    Renderer* renderer = nullptr;

    std::vector<ShaderProgram> shaderPrograms;

    void DeallocateShaderProgram(ShaderProgram* program);

    bool CreateInputLayout(ShaderProgram* program, const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount);

    bool CreateShaderProgram(
        ShaderProgram& program,
        const std::string& vertexShaderFile,
        const std::string& pixelShaderFile,
        const std::string& geometryShaderFile,
        const std::string& computeShaderFile,
        const D3D11_INPUT_ELEMENT_DESC* layout,
        UINT layoutCount);

    bool CreateMeshTestShader(ShaderProgram& program);
    bool CreateGBufferShader(ShaderProgram& program);
    bool CreateVoxelShader(ShaderProgram& program, ShaderType type);
    bool CreatePointLightShader(ShaderProgram& program);
    bool CreateLampLightShader(ShaderProgram& program);
    bool CreatePointLightShadowMapShader(ShaderProgram& program);
    bool CreateDirectLightShader(ShaderProgram& program);
    bool CreateDirectLightShadowMapShader(ShaderProgram& program);
    bool CreateDirLightGridIllumShader(ShaderProgram& program, ShaderType type);
    bool CreatePointLightGridIllumShader(ShaderProgram& program, ShaderType type);
    bool CreateLampLightGridIllumShader(ShaderProgram& program, ShaderType type);
    bool CreateLightPropagateShader(ShaderProgram& program, ShaderType type);
    bool CreateGlobalIllumShader(ShaderProgram& program);
    bool CreateGlobalIllumGridClearShader(ShaderProgram& program);
    bool CreateGodRaysShader(ShaderProgram& program);
    bool CreateRadialBlurShader(ShaderProgram& program);
    bool CreateSmokeShader(ShaderProgram& program);
    bool CreateFinalPassShader(ShaderProgram& program);
    bool CreateFinalPassShaderWithEffect(ShaderProgram& program);
    bool CreateQuadShader(ShaderProgram& program);
    bool CreateBaseShader(ShaderProgram& program);

public:

    bool Initialize();

    void Deallocate();

    void SetRenderer(Renderer* renderer);

    ShaderProgram* Get(ShaderType type);
};

#endif
