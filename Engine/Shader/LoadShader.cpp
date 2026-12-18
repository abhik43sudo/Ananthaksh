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


#include <stdio.h>
#include "LoadShader.h"
#include <iostream>
#include "STDAFX.h"

unsigned int LoadShader::LoadComputeShader(const std::string& filename, ID3DBlob **pID3DBlob_ComputeShaderCode, ID3D11ComputeShader **gpID3D11ComputeShader)
{
    // code

    ID3DBlob *pID3DBlob_Error = nullptr;

    FILE *file;
    size_t sizeSourceLength;
    char *sourceString;
    char *str;

    if (fopen_s(&file, filename.c_str(), "rb") != 0)
    {
        MessageBox(nullptr,
                   TEXT("Load Compute Shader : File can Not Be Read\n Exitting Now"),
                   TEXT("Error"),
                   MB_OK | MB_TOPMOST | MB_ICONSTOP);
        return 0;
    }

    // get the length of the source code
    fseek(file, 0, SEEK_END);
    sizeSourceLength = ftell(file);
    fseek(file, 0, SEEK_SET); // reset to beginning

    // allocate a buffer for the source code string and read it in
    sourceString = (char *)malloc(sizeSourceLength + 1);

    if (fread(sourceString, sizeSourceLength, 1, file) != 1)
    {
        fclose(file);
        free(sourceString);
        return 0;
    }

    fclose(file);

    sourceString[sizeSourceLength] = '\0';

    // compile shader
    if (D3DCompile(sourceString,
                   lstrlenA(sourceString) + 1,
                   "CS",
                   nullptr,
                   nullptr,
                   "main",
                   "cs_5_0",
                   0,
                   0,
                   pID3DBlob_ComputeShaderCode,
                   &pID3DBlob_Error) != S_OK)
    {
        // fprintf_s(gpFile, "D3DCompile() Failed For Compute Shader : %s.\n", (char *)pID3DBlob_Error->GetBufferPointer());
        std::cout << "D3DCompile() Failed For Compute Shader : - " << (char *)pID3DBlob_Error->GetBufferPointer() << std::endl;
        pID3DBlob_Error->Release();
        pID3DBlob_Error = nullptr;

        return 0;
    }

    if (Device->CreateComputeShader((*(pID3DBlob_ComputeShaderCode))->GetBufferPointer(),
                                                        (*(pID3DBlob_ComputeShaderCode))->GetBufferSize(),
                                                        nullptr,
                                                        gpID3D11ComputeShader) != S_OK)
    {
        // fprintf_s(gpFile, "ID3D11Device::CreateComputeShader() Failed.\n");
        std::cout << "ID3D11Device::CreateComputeShader() Failed" << std::endl;
        return 0;
    }

    DeviceContext->CSSetShader((*(gpID3D11ComputeShader)), 0, 0);

    return 1;
}

unsigned int LoadShader::LoadVertexShader(const std::string& filename,ID3DBlob **pID3DBlob_VertexShaderCode,ID3D11VertexShader **gpID3D11VertexShader)
{
    // code
    ID3DBlob *pID3DBlob_Error  = nullptr;
    

    FILE *file;
    size_t sizeSourceLength;
    char *sourceString;
    char *str;

    if (fopen_s(&file, filename.c_str(), "rb") != 0)
    {
        MessageBox(nullptr,
                TEXT("Load Vertex Shader : File can Not Be Read\n Exitting Now"),
                TEXT("Error"),
                MB_OK | MB_TOPMOST | MB_ICONSTOP);
        return 0;
    }

    // get the length of the source code
    fseek(file, 0, SEEK_END);
    sizeSourceLength = ftell(file);
    fseek(file, 0, SEEK_SET); // reset to beginning

    // allocate a buffer for the source code string and read it in
    sourceString = (char *)malloc(sizeSourceLength+1);

    if (fread(sourceString, sizeSourceLength, 1, file) != 1)
    {
        fclose(file);
        free(sourceString);
        return 0;
    }

    fclose(file);

    sourceString[sizeSourceLength] = '\0';


    // compile shader
    if(D3DCompile(sourceString,
                    lstrlenA(sourceString)+1,
                    "VS",
                    nullptr,
                    nullptr,
                    "main",
                    "vs_5_0",
                    0,
                    0,
                    pID3DBlob_VertexShaderCode,
                    &pID3DBlob_Error)!=S_OK)
    {
        //fprintf_s(gpFile, "D3DCompile() Failed For Vertex Shader : %s.\n", (char *)pID3DBlob_Error->GetBufferPointer());
        std::cout << "D3DCompile() Failed For Vertex Shader : - " << (char *)pID3DBlob_Error->GetBufferPointer() << std::endl;
        pID3DBlob_Error->Release();
        pID3DBlob_Error = nullptr;

        return 0;
    }

    if (Device->CreateVertexShader( (*(pID3DBlob_VertexShaderCode))->GetBufferPointer(),
                                            (*(pID3DBlob_VertexShaderCode))->GetBufferSize(),
                                            nullptr,
                                            gpID3D11VertexShader)!= S_OK)
    {
        //fprintf_s(gpFile, "ID3D11Device::CreateVertexShader() Failed.\n");
        std::cout << "ID3D11Device::CreateVertexShader() Failed" << std::endl;
        return 0;
    }

    DeviceContext->VSSetShader((*(gpID3D11VertexShader)), 0, 0);


    return 1;
}

