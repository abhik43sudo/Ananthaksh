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


bool MeshLoader::LoadMeshFromOBJ(std::string file, Mesh *mesh)
{
    // code

    if (!mesh)
    {
        std::cout << "Mesh pointer is null!\n";
        return false;
    }

    // Create one shared trilinear sampler for textures loaded by this MeshLoader.
    if (!trilinearSampler)
    {
        D3D11_SAMPLER_DESC samplerDesc{};
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDesc.MipLODBias = 0.0f;
        samplerDesc.MaxAnisotropy = 1;
        samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        samplerDesc.BorderColor[0] = 0.0f;
        samplerDesc.BorderColor[1] = 0.0f;
        samplerDesc.BorderColor[2] = 0.0f;
        samplerDesc.BorderColor[3] = 0.0f;
        samplerDesc.MinLOD = 0.0f;
        samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

        if (!Device || FAILED(Device->CreateSamplerState(&samplerDesc, &trilinearSampler)))
            return false;
    }

    std::vector<Group>      mGroups;
    std::vector<Materials>   mMaterials;
    std::vector<Vertex>     mVertices;
    std::vector<Vertex>     mNormals;
    std::vector<TexCoord>   mTexcoords;
    std::vector<TexCoord>   mAtlasTexCoords;
    std::vector<Triangle>   mTriangles;
    std::vector<Texture *>  mTextures;

    std::string mMtlLibName;
    std::string mPathModel = file;

    Vertex dummyVector;
    TexCoord dummyTexcoord;
    Triangle dummyTriangle;

    mVertices.push_back(dummyVector);
    mNormals.push_back(dummyVector);
    mTexcoords.push_back(dummyTexcoord);
    mTriangles.push_back(dummyTriangle);

    int numVertices = 0;
    int numIndices = 0;
    int TotalTriangles = 0;


    try
    {
        // open file
        FILE *fp = fopen(file.c_str(), "rt");
        if (!fp)
        {
            std::cout << "Could Not Open Obj File.Exitting Now...\n" << std::endl;

            return false;
        }

        // model data
        mPathModel = file;

        // make a default group
        // obj spec: The default group name is default
        unsigned int currentGroupIndex      = CreateGroup("default", mGroups);
        unsigned int currentSubGroupIndex   = CreateSubGroup("default", currentGroupIndex, mGroups);


        // group size > 0
        unsigned int currentMaterialIndex = 0; // default material

        // set default material
        Materials defaultMaterial;
        defaultMaterial.name = "default";
        defaultMaterial.id = 0;
        defaultMaterial.diffuse[0] = 0.8f;
        defaultMaterial.diffuse[1] = 0.8f;
        defaultMaterial.diffuse[2] = 0.8f;
        defaultMaterial.diffuse[3] = 1.0f;
        defaultMaterial.ambient[0] = 0.2f;
        defaultMaterial.ambient[1] = 0.2f;
        defaultMaterial.ambient[2] = 0.2f;
        defaultMaterial.ambient[3] = 1.0f;
        defaultMaterial.specular[0] = 0.0f;
        defaultMaterial.specular[1] = 0.0f;
        defaultMaterial.specular[2] = 0.0f;
        defaultMaterial.specular[3] = 1.0f;

        defaultMaterial.has_map_Kd = false;
        defaultMaterial.has_map_Ks = false;
        defaultMaterial.has_map_bump = false;
        defaultMaterial.index_map_Kd = 0;
        defaultMaterial.index_map_Ks = 0;
        defaultMaterial.index_map_bump = 0;
        mMaterials.push_back(defaultMaterial);

        bool m_bHasTexCoords = false;
        bool m_bHasNormals = false;
        bool m_bHasAtlasTexcoords = false;
        bool m_bNeedTangents = false;
        bool m_bHasTangents = false;

        char cLine[256]; // aline of the obj file

        // read until we hit the end of file
        while (!feof(fp))
        {
            // check the first char in the line
            int iStart = fgetc(fp);


            // if the first letter is v, it is either a vertex, a tex coord or a normal
            if (iStart == 'v')
            {
                // get the second char
                int iNext = fgetc(fp);
                Vector3D vTemp;
                Vector2D tTemp;

                // v: vertex
                if (iNext == ' ' || iNext == '\t')
                {
                    // read the whole line to advance
                    fgets(cLine, 256, fp);

                    // get the vertex coords
                    sscanf(cLine, " %f %f %f", &vTemp.x, &vTemp.y, &vTemp.z);
                    // add to the vertex array
                    mVertices.push_back(vTemp);
                }
                // vt: vertex texture coordinate
                else if (iNext == 't')
                {
                    // read the whole line to advance
                    fgets(cLine, 256, fp);

                    // get the vertex coords
                    sscanf(cLine, " %f %f", &tTemp.x, &tTemp.y);

                    // add to the vertex array
                    mTexcoords.push_back(tTemp);

                    m_bHasTexCoords = true;
                }
                // vn:: vertex normal
                else if (iNext == 'n')
                {
                    // read the whole line to advance
                    fgets(cLine, 256, fp);

                    // get the vertex coords
                    sscanf(cLine, " %f %f %f", &vTemp.x, &vTemp.y, &vTemp.z);

                    // add to the vertex array
                    mNormals.push_back(vTemp);

                    m_bHasNormals = true;
                }
                // not supported
                else
                {
                    // scan the line and discard it
                    fgets(cLine, 256, fp);
                }
            }
            // f: face
            else if (iStart == 'f')
            {

                // temp buffer ro hold vertex sIndices
                int iTemp[3][3];
                memset(iTemp, 0, 36);

                // read the whole line to advance
                fgets(cLine, 256, fp);

                // be default add al attributes i.e v vt vn
                // if some have v or just v vt or v vn then the missing one will get default value
                // make an empty triangle
                Triangle triangle;
                // 1
                triangle.vIndices[0] = 0;
                triangle.vtIndices[0] = 0;
                triangle.vnIndices[0] = 0;
                // 2
                triangle.vIndices[1] = 0;
                triangle.vtIndices[1] = 0;
                triangle.vnIndices[1] = 0;
                // 3
                triangle.vIndices[2] = 0;
                triangle.vtIndices[2] = 0;
                triangle.vnIndices[2] = 0;

                // v vt vn
                if (m_bHasTexCoords && m_bHasNormals)
                {
                    // debug
                    // std::cout << " Inside v vt vn" << std::endl;

                    // extract the face info
                    sscanf(cLine, " %i/%i/%i %i/%i/%i %i/%i/%i", &iTemp[0][0], &iTemp[1][0], &iTemp[2][0],
                           &iTemp[0][1], &iTemp[1][1], &iTemp[2][1],
                           &iTemp[0][2], &iTemp[1][2], &iTemp[2][2]);

                    // debug
                    // std::cout << " After scanf" << std::endl;

                    // 1
                    triangle.vIndices[0] = iTemp[0][0];
                    triangle.vtIndices[0] = iTemp[1][0];
                    triangle.vnIndices[0] = iTemp[2][0];
                    // point 2
                    triangle.vIndices[1] = iTemp[0][1];
                    triangle.vtIndices[1] = iTemp[1][1];
                    triangle.vnIndices[1] = iTemp[2][1];
                    // point 3
                    triangle.vIndices[2] = iTemp[0][2];
                    triangle.vtIndices[2] = iTemp[1][2];
                    triangle.vnIndices[2] = iTemp[2][2];

                }
                // v vt
                else if (m_bHasTexCoords && !m_bHasNormals)
                {

                    sscanf(cLine, " %i/%i %i/%i %i/%i", &iTemp[0][0], &iTemp[1][0],
                           &iTemp[0][1], &iTemp[1][1],
                           &iTemp[0][2], &iTemp[1][2]);

                    // 1
                    triangle.vIndices[0] = iTemp[0][0];
                    triangle.vtIndices[0] = iTemp[1][0];
                    // 2
                    triangle.vIndices[1] = iTemp[0][1];
                    triangle.vtIndices[1] = iTemp[1][1];
                    // 3
                    triangle.vIndices[2] = iTemp[0][2];
                    triangle.vtIndices[2] = iTemp[1][2];
                }
                // v vn - *need to see
                else if (!m_bHasTexCoords && m_bHasNormals)
                {

                    sscanf(cLine, " %i//%i %i//%i %i//%i", &iTemp[0][0], &iTemp[2][0],
                           &iTemp[0][1], &iTemp[2][1],
                           &iTemp[0][2], &iTemp[2][2]);
                    // 1
                    triangle.vIndices[0] = iTemp[0][0];
                    triangle.vnIndices[0] = iTemp[2][0];
                    // 2
                    triangle.vIndices[1] = iTemp[0][1];
                    triangle.vnIndices[1] = iTemp[2][1];
                    // 3
                    triangle.vIndices[2] = iTemp[0][2];
                    triangle.vnIndices[2] = iTemp[2][2];
                }
                // v
                else
                {

                    sscanf(cLine, " %i %i %i", &iTemp[0][0], &iTemp[0][1], &iTemp[0][2]);

                    // 1
                    triangle.vIndices[0] = iTemp[0][0];

                    // 2
                    triangle.vIndices[1] = iTemp[0][1];

                    // 3
                    triangle.vIndices[2] = iTemp[0][2];
                }

                // done with triangle

                // add triangle to mTriangles vector

                mTriangles.push_back(triangle);

                unsigned int triangleIndex = mTriangles.size() - 1;

                mGroups.at(currentGroupIndex).subGroup.at(currentSubGroupIndex).triangles.push_back(triangleIndex);
            }
            // o: object group
            else if (iStart == 'o')
            {

                // read the whole line to advance
                fgets(cLine, 256, fp);

                // remove new line
                char *temp = strtok(cLine, " ");
                const char *iTemp = strtok(temp, "\n");

                // size > 1
                currentGroupIndex = CreateGroup(iTemp, mGroups);

                // every sub obj may or may not have all v vt vn
                // so need to check per object from start
                m_bHasTexCoords = false;
                m_bHasNormals = false;

            }
            // g: sub group / material group
            else if (iStart == 'g')
            {

                // read the whole line to advance
                fgets(cLine, 256, fp);

                // remove new line
                char *temp = strtok(cLine, " ");
                const char *iTemp = strtok(temp, "\n");

                // pass const char * as argument to string as parameter
                currentSubGroupIndex = CreateSubGroup(iTemp, currentGroupIndex, mGroups);

                mGroups.at(currentGroupIndex).subGroup.at(currentSubGroupIndex).stride = mTriangles.size() - 1;

            }
            // usemtl : material name
            else if (iStart == 'u')
            {

                // read the whole line to advance
                fgets(cLine, 256, fp);

                char *temp = strtok(cLine, " ");
                temp = strtok(nullptr, " ");
                char *iTemp = strtok(temp, "\n");

                // debug
                // fprintf(gpFile, "\tusemtl : %s\n", iTemp);

                // size > 1
                currentMaterialIndex = FindOrCreateMaterial(iTemp, mMaterials);

                mGroups.at(currentGroupIndex).subGroup.at(currentSubGroupIndex).materialIndex = currentMaterialIndex;

            }
            // mtllib
            else if (iStart == 'm')
            {
                // read the whole line to advance
                fgets(cLine, 256, fp);

                char *temp = strtok(cLine, " ");
                temp = strtok(nullptr, " ");
                char *iTemp = strtok(temp, "\n");

                // mtlib : material library name
                // if(!tokens.at(0).compare("mtllib"))
                //{
                // size > 1
                mMtlLibName = iTemp;

                LoadMaterialLibrary(mMtlLibName, mMaterials, mPathModel, mTextures, m_bNeedTangents, trilinearSampler);

            }
            // skip
            else
            {
                // read the whole line to advance
                fgets(cLine, 256, fp);
            }
        } // tokens

        TotalTriangles += mTriangles.size();

        mesh->SetGroups(std::move(mGroups));
        mesh->SetMaterials(std::move(mMaterials));
        mesh->SetTextures(std::move(mTextures));
        mesh->SetVertices(std::move(mVertices));
        mesh->SetNormals(std::move(mNormals));
        mesh->SetTexcoords(std::move(mTexcoords));
        mesh->SetTriangles(std::move(mTriangles));
        
        //printLog(mesh);

        std::cout << m_bNeedTangents << std::endl;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        std::cout << e.what() << '\n';
    }


    return true;
}


