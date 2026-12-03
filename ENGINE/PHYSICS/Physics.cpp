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

#include "Physics.h"
#include "SceneObject.h"
#include "btBulletDynamicsCommon.h"
#include <chrono>
#include "Audio.h"
#include "stdafx.h"

bool Physics::Initialize()
{
    if (dynamicsWorld)
    {
        return true;
    }

    collisionConfiguration = new btDefaultCollisionConfiguration();

    if (!collisionConfiguration)
    {
        Deallocate();

        return false;
    }

    dispatcher = new btCollisionDispatcher(collisionConfiguration);

    if (!dispatcher)
    {
        Deallocate();

        return false;
    }


    broadphase = new btDbvtBroadphase();

    if (!broadphase)
    {
        Deallocate();

        return false;
    }


    solver = new btSequentialImpulseConstraintSolver();

    if (!solver)
    {
        Deallocate();

        return false;
    }


    dynamicsWorld = new btDiscreteDynamicsWorld(dispatcher, broadphase, solver, collisionConfiguration);


    if (!dynamicsWorld)
    {
        Deallocate();

        return false;
    }


    dynamicsWorld->setGravity(btVector3(0.0f, -9.81f, 0.0f));


    if (!CreatePhysicsConstantBuffer())
    {
        Deallocate();

        return false;
    }

    

    return true;

}


void Physics::Update(float deltaTime)
{
    if (!physicsEnabled)
    {
        return;
    }

    if (!dynamicsWorld || deltaTime <= 0.0f)
    {
        return;
    }

    // Update Bullet physics simulation.

    dynamicsWorld->stepSimulation(deltaTime, 10);

    // Detect cube-grid collision.

    bool currentCubeGridContact = IsCubeGridContact();

    if (currentCubeGridContact && !cubeGridContact)
    {
        std::cout << "Cube Collided With Grid" << std::endl;

        Audio::Play_Impact_Audio();
    }

    cubeGridContact = currentCubeGridContact;

    // Update scene objects.

    UpdateSceneObjects();
}


void Physics::SetPhysicsEnabled(bool enabled)
{
    if (enabled && !physicsEnabled)
    {
        // Establish existing contacts before simulation starts.

        if (dynamicsWorld)
        {
            dynamicsWorld->performDiscreteCollisionDetection();

            cubeGridContact = IsCubeGridContact();
        }
    }

    if (!enabled && physicsEnabled)
    {
        ResetPhysics();

        cubeGridContact = false;
    }

    physicsEnabled = enabled;
}

bool Physics::IsPhysicsEnabled() const
{
    return physicsEnabled;
}

bool Physics::IsCubeGridContact()
{
    if (!dynamicsWorld)
    {
        return false;
    }

    int numManifolds = dynamicsWorld->getDispatcher()->getNumManifolds();

    for (int i = 0; i < numManifolds; i++)
    {
        btPersistentManifold* manifold = dynamicsWorld->getDispatcher()->getManifoldByIndexInternal(i);


        const btRigidBody* bodyA = static_cast<const btRigidBody*>(manifold->getBody0());

        const btRigidBody* bodyB = static_cast<const btRigidBody*>(manifold->getBody1());


        const char* a = (const char*)bodyA->getUserPointer();

        const char* b = (const char*)bodyB->getUserPointer();

        if (!a || !b)
        {
            continue;
        }

        bool cubeGridPair =
            (strcmp(a, "CUBE") == 0 && strcmp(b, "GRID") == 0) ||
            (strcmp(a, "GRID") == 0 && strcmp(b, "CUBE") == 0);

        if (!cubeGridPair)
        {
            continue;
        }

        for (int j = 0; j < manifold->getNumContacts(); j++)
        {
            const btManifoldPoint& pt = manifold->getContactPoint(j);

            if (pt.getDistance() < 0.0f)
            {
                return true;
            }
        }
    }

    return false;
}