unsigned int LoadShader::LoadPixelShader(const std::string& filename,ID3DBlob **pID3DBlob_PixelShaderCode,ID3D11PixelShader **gpID3D11PixelShader)
{
    // code

    ID3DBlob *pID3DBlob_Error  = nullptr;
    

    FILE *file;
    size_t sizeSourceLength;
    char *sourceString;
    char *str;

    if (fopen_s(&file, filename.c_str(), "rb") != 0)
    {
        MessageBox(nullptr,
                TEXT("Load Pixel Shader : File can Not Be Read\n Exitting Now"),
                TEXT("Error"),
                MB_OK | MB_TOPMOST | MB_ICONSTOP);
        return 0;
    }

    // get the length of the source code
    fseek(file, 0, SEEK_END);
    sizeSourceLength = ftell(file);
    fseek(file, 0, SEEK_SET); // reset to beginning

    // allocate a buffer for the source code string and read it in
    sourceString = (char *)malloc(sizeSourceLength+1);

    if (fread(sourceString, sizeSourceLength, 1, file) != 1)
    {
        fclose(file);
        free(sourceString);
        return 0;
    }

    fclose(file);

    sourceString[sizeSourceLength] = '\0';


    // compile shader
    if(D3DCompile(sourceString,
                    lstrlenA(sourceString) + 1,
                    "PS",
                    nullptr,
                    nullptr,
                    "main",
                    "ps_5_0",
                    0,
                    0,
                    pID3DBlob_PixelShaderCode,
                    &pID3DBlob_Error)!=S_OK)
    {
        //fprintf_s(gpFile, "D3DCompile() Failed For Pixel Shader : %s.\n", (char *)pID3DBlob_Error->GetBufferPointer());
         std::cout << "D3DCompile() Failed For Pixel Shader : - " << (char *)pID3DBlob_Error->GetBufferPointer() << std::endl;
        pID3DBlob_Error->Release();
        pID3DBlob_Error = nullptr;

        return 0;
    }

    if (Device->CreatePixelShader( (*(pID3DBlob_PixelShaderCode))->GetBufferPointer(),
                                            (*(pID3DBlob_PixelShaderCode))->GetBufferSize(),
                                            nullptr,
                                            gpID3D11PixelShader)!= S_OK)
    {
        //fprintf_s(gpFile, "ID3D11Device::CreatePixelShader() Failed.\n");
        std::cout << "ID3D11Device::CreatePixelShader() Failed" << std::endl;
        return 0;
    }

    DeviceContext->PSSetShader((*(gpID3D11PixelShader)), 0, 0);


    return 1;
}

unsigned int LoadShader::LoadGeometryShader(const std::string& filename,ID3DBlob **pID3DBlob_GeometryShaderCode,ID3D11GeometryShader **gpID3D11GeometryShader)
{
    // code

    ID3DBlob *pID3DBlob_Error  = nullptr;
    

    FILE *file;
    size_t sizeSourceLength;
    char *sourceString;
    char *str;

    if (fopen_s(&file, filename.c_str(), "rb") != 0)
    {
        MessageBox(nullptr,
                TEXT("Load Geometry Shader : File can Not Be Read\n Exitting Now"),
                TEXT("Error"),
                MB_OK | MB_TOPMOST | MB_ICONSTOP);
        return 0;
    }

    // get the length of the source code
    fseek(file, 0, SEEK_END);
    sizeSourceLength = ftell(file);
    fseek(file, 0, SEEK_SET); // reset to beginning

    // allocate a buffer for the source code string and read it in
    sourceString = (char *)malloc(sizeSourceLength+1);

    if (fread(sourceString, sizeSourceLength, 1, file) != 1)
    {
        fclose(file);
        free(sourceString);
        return 0;
    }

    fclose(file);

    sourceString[sizeSourceLength] = '\0';


    // compile shader
    if(D3DCompile(sourceString,
                    lstrlenA(sourceString) + 1,
                    "GS",
                    nullptr,
                    nullptr,
                    "main",
                    "gs_5_0",
                    0,
                    0,
                    pID3DBlob_GeometryShaderCode,
                    &pID3DBlob_Error)!=S_OK)
    {
        //fprintf_s(gpFile, "D3DCompile() Failed For Geometry Shader : %s.\n", (char *)pID3DBlob_Error->GetBufferPointer());
        std::cout << "D3DCompile() Failed For Geometry Shader : - " << (char *)pID3DBlob_Error->GetBufferPointer() << std::endl;
        pID3DBlob_Error->Release();
        pID3DBlob_Error = nullptr;

        return 0;
    }

    if (Device->CreateGeometryShader( (*(pID3DBlob_GeometryShaderCode))->GetBufferPointer(),
                                            (*(pID3DBlob_GeometryShaderCode))->GetBufferSize(),
                                            nullptr,
                                            gpID3D11GeometryShader)!= S_OK)
    {
        //fprintf_s(gpFile, "ID3D11Device::CreateGeometryShader() Failed.\n");
        std::cout << "ID3D11Device::CreateGeometryShader() Failed" << std::endl;
        return 0;
    }

    DeviceContext->GSSetShader((*(gpID3D11GeometryShader)), 0, 0);


    return 1;
}
