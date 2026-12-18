
#ifndef SCENE_H
#define SCENE_H

#include <vector>
#include <string>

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

#include "SceneObject.h"
#include "Camera.h"
#include "PointLight.h"
#include "DirectionalLight.h"
#include "Physics.h"
#include "Audio.h"
#include "LampLight.h"
#include <vector>

class Renderer;
class MeshRenderer;
class MeshLoader;
class PathManager;

class Scene
{
private:

    bool isPrepared = false;

    std::vector<SceneObject> objects;

    float cameraFOV = 50.0f;
    float cameraNear = 2.0f;
    float cameraFar = 10000.0f;
    Vector3D directionalLightPosition = Vector3D(-5.0f, -5.0f, 7.0f);
    Color directionalLightColor = Color(1.0f, 1.0f, 1.0f);
    float directionalLightIntensity = 1.9f;
    Vector3D pointLightPosition = Vector3D(10.0f, 0.0f, -10.0f);
    float pointLightRange = 1000.0f;
    Color pointLightColor = Color(1.0f, 1.0f, 1.0f);
    float pointLightIntensity = 2.5f;

    // Lamp Light Settings
    Vector3D lampLightPosition = Vector3D(0.0f, 0.0f, 0.0f);
    Vector3D lampLightAmbient = Vector3D(0.0f, 0.0f, 0.0f);
    Vector3D lampLightDiffuse = Vector3D(0.0f, 0.0f, 0.0f);
    Vector3D lampLightSpecular = Vector3D(0.0f, 0.0f, 0.0f);

    float lampLightConstant = 1.0f;
    float lampLightLinear = 0.0f;
    float lampLightQuadratic = 0.0f;

    // Runtime scene components.
    Camera camera;
    PointLight pointLight;
    DirectionalLight directionalLight;
    Physics physics;
    Audio audio;
    LampLight lampLight;

    void RenderSceneObjects(void);

public:

    void AddObject(const std::string& modelPath);

    SceneObject* GetObject(unsigned int index);

    unsigned int GetObjectCount() const;

    bool LoadObjects(MeshLoader* meshLoader, MeshRenderer* meshRenderer, PathManager* pathManager);

    bool PrepareActiveScene(Renderer* renderer, MeshLoader* meshLoader, MeshRenderer* meshRenderer);

    void SetCameraSettings(float fov, float nearPlane, float farPlane);

    void SetDirectionalLightSettings(const Vector3D& position, const Color& color, float intensity);

    void SetPointLightSettings(const Vector3D& position, float range, const Color& color, float intensity);

    void SetLampLightSettings(const Vector3D& position, const Vector3D& ambient, const Vector3D& diffuse, const Vector3D& specular,
                              float constant, float linear, float quadratic);
    Camera* GetCamera();

    PointLight* GetPointLight();

    LampLight* GetLampLight();

    DirectionalLight* GetDirectionalLight();



    void Resize(unsigned int width, unsigned int height);

    bool IsPrepared() const;

    Physics *GetPhysics();
    
    Audio* GetAudio();

    void RenderMeshOnly(Renderer* renderer);


    void Deallocate();
};

#endif