bool Physics::UpdatePhysicsConstantBuffer(btRigidBody* body)
{
    if (!physicsConstantBuffer || !body)
    {
        return false;
    }


    Matrix4x4 xRotMatrix, yRotMatrix, zRotMatrix;
    Matrix4x4 transMatrix, rotMatrix;

    btVector3 pos;
    btQuaternion rot;
    Vector3D position;

    btTransform transform = body->getWorldTransform();

    pos = transform.getOrigin();

    rot = transform.getRotation();

    Matrix4x4 physicsWorldMatrix;

    physicsWorldMatrix.LoadIdentity();

    xRotMatrix.SetRotation(Vector3D(0.0f, 1.0f, 0.0f), -rot.getX());

    yRotMatrix.SetRotation(Vector3D(1.0f, 0.0f, 0.0f), rot.getY());

    zRotMatrix.SetRotation(Vector3D(0.0f, 0.0f, 1.0f), rot.getZ());

    position = Vector3D(pos.getX(), pos.getY(), pos.getZ());


    transMatrix.SetTranslation(position);


    rotMatrix = zRotMatrix * yRotMatrix * xRotMatrix;

    physicsWorldMatrix = rotMatrix * transMatrix;


    D3D11_MAPPED_SUBRESOURCE mappedResource = {};

    HRESULT hr = DeviceContext->Map(physicsConstantBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);

    if (FAILED(hr))
    {
        return false;
    }

    PHYSICS_CONSTANT_BUFFER* buffer = (PHYSICS_CONSTANT_BUFFER*)mappedResource.pData;

    buffer->physicsWorldMatrix = physicsWorldMatrix;

    DeviceContext->Unmap(physicsConstantBuffer, 0);

    return true;
}


bool Physics::CreatePhysicsConstantBuffer(void)
{
    D3D11_BUFFER_DESC bufferDesc = {};

    bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    bufferDesc.ByteWidth = sizeof(PHYSICS_CONSTANT_BUFFER);
    bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    HRESULT hr = Device->CreateBuffer(&bufferDesc, nullptr, &physicsConstantBuffer);

    if (FAILED(hr))
    {
        return false;
    }

    return true;
}


btTransform Physics::GetObjectTransform(SceneObject* object)
{
    const Vector3D& position = object->GetTranslation();
    const Vector3D& rotation = object->GetRotation();

    btTransform transform;
    transform.setIdentity();

    // Translation

    transform.setOrigin(btVector3(position.x, position.y, position.z));

    // Rotation

    btQuaternion quaternion;

    quaternion.setEulerZYX( SIMD_RADS_PER_DEG * rotation.z,
                            SIMD_RADS_PER_DEG * rotation.y,
                            SIMD_RADS_PER_DEG * rotation.x );

    transform.setRotation(quaternion);

    return transform;
}

bool Physics::CreateStaticMesh(SceneObject* object)
{
    if (!dynamicsWorld || !object)
    {
        return false;
    }

    btTriangleMesh* triangleMesh = CreateTriangleMesh(object);

    if (!triangleMesh)
    {
        return false;
    }


    btBvhTriangleMeshShape* shape = new btBvhTriangleMeshShape(triangleMesh, true);

    if (!shape)
    {
        return false;
    }


    // float scale = object->GetScale();

    // shape->setLocalScaling(btVector3(scale, scale, scale));


    btTransform transform = GetObjectTransform(object);

    btDefaultMotionState* motionState = new btDefaultMotionState(transform);

    if (!motionState)
    {
        delete shape;
        return false;
    }

    btRigidBody::btRigidBodyConstructionInfo bodyInfo(0.0f, motionState, shape, btVector3(0.0f, 0.0f, 0.0f));

    btRigidBody* body = new btRigidBody(bodyInfo);

    body->setUserPointer((void *)"GRID");

    body->setRestitution(1.5f);

    dynamicsWorld->addRigidBody(body);
    
    collisionShapes.push_back(shape);

    motionStates.push_back(motionState);

    rigidBodies.push_back(body);

    sceneObjects.push_back(object);

    return true;
}

