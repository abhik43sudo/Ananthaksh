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

#include "SceneLoader.h"
#include "Scene.h"
#include "SceneObject.h"
#include "Vector3D.h"
#include "stdafx.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include "PathManager.h"


bool SceneLoader::ReadScalar(const std::string& line, const char* expectedKeyword, float& value)
{
    std::istringstream stream(line);

    std::string keyword;

    return (stream >> keyword >> value) && keyword == expectedKeyword;
}


bool SceneLoader::ReadInteger(const std::string& line, const char* expectedKeyword, int& value)
{
    std::istringstream stream(line);

    std::string keyword;

    return (stream >> keyword >> value) && keyword == expectedKeyword;
}


bool SceneLoader::ReadTriple(const std::string& line, const char* expectedKeyword, float& x, float& y, float& z)
{
    std::istringstream stream(line);
    
    std::string keyword;

    return (stream >> keyword >> x >> y >> z) && keyword == expectedKeyword;
}


bool SceneLoader::ReadColor(const std::string& line, float& r, float& g, float& b)
{
    return ReadTriple(line, "Color", r, g, b);
}


bool SceneLoader::ReadModelPath(const std::string& line, std::string& path, ModelFormat& format)
{
    const std::string keyword = "MODEL";

    if (line.compare(0, keyword.size(), keyword) != 0)
    {
        return false;
    }

    std::string value = line.substr(keyword.size());

    const std::string::size_type first = value.find_first_not_of(" \t");

    if (first == std::string::npos)
    {
        return false;
    }

    value = value.substr(first);

    if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
    {
        value = value.substr(1, value.size() - 2);
    }

    if (value.empty())
    {
        return false;
    }

    // Identify file extension.

    const std::string::size_type dot = value.find_last_of('.');

    const std::string::size_type slash = value.find_last_of("/\\");

    if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
    {
        return false;
    }

    std::string extension = value.substr(dot);

    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        });

    std::cout << "Extension " << std::endl;
    
    if (extension == ".obj")
    {
        format = ModelFormat::OBJ;
    }
    else if (extension == ".gltf")
    {
        format = ModelFormat::GLTF;
    }
    else if (extension == ".glb")
    {
        format = ModelFormat::GLB;
    }
    else if (extension == ".svg")
    {
        format = ModelFormat::SVG;
    }
    else
    {
        return false;
    }

    // Resolve model path

    path = this->pathManager->GetPath("MODELS", value.c_str());

    if (path.empty())
    {
        return false;
    }

    return true;
}

bool SceneLoader::ReadPhysicsType(const std::string& line, PhysicsType& type)
{

    std::istringstream stream(line);
    std::string keyword;
    std::string value;

    if (!(stream >> keyword >> value) || keyword != "PHYSICS")
    {
        return false;
    }

    if (value == "STATIC")
    {
        type = PhysicsType::STATIC;
    }
    else if (value == "DYNAMIC")
    {
        type = PhysicsType::DYNAMIC;
    }
    else if (value == "NONE")
    {
        type = PhysicsType::NONE;
    }
    else
    {
        return false;
    }


    return true;
}

bool SceneLoader::AddCurrentObject( Scene* scene,
                                    int objectIndex,
                                    int modelIndex,
                                    float translationX,
                                    float translationY,
                                    float translationZ,
                                    float objectScale,
                                    float rotationX,
                                    float rotationY,
                                    float rotationZ,
                                    const std::string& modelPath,
                                    ModelFormat modelFormat,
                                    bool hasM,
                                    bool hasT,
                                    bool hasS,
                                    bool hasR,
                                    bool hasModel,
                                    PhysicsType physicsType,
                                    bool hasPhysics)
{
    if (objectIndex < 0)
    {
        return true;
    }

    if (!scene || !hasM || !hasT || !hasS || !hasR || !hasModel || !hasPhysics)
    {
        return false;
    }
    
    // Validate M against OBJECT index.

    if (modelIndex != objectIndex)
    {
        return false;
    }

    // Objects must be added sequentially, starting from index 0.

    if (objectIndex != static_cast<int>(scene->GetObjectCount()))
    {
        return false;
    }

    // Create SceneObject.

    scene->AddObject(modelPath);

    SceneObject* object = scene->GetObject(static_cast<unsigned int>(objectIndex));

    if (!object)
    {
        return false;
    }

    object->SetModelFormat(modelFormat);

    // Set object transformations.

    object->SetTranslation(Vector3D(translationX, translationY, translationZ));

    object->SetScale(objectScale);

    object->SetRotation(Vector3D(rotationX, rotationY, rotationZ));

    object->SetPhysicsType(physicsType);

    
    return true;
}