Texture *MeshLoader::LoadTextureFromFile(const char *filePath, ID3D11SamplerState *sampler)
{
    // code

   Texture *texture = new Texture;

    if (D3DX11CreateTextureFromFileA(Device, filePath, nullptr, nullptr, &texture->texture, nullptr) != S_OK)
    {
        delete texture;
        return nullptr;
    }

    if (Device->CreateShaderResourceView(texture->texture, nullptr, &texture->shaderResourceView) != S_OK)
    {
        texture->texture->Release();
        texture->texture = nullptr;
        delete texture;
        return nullptr;
    }


    // texture->sampler = new DX11_SAMPLER;

    texture->sampler = sampler;

    return texture;
}


unsigned int MeshLoader::FindOrLoadTexture(std::string file, std::vector<Texture *> &mTextures, ID3D11SamplerState *sampler)
{
    if (!pathManager)
    {
        return UINT_MAX;
    }

    std::string texturePath = pathManager->GetPath("TEXTURES", file.c_str());

    if (texturePath.empty())
    {
        return UINT_MAX;
    }


    // check whether a texture with this filename has already been loaded
    for (unsigned int i = 0; i < mTextures.size(); i++)
    {
        if (!texturePath.compare(mTextures.at(i)->filename))
        {
            return i;
        }
    }

    // did not find texture
    // load it

    std::cout << "Texture File Path " << texturePath << std::endl;

    Texture *tex = LoadTextureFromFile(texturePath.c_str(), sampler);

    if (!tex)
    {
        return UINT_MAX;
    }

    int width = 0, height = 0;

    tex->filename = texturePath;
    tex->width    = width;
    tex->height   = height;

    mTextures.push_back(tex);

    return (mTextures.size() - 1);
}


