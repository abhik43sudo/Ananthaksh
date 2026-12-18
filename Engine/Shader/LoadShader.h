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

#ifndef LOAD_SHADER_H
#define LOAD_SHADER_H

#include <d3d11.h>
#include <d3dcompiler.h>
#include <string>

class LoadShader
{
public:
    static unsigned int LoadComputeShader(const std::string& filename, ID3DBlob **pID3DBlob_ComputeShaderCode, ID3D11ComputeShader **gpID3D11ComputeShader);

    static unsigned int LoadVertexShader(const std::string& filename, ID3DBlob **pID3DBlob_VertexShaderCode, ID3D11VertexShader **gpID3D11VertexShader);

    static unsigned int LoadPixelShader(const std::string& filename, ID3DBlob **pID3DBlob_PixelShaderCode, ID3D11PixelShader **gpID3D11PixelShader);

    static unsigned int LoadGeometryShader(const std::string& filename, ID3DBlob **pID3DBlob_GeometryShaderCode, ID3D11GeometryShader **gpID3D11GeometryShader);
};

#endif