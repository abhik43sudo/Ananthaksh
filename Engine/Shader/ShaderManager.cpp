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


#include "ShaderManager.h"
#include "LoadShader.h"
#include "ShaderInputLayout.h"
#include "render_states.h"
#include <cstddef>
#include "Renderer.h"
#include "PathManager.h"

void ShaderManager::DeallocateShaderProgram(ShaderProgram* program)
{
    if (!program)
    {
        return;
    }

    if (program->inputLayout)
        program->inputLayout->Release();

    if (program->vertexShader)
        program->vertexShader->Release();

    if (program->pixelShader)
        program->pixelShader->Release();

    if (program->geometryShader)
        program->geometryShader->Release();

    if (program->computeShader)
        program->computeShader->Release();

    if (program->vertexShaderBlob)
        program->vertexShaderBlob->Release();

    if (program->pixelShaderBlob)
        program->pixelShaderBlob->Release();

    if (program->geometryShaderBlob)
        program->geometryShaderBlob->Release();

    if (program->computeShaderBlob)
        program->computeShaderBlob->Release();

    *program = {};
}



bool ShaderManager::CreateInputLayout(ShaderProgram* program, const D3D11_INPUT_ELEMENT_DESC* layout, UINT layoutCount)
{
    if (!program || !Device || !layout || !layoutCount)
    {
        return false;
    }

    if (!program->vertexShaderBlob)
    {
        return false;
    }

    HRESULT hr = Device->CreateInputLayout(
        layout,
        layoutCount,
        program->vertexShaderBlob->GetBufferPointer(),
        program->vertexShaderBlob->GetBufferSize(),
        &program->inputLayout
    );

    if (FAILED(hr))
    {
        return false;
    }

    return true;
}



bool ShaderManager::CreateShaderProgram(
    ShaderProgram& program,
    const std::string& vertexShaderFile,
    const std::string& pixelShaderFile,
    const std::string& geometryShaderFile,
    const std::string& computeShaderFile,
    const D3D11_INPUT_ELEMENT_DESC* layout,
    UINT layoutCount)
{
    if (!Device)
    {
        return false;
    }


    program = {};

    if (!vertexShaderFile.empty())
    {
        if (!LoadShader::LoadVertexShader(vertexShaderFile, &program.vertexShaderBlob, &program.vertexShader))
        {
            DeallocateShaderProgram(&program);

            return false;
        }
    }

    if (!pixelShaderFile.empty())
    {
        if (!LoadShader::LoadPixelShader(pixelShaderFile, &program.pixelShaderBlob, &program.pixelShader))
        {
            DeallocateShaderProgram(&program);

            return false;
        }
    }

    if (!geometryShaderFile.empty())
    {
        if (!LoadShader::LoadGeometryShader(geometryShaderFile, &program.geometryShaderBlob, &program.geometryShader))
        {
            DeallocateShaderProgram(&program);

            return false;
        }
    }

    if (!computeShaderFile.empty())
    {
        if (!LoadShader::LoadComputeShader(computeShaderFile, &program.computeShaderBlob, &program.computeShader))
        {
            DeallocateShaderProgram(&program);

            return false;
        }
    }

    if (layout && layoutCount > 0)
    {
        if (!CreateInputLayout(&program, layout, layoutCount))
        {
            DeallocateShaderProgram(&program);

            return false;
        }
    }

    return true;
}