unsigned int MeshLoader::FindOrCreateMaterial(const std::string &name, std::vector<Materials> &mMaterials)
{
    
    for (unsigned int i = 0; i < mMaterials.size(); i++)
    {
        if (!name.compare(mMaterials.at(i).name))
        {
            return i;
        }
    }


    try
    {
        Materials newMaterial{};
        newMaterial.name = name;
        newMaterial.id = static_cast<unsigned int>(mMaterials.size());

        // Set default values
        newMaterial.diffuse[0]  = newMaterial.diffuse[1]    = newMaterial.diffuse[2]    = 0.8f;
        newMaterial.diffuse[3]  = 1.0f;
        newMaterial.ambient[0]  = newMaterial.ambient[1]    = newMaterial.ambient[2]    = 0.2f;
        newMaterial.ambient[3]  = 1.0f;
        newMaterial.specular[0] = newMaterial.specular[1]   = newMaterial.specular[2]   = 0.0f;
        newMaterial.specular[3] = 1.0f;

        newMaterial.has_map_Kd      = false;
        newMaterial.has_map_Ks      = false;
        newMaterial.has_map_bump    = false;
        newMaterial.index_map_Kd    = 0;
        newMaterial.index_map_Ks    = 0;
        newMaterial.index_map_bump  = 0;

        mMaterials.push_back(newMaterial);

        return newMaterial.id;
    }
    catch (const std::bad_alloc &e)
    {
        std::cout << "Failed to add material '" << name << "': " << e.what() << std::endl;
    }

    return 0;
}