bool Physics::CreateDynamicMesh(SceneObject* object, float mass)
{
    if (!dynamicsWorld || !object || mass <= 0.0f)
    {
        return false;
    }

    Mesh* mesh = object->GetMesh();

    if (!mesh)
    {
        return false;
    }

    const std::vector<Vertex>& vertices = mesh->GetVertices();

    if (vertices.empty())
    {
        return false;
    }

    // Create a convex hull from the mesh vertices.

    btConvexHullShape* shape = new btConvexHullShape();

    if (!shape)
    {
        return false;
    }

    for (const Vertex& vertex : vertices)
    {
        btVector3 point(vertex.x, vertex.y, vertex.z);

        shape->addPoint(point, false);
    }

    shape->recalcLocalAabb();
    shape->optimizeConvexHull();

    btVector3 localInertia(0.0f, 0.0f, 0.0f);

    shape->calculateLocalInertia(mass, localInertia);

    btTransform transform = GetObjectTransform(object);

    btDefaultMotionState* motionState = new btDefaultMotionState(transform);

    if (!motionState)
    {
        delete shape;

        return false;
    }

    btRigidBody::btRigidBodyConstructionInfo bodyInfo(mass, motionState, shape, localInertia);

    btRigidBody* body = new btRigidBody(bodyInfo);

    body->setUserPointer((void *)"CUBE");

    body->setRestitution(0.5f);

    body->setActivationState(DISABLE_DEACTIVATION);

    dynamicsWorld->addRigidBody(body);

    initialTransforms.push_back(transform);

    dynamicRigidBodies.push_back(body);

    collisionShapes.push_back(shape);

    motionStates.push_back(motionState);

    rigidBodies.push_back(body);

    sceneObjects.push_back(object);

    return true;
}

void Physics::ResetPhysics()
{
    cubeGridContact = false;

    for (unsigned int i = 0; i < initialTransforms.size(); i++)
    {
        btRigidBody* body = dynamicRigidBodies[i];

        const btTransform& transform = initialTransforms[i];

        body->setWorldTransform(transform);

        if (body->getMotionState())
        {
            body->getMotionState()->setWorldTransform(transform);
        }

        body->setLinearVelocity(btVector3(0, 0, 0));
        
        body->setAngularVelocity(btVector3(0, 0, 0));


        body->clearForces();
        
        body->activate(true);
    }

    dynamicsWorld->updateAabbs();
}

btTriangleMesh* Physics::CreateTriangleMesh(SceneObject* object)
{
    // code

    if (!object)
    {
        return nullptr;
    }

    Mesh* mesh = object->GetMesh();

    if (!mesh)
    {
        return nullptr;
    }


    const std::vector<Vertex>& vertices     = mesh->GetVertices();

    const std::vector<Triangle>& triangles  = mesh->GetTriangles();

    const std::vector<Group>& groups = mesh->GetGroups();


    if (vertices.empty() || triangles.empty())
    {
        return nullptr;
    }

    btTriangleMesh* triangleMesh = new btTriangleMesh();


    for (const Group& currentGroup : groups)
    {
        for (const auto& subGroup : currentGroup.subGroup)
        {
            for (unsigned int triangleIndex : subGroup.triangles)
            {
                const Triangle& triangle = triangles[triangleIndex];

                unsigned int i0 = triangle.vIndices[0];
                unsigned int i1 = triangle.vIndices[1];
                unsigned int i2 = triangle.vIndices[2];

                const Vertex& v0 = vertices[i0];
                const Vertex& v1 = vertices[i1];
                const Vertex& v2 = vertices[i2];

                triangleMesh->addTriangle( btVector3(v0.x, v0.y, v0.z), btVector3(v1.x, v1.y, v1.z), btVector3(v2.x, v2.y, v2.z) );
            }
        }
    }

    // for (unsigned int i = 0; i < triangles.size(); i++)
    // {
    //     const Triangle& triangle = triangles[i];

    //     unsigned int i0 = triangle.vIndices[0];
    //     unsigned int i1 = triangle.vIndices[1];
    //     unsigned int i2 = triangle.vIndices[2];

    //     // if (i0 >= vertices.size() ||
    //     //     i1 >= vertices.size() ||
    //     //     i2 >= vertices.size())
    //     // {
    //     //     delete triangleMesh;
    //     //     return nullptr;
    //     // }

    //     const Vertex& v0 = vertices[i0];
    //     const Vertex& v1 = vertices[i1];
    //     const Vertex& v2 = vertices[i2];


    //     triangleMesh->addTriangle( btVector3(v0.x, v0.y, v0.z),
    //                                btVector3(v1.x, v1.y, v1.z),
    //                                btVector3(v2.x, v2.y, v2.z) );
    // }

    triangleMeshes.push_back(triangleMesh);
 
    return triangleMesh;
}