void SceneLoader::SetPathManager(PathManager* manager)
{
    pathManager = manager;
}

bool SceneLoader::LoadScene(const char* szFilename, Scene* scene)
{
    //  std::cout << "[SceneLoader] LoadScene BEGIN" << std::endl;

    if (szFilename == nullptr)
    {
        //  std::cout << "[SceneLoader][ERROR] Filename is null" << std::endl;
        return false;
    }

    if (scene == nullptr)
    {
        //  std::cout << "[SceneLoader][ERROR] Scene pointer is null" << std::endl;
        return false;
    }

    //  std::cout << "[SceneLoader] Scene file: " << szFilename << std::endl;
    //  std::cout << "[SceneLoader] Existing scene object count: "<< scene->GetObjectCount() << std::endl;

    std::ifstream file(szFilename);

    if (!file.is_open())
    {
        //  std::cout << "[SceneLoader][ERROR] Could not open scene file: " << szFilename << std::endl;
        return false;
    }

    // Default scene settings. File values replace these defaults.
    float cameraFOV = 50.0f;
    float cameraNear = 2.0f;
    float cameraFar = 10000.0f;

    float directionalX = -5.0f;
    float directionalY = -5.0f;
    float directionalZ = 7.0f;
    float directionalR = 1.0f;
    float directionalG = 1.0f;
    float directionalB = 1.0f;
    float directionalIntensity = 1.9f;

    float pointX = 10.0f;
    float pointY = 0.0f;
    float pointZ = -10.0f;
    float pointRange = 1000.0f;
    float pointR = 1.0f;
    float pointG = 1.0f;
    float pointB = 1.0f;
    float pointIntensity = 2.5f;

    // Lamp Light
    float lampX = 0.0f;
    float lampY = 0.0f;
    float lampZ = 0.0f;

    float lampAmbientR = 0.0f;
    float lampAmbientG = 0.0f;
    float lampAmbientB = 0.0f;

    float lampDiffuseR = 0.0f;
    float lampDiffuseG = 0.0f;
    float lampDiffuseB = 0.0f;

    float lampSpecularR = 0.0f;
    float lampSpecularG = 0.0f;
    float lampSpecularB = 0.0f;

    float lampConstant = 1.0f;
    float lampLinear = 0.0f;
    float lampQuadratic = 0.0f;

    int objectCount = -1;
    int currentObjectIndex = -1;
    int currentModelIndex = -1;

    float translationX = 0.0f;
    float translationY = 0.0f;
    float translationZ = 0.0f;
    float objectScale = 1.0f;
    float rotationX = 0.0f;
    float rotationY = 0.0f;
    float rotationZ = 0.0f;

    bool hasM = false;
    bool hasT = false;
    bool hasS = false;
    bool hasR = false;
    bool hasModel = false;

    std::string modelPath;
    ModelFormat modelFormat = ModelFormat::UNKNOWN;
    std::string line;

    PhysicsType physicsType = PhysicsType::NONE;
    bool hasPhysics = false;

    enum Section
    {
        SECTION_NONE,
        SECTION_CAMERA,
        SECTION_DIRECTIONAL_LIGHT,
        SECTION_POINT_LIGHT,
        SECTION_LAMP_LIGHT,
        SECTION_OBJECT
    };

    Section section = SECTION_NONE;

    bool hasCamera = false;
    bool hasDirectionalLight = false;
    bool hasPointLight = false;
    bool hasLampLight = false;

    unsigned int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;

        const std::string::size_type first = line.find_first_not_of(" \t\r");

        if (first == std::string::npos)
        {
            continue;
        }

        line = line.substr(first);

        if (line[0] == '#')
        {
            continue;
        }

        if (line == "CAMERA")
        {
            section = SECTION_CAMERA;
            hasCamera = true;
            //  std::cout << "[SceneLoader] Line " << lineNumber << ": CAMERA section" << std::endl;
            continue;
        }

        if (line == "DIRECTIONAL_LIGHT")
        {
            section = SECTION_DIRECTIONAL_LIGHT;
            hasDirectionalLight = true;
            //  std::cout << "[SceneLoader] Line " << lineNumber << ": DIRECTIONAL_LIGHT section" << std::endl;
            continue;
        }

        if (line == "POINT_LIGHT")
        {
            section = SECTION_POINT_LIGHT;
            hasPointLight = true;
            //  std::cout << "[SceneLoader] Line " << lineNumber << ": POINT_LIGHT section" << std::endl;
            continue;
        }

        if (line == "LAMP_LIGHT")
        {
            section = SECTION_LAMP_LIGHT;
            hasLampLight = true;
            //  std::cout << "[SceneLoader] Line " << lineNumber << ": LAMP_LIGHT section" << std::endl;
            continue;
        }

        if (line.compare(0, 13, "OBJECT_COUNT ") == 0)
        {
            if (!ReadInteger(line, "OBJECT_COUNT", objectCount) ||
                objectCount < 0)
            {
                //  std::cout << "[SceneLoader][ERROR] Invalid OBJECT_COUNT at line " << lineNumber << ": " << line << std::endl;
                return false;
            }

            //  std::cout << "[SceneLoader] Expected object count: " << objectCount << std::endl;

            section = SECTION_NONE;
            continue;
        }

        if (line.compare(0, 7, "OBJECT ") == 0)
        {
            //  std::cout << "[SceneLoader] Line " << lineNumber << ": Starting new object. Previous object index: " << currentObjectIndex << std::endl;

            if (!AddCurrentObject(scene,
                                  currentObjectIndex,
                                  currentModelIndex,
                                  translationX,
                                  translationY,
                                  translationZ,
                                  objectScale,
                                  rotationX,
                                  rotationY,
                                  rotationZ,
                                  modelPath,
                                  modelFormat,
                                  hasM,
                                  hasT,
                                  hasS,
                                  hasR,
                                  hasModel,
                                  physicsType,
                                  hasPhysics))
            {
                        //  std::cout << "[SceneLoader][ERROR] Failed to add previous object."
                        //   << " index=" << currentObjectIndex
                        //   << " modelIndex=" << currentModelIndex
                        //   << " sceneObjectCount=" << scene->GetObjectCount()
                        //   << " flags(M,T,S,R,MODEL)="
                        //   << hasM << "," << hasT << "," << hasS << ","
                        //   << hasR << "," << hasModel
                        //   << " modelPath=" << modelPath << std::endl;
                return false;
            }

            //  std::cout << "[SceneLoader] Object committed. Scene object count: " << scene->GetObjectCount() << std::endl;

            std::istringstream stream(line);
            std::string keyword;

            if (!(stream >> keyword >> currentObjectIndex) || currentObjectIndex < 0)
            {
                //  std::cout << "[SceneLoader][ERROR] Invalid OBJECT declaration at line " << lineNumber << ": " << line << std::endl;
                return false;
            }

            //  std::cout << "[SceneLoader] Parsing OBJECT " << currentObjectIndex << std::endl;

            if (currentObjectIndex != static_cast<int>(scene->GetObjectCount()))
            {
                //  std::cout << "[SceneLoader][ERROR] Object index mismatch at line " << lineNumber << ". File index=" << currentObjectIndex << ", scene count=" << scene->GetObjectCount() << std::endl;
                return false;
            }

            currentModelIndex = -1;

            translationX = 0.0f;
            translationY = 0.0f;
            translationZ = 0.0f;
            objectScale = 1.0f;
            rotationX = 0.0f;
            rotationY = 0.0f;
            rotationZ = 0.0f;

            hasM = false;
            hasT = false;
            hasS = false;
            hasR = false;
            hasModel = false;

            physicsType = PhysicsType::NONE;
            hasPhysics = false;

            modelPath.clear();
            modelFormat = ModelFormat::UNKNOWN;
            section = SECTION_OBJECT;
            continue;
        }

        switch (section)
        {
            case SECTION_CAMERA:

                if (line.compare(0, 4, "FOV ") == 0)
                {
                    if (!ReadScalar(line, "FOV", cameraFOV))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid FOV at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Camera FOV: " << cameraFOV << std::endl;
                }
                else if (line.compare(0, 5, "NEAR ") == 0)
                {
                    if (!ReadScalar(line, "NEAR", cameraNear))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid NEAR at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Camera NEAR: " << cameraNear << std::endl;
                }
                else if (line.compare(0, 4, "FAR ") == 0)
                {
                    if (!ReadScalar(line, "FAR", cameraFar))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid FAR at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Camera FAR: " << cameraFar << std::endl;
                }

                break;

            case SECTION_DIRECTIONAL_LIGHT:

                if (line.compare(0, 9, "POSITION ") == 0)
                {
                    if (!ReadTriple(line, "POSITION",
                                    directionalX, directionalY, directionalZ))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid directional light POSITION at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Directional light position: " << directionalX << ", " << directionalY << ", " << directionalZ << std::endl;
                }
                else if (line.compare(0, 6, "Color ") == 0)
                {
                    if (!ReadColor(line, directionalR, directionalG, directionalB))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid directional light Color at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Directional light color: " << directionalR << ", " << directionalG << ", " << directionalB << std::endl;
                }
                else if (line.compare(0, 10, "INTENSITY ") == 0)
                {
                    if (!ReadScalar(line, "INTENSITY", directionalIntensity))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid directional light INTENSITY at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Directional light intensity: " << directionalIntensity << std::endl;
                }

                break;

            case SECTION_POINT_LIGHT:

                if (line.compare(0, 9, "POSITION ") == 0)
                {
                    if (!ReadTriple(line, "POSITION", pointX, pointY, pointZ))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid point light POSITION at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Point light position: " << pointX << ", " << pointY << ", " << pointZ << std::endl;
                }
                else if (line.compare(0, 6, "RANGE ") == 0)
                {
                    if (!ReadScalar(line, "RANGE", pointRange))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid point light RANGE at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Point light range: " << pointRange << std::endl;
                }
                else if (line.compare(0, 6, "Color ") == 0)
                {
                    if (!ReadColor(line, pointR, pointG, pointB))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid point light Color at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Point light color: " << pointR << ", " << pointG << ", " << pointB << std::endl;
                }
                else if (line.compare(0, 10, "INTENSITY ") == 0)
                {
                    if (!ReadScalar(line, "INTENSITY", pointIntensity))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid point light INTENSITY at line " << lineNumber << std::endl;
                        return false;
                    }
                    //  std::cout << "[SceneLoader] Point light intensity: " << pointIntensity << std::endl;
                }

                break;


            case SECTION_LAMP_LIGHT:

                if (line.rfind("POSITION ", 0) == 0)
                {
                    if (!ReadTriple(line, "POSITION", lampX, lampY, lampZ))
                        return false;
                }
                else if (line.rfind("AMBIENT ", 0) == 0)
                {
                    if (!ReadTriple(line, "AMBIENT", lampAmbientR, lampAmbientG, lampAmbientB))
                        return false;
                }
                else if (line.rfind("DIFFUSE ", 0) == 0)
                {
                    if (!ReadTriple(line, "DIFFUSE", lampDiffuseR, lampDiffuseG, lampDiffuseB))
                        return false;
                }
                else if (line.rfind("SPECULAR ", 0) == 0)
                {
                    if (!ReadTriple(line, "SPECULAR", lampSpecularR, lampSpecularG, lampSpecularB))
                        return false;
                }
                else if (line.rfind("ATTENUATION ", 0) == 0)
                {
                    if (!ReadTriple(line, "ATTENUATION", lampConstant, lampLinear, lampQuadratic))
                        return false;
                }

                break;


            case SECTION_OBJECT:

                if (line.compare(0, 2, "M ") == 0)
                {
                    if (!ReadInteger(line, "M", currentModelIndex))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid M at line "<< lineNumber << std::endl;
                        return false;
                    }

                    hasM = true;
                    //  std::cout << "[SceneLoader] OBJECT " << currentObjectIndex << " model index: " << currentModelIndex << std::endl;
                }
                else if (line.compare(0, 2, "T ") == 0)
                {
                    if (!ReadTriple(line, "T", translationX, translationY, translationZ))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid T at line " << lineNumber << std::endl;
                        return false;
                    }

                    hasT = true;
                    //  std::cout << "[SceneLoader] OBJECT " << currentObjectIndex << " translation: " << translationX << ", " << translationY << ", " << translationZ << std::endl;
                }
                else if (line.compare(0, 2, "S ") == 0)
                {
                    if (!ReadScalar(line, "S", objectScale))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid S at line " << lineNumber << std::endl;
                        return false;
                    }

                    hasS = true;
                    //  std::cout << "[SceneLoader] OBJECT " << currentObjectIndex << " scale: " << objectScale << std::endl;
                }
                else if (line.compare(0, 2, "R ") == 0)
                {
                    if (!ReadTriple(line, "R", rotationX, rotationY, rotationZ))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Invalid R at line " << lineNumber << std::endl;
                        return false;
                    }

                    hasR = true;
                    //  std::cout << "[SceneLoader] OBJECT " << currentObjectIndex << " rotation: " << rotationX << ", " << rotationY << ", " << rotationZ << std::endl;
                }
                else if (line.compare(0, 6, "MODEL ") == 0)
                {
                    if (!ReadModelPath(line, modelPath, modelFormat))
                    {
                        //  std::cout << "[SceneLoader][ERROR] Failed to resolve MODEL at line " << lineNumber << std::endl;
                        return false;
                    }

                    hasModel = true;
                    //  std::cout << "[SceneLoader] OBJECT " << currentObjectIndex << " model path: " << modelPath << std::endl;
                }
                else if (line.compare(0, 8, "PHYSICS ") == 0)
                {
                    if (!ReadPhysicsType(line, physicsType))
                    {
                        // std::cout << "[SceneLoader][ERROR] Failed to read physics type " << lineNumber << std::endl;
                        return false;
                    }

                    hasPhysics = true;
                }

                break;

            default:
                break;
        }
    }

    //  std::cout << "[SceneLoader] End of file reached at line " << lineNumber << std::endl;
    //  std::cout << "[SceneLoader] Committing final object index: " << currentObjectIndex << std::endl;

    if (!AddCurrentObject(scene,
                          currentObjectIndex,
                          currentModelIndex,
                          translationX,
                          translationY,
                          translationZ,
                          objectScale,
                          rotationX,
                          rotationY,
                          rotationZ,
                          modelPath,
                          modelFormat,
                          hasM,
                          hasT,
                          hasS,
                          hasR,
                          hasModel,
                          physicsType,
                          hasPhysics))
    {
                //  std::cout << "[SceneLoader][ERROR] Failed to add final object."
                //   << " index=" << currentObjectIndex
                //   << " modelIndex=" << currentModelIndex
                //   << " sceneObjectCount=" << scene->GetObjectCount()
                //   << " flags(M,T,S,R,MODEL)="
                //   << hasM << "," << hasT << "," << hasS << ","
                //   << hasR << "," << hasModel
                //   << " modelPath=" << modelPath << std::endl;
        return false;
    }

    file.close();

    //  std::cout << "[SceneLoader] Final scene object count: " << scene->GetObjectCount() << std::endl;
    //  std::cout << "[SceneLoader] OBJECT_COUNT from file: " << objectCount << std::endl;

    if (objectCount < 0 || objectCount != static_cast<int>(scene->GetObjectCount()))
    {
        //  std::cout << "[SceneLoader][ERROR] OBJECT_COUNT mismatch. File=" << objectCount << ", loaded=" << scene->GetObjectCount() << std::endl;
        return false;
    }

    if (hasCamera)
    {
        //  std::cout << "[SceneLoader] Applying camera settings" << std::endl;
        scene->SetCameraSettings(cameraFOV, cameraNear, cameraFar);
    }

    if (hasDirectionalLight)
    {
        //  std::cout << "[SceneLoader] Applying directional light settings" << std::endl;
        scene->SetDirectionalLightSettings(
            Vector3D(directionalX, directionalY, directionalZ),
            Color(directionalR, directionalG, directionalB),
            directionalIntensity);
    }

    if (hasPointLight)
    {
        //  std::cout << "[SceneLoader] Applying point light settings" << std::endl;
        scene->SetPointLightSettings(
            Vector3D(pointX, pointY, pointZ),
            pointRange,
            Color(pointR, pointG, pointB),
            pointIntensity);
    }


    if (hasLampLight)
    {
        //  std::cout << "[SceneLoader] Applying point light settings" << std::endl;
        scene->SetLampLightSettings(
            Vector3D(lampX, lampY, lampZ),
            Vector3D(lampAmbientR, lampAmbientG, lampAmbientB),
            Vector3D(lampDiffuseR, lampDiffuseG, lampDiffuseB),
            Vector3D(lampSpecularR, lampSpecularG, lampSpecularB),
            lampConstant,
            lampLinear,
            lampQuadratic);
    }


    //  std::cout << "[SceneLoader] LoadScene SUCCESS. Loaded objects: " << scene->GetObjectCount() << std::endl;

    return true;
}