unsigned int MeshLoader::CreateSubGroup(const std::string &name, int index, std::vector<Group> &mGroups)
{
    if (index < 0 || static_cast<size_t>(index) >= mGroups.size())
    {
        std::cerr << "CreateSubGroup: invalid group index\n";
        std::cout << "CreateSubGroup: invalid group index\n";
        return 0;
    }

    SubGroup sgroup;
    sgroup.name = name;

    mGroups.at(index).subGroup.push_back(sgroup);

    return static_cast<size_t>(mGroups.at(index).subGroup.size() - 1);
}


unsigned int MeshLoader::CreateGroup(const std::string &name, std::vector<Group> &mGroups)
{
    try
    {
        Group group;
        group.name = name;

        mGroups.push_back(group);

        return mGroups.size() - 1;
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        std::cout << e.what() << '\n';
    }
    

    return 0;
}


std::string MeshLoader::GetDirectoryPath(std::string path)
{
    if (path.empty()) {
        return {};
    }

    const size_t found = path.find_last_of("/\\");
    std::string folder = (found != std::string::npos) ? path.substr(0, found) : "";

    return folder;
}


void MeshLoader::LoadMaterialLibrary(std::string file, std::vector<Materials> &mMaterials, std::string &mPathModel, std::vector<Texture *> &mTextures, bool &m_bNeedTangents, ID3D11SamplerState *sampler)
{
    // code

    if (mMaterials.empty()) {
        std::cout << "LoadMaterialLibrary: materials list is empty (no default material)" << std::endl;
        return;
    }


    std::string dirObj  = GetDirectoryPath(mPathModel);
    std::string dirMtl  = GetDirectoryPath(file);
    std::string mtlfile = dirObj + "/" + file;

    std::ifstream inFile(mtlfile.c_str());

    if (!inFile)
    {
        std::cout << "\t\t.mtl File Could Not Be Loaded.\n"
                  << std::endl;
        return;
    }

    Materials defaultMaterial = mMaterials.at(0);

    // now read in the data
    std::string line;
    while (getline(inFile, line))
    {
    

        std::stringstream lineStream(line);
        std::string token;
        std::vector<std::string> tokens;

        // get all tokens
        while (lineStream >> token)
        {
            tokens.push_back(token);
        }

        // if there are tokens
        if (!tokens.empty())
        {
            // process tokens

            if (!tokens.at(0).compare("newmtl"))
            {
                // tokens size > 1
                mMaterials.push_back(defaultMaterial);
                mMaterials.back().name = tokens.at(1);
            }
            // ambient reflectivity
            else if (!tokens.at(0).compare("Ka"))
            {
                // tokens size > 3
                mMaterials.back().ambient[0] = float(atof(tokens.at(1).c_str()));
                mMaterials.back().ambient[1] = float(atof(tokens.at(2).c_str()));
                mMaterials.back().ambient[2] = float(atof(tokens.at(3).c_str()));
            }
            // diffuse reflectivity
            else if (!tokens.at(0).compare("Kd"))
            {
                // tokens size > 3
                mMaterials.back().diffuse[0] = float(atof(tokens.at(1).c_str()));
                mMaterials.back().diffuse[1] = float(atof(tokens.at(2).c_str()));
                mMaterials.back().diffuse[2] = float(atof(tokens.at(3).c_str()));
            }
            // specular reflectivity
            else if (!tokens.at(0).compare("Ks"))
            {
                // tokens size > 3
                mMaterials.back().specular[0] = float(atof(tokens.at(1).c_str()));
                mMaterials.back().specular[1] = float(atof(tokens.at(2).c_str()));
                mMaterials.back().specular[2] = float(atof(tokens.at(3).c_str()));
            }
            // diffuse texture map
            else if (!tokens.at(0).compare("map_Kd"))
            {
                // size > 1
                mMaterials.back().index_map_Kd  = FindOrLoadTexture(tokens.at(1), mTextures, sampler);
                mMaterials.back().has_map_Kd    = true;
            }
            // specular texture map
            else if (!tokens.at(0).compare("map_Ks"))
            {
                // size > 1
                mMaterials.back().index_map_Ks  = FindOrLoadTexture(tokens.at(1), mTextures, sampler);
                mMaterials.back().has_map_Ks    = true;
            }
            // normal map / bump map
            else if (!tokens.at(0).compare("map_Bump"))
            {
                // size > 1
                mMaterials.back().index_map_bump = FindOrLoadTexture(tokens.at(1), mTextures, sampler);
                mMaterials.back().has_map_bump   = true;

                m_bNeedTangents = true;
            }
        }
    }
}