bool ShaderManager::CreateMeshTestShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "mesh/wireframe.vsh"),
        pathManager->GetPath("SHADERS", "mesh/wireframe.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateFinalPassShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "finalpass/finalPass.fsh"),
        pathManager->GetPath("SHADERS", "quad/postQuad.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateFinalPassShaderWithEffect(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "finalpass/finalPassWithEffect.fsh"),
        pathManager->GetPath("SHADERS", "quad/postQuad.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateGBufferShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    std::string vertexShaderFile = pathManager->GetPath("SHADERS", "gbuffer/gbuffer.vsh");

    std::string pixelShaderFile = pathManager->GetPath("SHADERS", "gbuffer/gbuffer.fsh");

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        vertexShaderFile,
        pixelShaderFile,
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}


bool ShaderManager::CreateVoxelShader(ShaderProgram& program, ShaderType type)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    std::string vertexShaderFile;
    std::string geometryShaderFile;
    std::string pixelShaderFile;

    if (type == VOXEL_FINE_GRID_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "voxel/gridFill_FineG.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "voxel/gridFill_FineG.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "voxel/gridFill_FineG.fsh");
    }
    else if (type == VOXEL_COARSE_GRID_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "voxel/gridFill_CoarseG.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "voxel/gridFill_CoarseG.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "voxel/gridFill_CoarseG.fsh");
    }
    else if (type == VOXEL_VIS_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "quad/postQuad.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "globalillum/globalIllum.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "voxel/gridVis.fsh");
    }
    else
    {
        return false;
    }

    return CreateShaderProgram(
        program,
        vertexShaderFile,
        pixelShaderFile,
        geometryShaderFile,
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreatePointLightShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "pointlight/pointLight.vsh"),
        pathManager->GetPath("SHADERS", "pointlight/pointLight.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateLampLightShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "pointlight/lampLight.vsh"),
        pathManager->GetPath("SHADERS", "pointlight/lampLight.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreatePointLightShadowMapShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "pointlight/pointLightShadowMap.vsh"),
        pathManager->GetPath("SHADERS", "pointlight/pointLightShadowMap.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateDirectLightShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "dirlight/dirLight.fsh"),
        pathManager->GetPath("SHADERS", "dirlight/dirLight.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateDirectLightShadowMapShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "dirlight/shadowMapDir.vsh"),
        std::string(),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}


bool ShaderManager::CreateDirLightGridIllumShader(ShaderProgram& program, ShaderType type)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    std::string vertexShaderFile;
    std::string geometryShaderFile;
    std::string pixelShaderFile;

    if (type      == DIR_LIGHT_FINE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/dirLightGrid_FineGrid.fsh");
    }
    else if (type == DIR_LIGHT_COARSE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/dirLightGrid_CoarseGrid.fsh");
    }
    else
    {
        return false;
    }

    return CreateShaderProgram(
        program,
        vertexShaderFile,
        pixelShaderFile,
        geometryShaderFile,
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}


bool ShaderManager::CreatePointLightGridIllumShader(ShaderProgram& program, ShaderType type)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    std::string vertexShaderFile;
    std::string geometryShaderFile;
    std::string pixelShaderFile;

    if (type      ==  POINT_LIGHT_FINE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/pointLightGrid_FineGrid.fsh");
    }
    else if (type  == POINT_LIGHT_COARSE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/pointLightGrid_CoarseGrid.fsh");
    }
    else
    {
        return false;
    }

    return CreateShaderProgram(
        program,
        vertexShaderFile,
        pixelShaderFile,
        geometryShaderFile,
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateLampLightGridIllumShader(ShaderProgram& program, ShaderType type)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    std::string vertexShaderFile;
    std::string geometryShaderFile;
    std::string pixelShaderFile;

    if (type      ==  LAMP_LIGHT_FINE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/lampLightGrid_FineGrid.fsh");
    }
    else if (type  == LAMP_LIGHT_COARSE_GRID_ILLUM_SHADER)
    {
        vertexShaderFile    = pathManager->GetPath("SHADERS", "gridillum/grid.vsh");
        geometryShaderFile  = pathManager->GetPath("SHADERS", "gridillum/grid.gsh");
        pixelShaderFile     = pathManager->GetPath("SHADERS", "gridillum/lampLightGrid_CoarseGrid.fsh");
    }
    else
    {
        return false;
    }

    return CreateShaderProgram(program, vertexShaderFile, pixelShaderFile, geometryShaderFile, std::string(), layout, ARRAYSIZE(layout));
    
}

bool ShaderManager::CreateLightPropagateShader(ShaderProgram& program, ShaderType type)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }


    std::string computeShaderFile;

    if (type      ==  LIGHT_PROPAGATE_FINE_GRID_WITH_OCCLUSION)
    {
        computeShaderFile     = pathManager->GetPath("SHADERS", "lightpropagate/lightPropagte_FineGrid_With_Occlusion.csh");
    }
    else if (type  == LIGHT_PROPAGATE_FINE_GRID_WITHOUT_OCCLUSION)
    {
        computeShaderFile     = pathManager->GetPath("SHADERS", "lightpropagate/lightPropagte_FineGrid_Without_Occlusion.csh");
    }
    else if (type      ==  LIGHT_PROPAGATE_COARSE_GRID_WITH_OCCLUSION)
    {
        computeShaderFile     = pathManager->GetPath("SHADERS", "lightpropagate/lightPropagte_CoarseGrid_With_Occlusion.csh");
    }
    else if (type  == LIGHT_PROPAGATE_COARSE_GRID_WITHOUT_OCCLUSION)
    {
        computeShaderFile     = pathManager->GetPath("SHADERS", "lightpropagate/lightPropagte_CoarseGrid_Without_Occlusion.csh");
    }
    else
    {
        return false;
    }

    return CreateShaderProgram(
        program,
        std::string(),
        std::string(),
        std::string(),
        computeShaderFile,
        nullptr,
        0
    );
}


bool ShaderManager::CreateGlobalIllumShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "globalillum/globalIllum.fsh"),
        pathManager->GetPath("SHADERS", "globalillum/globalIllum.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateGlobalIllumGridClearShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    return CreateShaderProgram(
        program,
        std::string(),
        std::string(),
        std::string(),
        pathManager->GetPath("SHADERS", "globalillum/gridClear.csh"),
        nullptr,
        0
    );
}