void Physics::UpdateSceneObjects(void)
{
    for (unsigned int i = 0; i < rigidBodies.size(); i++)
    {
        btRigidBody* body   = rigidBodies[i];

        SceneObject* object = sceneObjects[i];

        if (!body || !object)
        {
            continue;
        }

        btTransform transform;

        if (body->getMotionState())
        {
            body->getMotionState()->getWorldTransform(transform);
        }
        else
        {
            transform = body->getWorldTransform();
        }

        const btVector3& position = transform.getOrigin();

        const btQuaternion& rotation = transform.getRotation();

        btScalar yaw, pitch, roll;
        btMatrix3x3(rotation).getEulerYPR(yaw, pitch, roll);

        float rotationX = roll * SIMD_DEGS_PER_RAD;
        float rotationY = pitch * SIMD_DEGS_PER_RAD;
        float rotationZ = yaw * SIMD_DEGS_PER_RAD;

        // Update SceneObject

        object->SetTranslation(Vector3D(position.x(), position.y(), position.z()));

        object->SetRotation(Vector3D(rotationX, rotationY, rotationZ));


        // Update Mesh
        Mesh* mesh = object->GetMesh();

        if (mesh)
        {
            mesh->SetX(position.x());
            mesh->SetY(position.y());
            mesh->SetZ(position.z());

            mesh->SetRotationAngleX(rotationX);
            mesh->SetRotationAngleY(rotationY);
            mesh->SetRotationAngleZ(rotationZ);
        }
    }
}

btRigidBody* Physics::GetRigidBody(unsigned int index)
{
    if (index >= rigidBodies.size())
    {
        return nullptr;
    }

    return rigidBodies[index];
}

ID3D11Buffer* Physics::GetPhysicsConstantBuffer()
{
    return physicsConstantBuffer;
}

void Physics::Deallocate()
{
    if (dynamicsWorld)
    {
        for (unsigned int i = 0; i < rigidBodies.size(); i++)
        {
            dynamicsWorld->removeRigidBody(rigidBodies[i]);
        }
    }

    for (unsigned int i = 0; i < rigidBodies.size(); i++)
    {
        delete rigidBodies[i];
    }

    for (unsigned int i = 0; i < motionStates.size(); i++)
    {
        delete motionStates[i];
    }

    for (unsigned int i = 0; i < collisionShapes.size(); i++)
    {
        delete collisionShapes[i];
    }

    for (unsigned int i = 0; i < triangleMeshes.size(); i++)
    {
        delete triangleMeshes[i];
    }

    rigidBodies.clear();
    motionStates.clear();
    collisionShapes.clear();
    triangleMeshes.clear();

    delete dynamicsWorld;
    dynamicsWorld = nullptr;

    delete solver;
    solver = nullptr;

    delete broadphase;
    broadphase = nullptr;

    delete dispatcher;
    dispatcher = nullptr;

    delete collisionConfiguration;
    collisionConfiguration = nullptr;

    sceneObjects.clear();
}


btDiscreteDynamicsWorld* Physics::GetDynamicsWorld()
{
    return dynamicsWorld;
}