void MeshLoader::PrintMeshInfo(Mesh *mesh)
{
    std::cout << "-------------------------------------------" << std::endl;

    
    // skip default group

    // for (unsigned int g = 0; g < mesh->GetGroups().size(); g++)
    // {
    //     Group currentGroup = mesh->GetGroups().at(g);

    //     std::cout << std::endl;
    //     std::cout << "Group Index          : " << g << std::endl;
    //     std::cout << "Group Name           : " << currentGroup.name.c_str() << std::endl;
    //     std::cout << "Total Sub Groups     : " << (int)currentGroup.subGroup.size() << std::endl;
    //     std::cout << "Material Size        : " << mesh->pMaterials.size() << std::endl;
    //     std::cout << std::endl;

    //     Material currentMaterial = mesh->pMaterials.at(0);

    //     for (unsigned int i = 0; i < currentGroup.subGroup.size(); i++)
    //     {
    //         std::cout << " Sub Group-----------------------" << std::endl;
    //         std::cout << " Index            : " << i << std::endl;
    //         std::cout << " Name             : " << currentGroup.subGroup.at(i).name.c_str() << std::endl;
    //         std::cout << " Material Index   : " << (int)currentGroup.subGroup.at(i).materialIndex << std::endl;
    //         std::cout << " Triangles        : " << (int)currentGroup.subGroup.at(i).triangles.size() << std::endl;
    //         std::cout << " Stride           : " << currentGroup.subGroup.at(i).stride << std::endl;

    //         Material currentMaterial = mesh->pMaterials[currentGroup.subGroup.at(i).materialIndex];

    //         std::cout << " usemtl           : " << currentMaterial.name.c_str() << std::endl;
    //         std::cout << " Has map Kd       : " << ((int)(currentMaterial.has_map_Kd) ? "true" : "false") << std::endl;
    //         std::cout << " Has map Ks       : " << ((int)(currentMaterial.has_map_Ks) ? "true" : "false") << std::endl;
    //         std::cout << std::endl;
    //     }

    //     std::cout << "--------------------------------" << std::endl;
    // }

    std::cout << "-------------------------------------------" << std::endl;
}

void MeshLoader::SetPathManager(PathManager* manager)
{
    pathManager = manager;
}

void MeshLoader::Deallocate()
{
    if (trilinearSampler)
    {
        trilinearSampler->Release();

        trilinearSampler = nullptr;
    }
}