bool ShaderManager::CreateGodRaysShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "godrays/godRaysOcclusion.fsh"),
        pathManager->GetPath("SHADERS", "dirlight/dirLight.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateRadialBlurShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        pathManager->GetPath("SHADERS", "godrays/godRaysRadialBlur.fsh"),
        pathManager->GetPath("SHADERS", "dirlight/dirLight.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateSmokeShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },
        {
            "TEXCOORD",
            0,
            DXGI_FORMAT_R32G32_FLOAT,
            0,
            12,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        },
        {
            "TEXCOORD",
            1,
            DXGI_FORMAT_R32_FLOAT,
            0,
            20,
            D3D11_INPUT_PER_VERTEX_DATA,
            0
        }
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "smoke/smoke.vsh"),
        pathManager->GetPath("SHADERS", "smoke/smoke.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateQuadShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "quad/postQuad.vsh"),
        std::string(),
        pathManager->GetPath("SHADERS", "quad/postQuad.gsh"),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}

bool ShaderManager::CreateBaseShader(ShaderProgram& program)
{
    if (!renderer)
    {
        return false;
    }

    PathManager* pathManager = renderer->GetPathManager();

    if (!pathManager)
    {
        return false;
    }

    static D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        INPUT_POSITION,
        INPUT_TEXCOORD,
        INPUT_NORMAL,
        INPUT_TANGENT
    };

    return CreateShaderProgram(
        program,
        pathManager->GetPath("SHADERS", "base/base.vsh"),
        pathManager->GetPath("SHADERS", "base/base.fsh"),
        std::string(),
        std::string(),
        layout,
        ARRAYSIZE(layout)
    );
}



