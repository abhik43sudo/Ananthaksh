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

#ifndef PHYSICS_H
#define PHYSICS_H

#include "btBulletDynamicsCommon.h"
#include <vector>
#include <d3d11.h>
#include <DirectXMath.h>
#include "Matrix4x4.h"

class btTriangleMesh;
class btCollisionShape;
class btRigidBody;
class btMotionState;

class btDefaultCollisionConfiguration;
class btCollisionDispatcher;
class btBroadphaseInterface;
class btSequentialImpulseConstraintSolver;
class btDiscreteDynamicsWorld;

class SceneObject;


struct PHYSICS_CONSTANT_BUFFER
{
    Matrix4x4 physicsWorldMatrix;
};

class Physics
{
private:

    btDefaultCollisionConfiguration* collisionConfiguration = nullptr;
    btCollisionDispatcher* dispatcher = nullptr;
    btBroadphaseInterface* broadphase = nullptr;
    btSequentialImpulseConstraintSolver* solver = nullptr;
    btDiscreteDynamicsWorld* dynamicsWorld = nullptr;

    std::vector<btTriangleMesh*> triangleMeshes;
    std::vector<btCollisionShape*> collisionShapes;
    std::vector<btMotionState*> motionStates;
    std::vector<btRigidBody*> rigidBodies;

    ID3D11Buffer* physicsConstantBuffer = nullptr;

    btTransform GetObjectTransform(SceneObject* object);

    std::vector<SceneObject*> sceneObjects;

    bool CreatePhysicsConstantBuffer(void);

    bool physicsEnabled = false;

    std::vector<btTransform> initialTransforms;

    std::vector<btRigidBody*> dynamicRigidBodies;
    
    bool cubeGridContact = false;
    
    bool IsCubeGridContact();
    
public:

    bool Initialize();

    void Update(float deltaTime);

    void Deallocate();

    btTriangleMesh* Physics::CreateTriangleMesh(SceneObject* object);

    btDiscreteDynamicsWorld* GetDynamicsWorld();

    bool CreateStaticMesh(SceneObject* object);

    bool CreateDynamicMesh(SceneObject* object, float mass);

    void UpdateSceneObjects(void);

    bool UpdatePhysicsConstantBuffer(btRigidBody* body);

    btRigidBody* GetRigidBody(unsigned int index);

    ID3D11Buffer* GetPhysicsConstantBuffer();

    void SetPhysicsEnabled(bool enabled);

    bool IsPhysicsEnabled() const;

    void ResetPhysics();
};

#endif