bool ShaderManager::Initialize()
{
    if (!Device)
    {
        return false;
    }

    shaderPrograms.resize(SHADER_COUNT);


    if (!CreateGBufferShader(shaderPrograms[GBUFFER_SHADER]))
    {
        Deallocate();

        return false;
    }


    if (!CreateVoxelShader(shaderPrograms[VOXEL_FINE_GRID_SHADER], VOXEL_FINE_GRID_SHADER))
    {
        Deallocate();

        return false;
    }


    if (!CreateVoxelShader(shaderPrograms[VOXEL_COARSE_GRID_SHADER], VOXEL_COARSE_GRID_SHADER))
    {
        Deallocate();

        return false;
    }


    if (!CreateVoxelShader(shaderPrograms[VOXEL_VIS_SHADER], VOXEL_VIS_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreatePointLightShader(shaderPrograms[POINT_LIGHT_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateLampLightShader(shaderPrograms[LAMP_LIGHT_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreatePointLightShadowMapShader(shaderPrograms[POINT_LIGHT_SHADOWMAP_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateDirectLightShader(shaderPrograms[DIRECT_LIGHT_SHADER]))
    {
        Deallocate();

        return false;
    }


    if (!CreateDirectLightShadowMapShader(shaderPrograms[DIRECT_LIGHT_SHADOWMAP_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateDirLightGridIllumShader(shaderPrograms[DIR_LIGHT_FINE_GRID_ILLUM_SHADER], DIR_LIGHT_FINE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreateDirLightGridIllumShader(shaderPrograms[DIR_LIGHT_COARSE_GRID_ILLUM_SHADER], DIR_LIGHT_COARSE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreatePointLightGridIllumShader(shaderPrograms[POINT_LIGHT_FINE_GRID_ILLUM_SHADER], POINT_LIGHT_FINE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreatePointLightGridIllumShader(shaderPrograms[POINT_LIGHT_COARSE_GRID_ILLUM_SHADER], POINT_LIGHT_COARSE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreateLampLightGridIllumShader(shaderPrograms[LAMP_LIGHT_FINE_GRID_ILLUM_SHADER], LAMP_LIGHT_FINE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreateLampLightGridIllumShader(shaderPrograms[LAMP_LIGHT_COARSE_GRID_ILLUM_SHADER], LAMP_LIGHT_COARSE_GRID_ILLUM_SHADER))
    {
        Deallocate();

        return false;
    }

    if (!CreateLightPropagateShader(shaderPrograms[LIGHT_PROPAGATE_FINE_GRID_WITH_OCCLUSION],      LIGHT_PROPAGATE_FINE_GRID_WITH_OCCLUSION))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateLightPropagateShader(shaderPrograms[LIGHT_PROPAGATE_FINE_GRID_WITHOUT_OCCLUSION],   LIGHT_PROPAGATE_FINE_GRID_WITHOUT_OCCLUSION))
    {
        Deallocate();

        return false;
    }

    if (!CreateLightPropagateShader(shaderPrograms[LIGHT_PROPAGATE_COARSE_GRID_WITH_OCCLUSION],    LIGHT_PROPAGATE_COARSE_GRID_WITH_OCCLUSION))
    {
        Deallocate();

        return false;
    }

    if (!CreateLightPropagateShader(shaderPrograms[LIGHT_PROPAGATE_COARSE_GRID_WITHOUT_OCCLUSION], LIGHT_PROPAGATE_COARSE_GRID_WITHOUT_OCCLUSION))
    {
        Deallocate();

        return false;
    }

    if (!CreateGlobalIllumShader(shaderPrograms[GLOBAL_ILLUM_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateGlobalIllumGridClearShader(shaderPrograms[GLOBAL_ILLUM_GRID_CLEAR_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateGodRaysShader(shaderPrograms[GOD_RAYS_OCCLUSION_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateRadialBlurShader(shaderPrograms[GOD_RAYS_RADIAL_BLUR_SHADER]))
    {
        Deallocate();

        return false;
    }

    if (!CreateSmokeShader(shaderPrograms[SMOKE_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateMeshTestShader(shaderPrograms[WIREFRAME_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateFinalPassShader(shaderPrograms[FINAL_PASS_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateQuadShader(shaderPrograms[QUAD_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    if (!CreateBaseShader(shaderPrograms[BASE_SHADER]))
    {
        Deallocate();
        
        return false;
    }


    if (!CreateFinalPassShaderWithEffect(shaderPrograms[FINAL_PASS_EFFECT_SHADER]))
    {
        Deallocate();
        
        return false;
    }

    return true;
}





ShaderProgram* ShaderManager::Get(ShaderType type)
{
    size_t index = static_cast<size_t>(type);

    if (index >= shaderPrograms.size())
    {
        return nullptr;
    }

    return &shaderPrograms[index];
}

void ShaderManager::SetRenderer(Renderer* renderer)
{
    this->renderer = renderer;
}

void ShaderManager::Deallocate()
{
    for (ShaderProgram& program : shaderPrograms)
    {
        DeallocateShaderProgram(&program);
    }

    shaderPrograms.clear();
}
