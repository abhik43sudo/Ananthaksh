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


#ifndef STRUCT_INFO_H
#define STRUCT_INFO_H

#include <d3d11.h>
#include <render_states.h>
#include "Color.h"
#include "stdafx.h"
#include "Vector2D.h"
#include "Vector3D.h"
#include "Vector4D.h"

// max number of color-buffers, which can be attached to 1 render-target
#define MAX_NUM_COLOR_BUFFERS 8


// descriptor for setting up DX11_SAMPLER
struct SAMPLER_DESC
{
	SAMPLER_DESC()
	{
		filter = MIN_MAG_LINEAR_FILTER;
		maxAnisotropy = 2;
		adressU = CLAMP_TEX_ADRESS;
		adressV = CLAMP_TEX_ADRESS;
		adressW = CLAMP_TEX_ADRESS;
		borderColor.Set(0.0f,0.0f,0.0f,0.0f);
		minLOD = -FLT_MAX;
		maxLOD = FLT_MAX;
		lodBias = 0.0f;
		compareFunc = LEQUAL_COMP_FUNC;
	}

	bool operator== (const SAMPLER_DESC &desc) const
	{
		if(filter!=desc.filter)
			return false;
		if(maxAnisotropy!=desc.maxAnisotropy)
			return false;
		if(adressU!=desc.adressU)
			return false;
		if(adressV!=desc.adressV)
			return false;
		if(adressW!=desc.adressW)
			return false;
		if(borderColor!=desc.borderColor)
			return false;
		if(!IS_EQUAL(minLOD,desc.minLOD))
			return false;
		if(!IS_EQUAL(maxLOD,desc.maxLOD))
			return false;
		if(!IS_EQUAL(lodBias,desc.lodBias))
			return false;
		if(compareFunc!=desc.compareFunc)
			return false;
		return true;
	}

	filterModes filter;
	unsigned int maxAnisotropy;
	texAdressModes adressU;
	texAdressModes adressV;
	texAdressModes adressW;
	Color borderColor;
	float minLOD;
	float maxLOD;
	float lodBias;
	comparisonFuncs compareFunc;
};

struct MATERIAL_INFO
{
    char name[32];  // info as string
    int mode;       // info as int
};

// DX11_SAMPLER
//   Wrapper for ID3D11SamplerState.
struct DX11_SAMPLER
{
	DX11_SAMPLER()
	{
		sampler = nullptr;
	}

	~DX11_SAMPLER()
	{
		
	}

	void Release();

	bool Create(const SAMPLER_DESC &desc);

	void Bind(shaderTypes shaderType,textureBP bindingPoint) const;

	SAMPLER_DESC GetDesc() const
	{
		return desc;
	}

	SAMPLER_DESC desc;
	ID3D11SamplerState *sampler;
};


#define MAX_NUM_SB_BUFFERS 2


struct Texture
{
    std::string filename;
    unsigned int id = 0;
    int width = 0;
    int height = 0;

    ID3D11Resource *texture = nullptr;
    ID3D11ShaderResourceView *shaderResourceView = nullptr;
    ID3D11UnorderedAccessView *unorderedAccessView = nullptr;
    ID3D11SamplerState *sampler = nullptr;
};


struct RenderTarget
{
	RenderTarget()
	{
		width = 0;
		height = 0;
		depth = 0;
		depthStencil = false;
		clearMask = 0;
		numColorBuffers = 0;
		clearTarget = true;
		renderTargetViews = nullptr;
		frameBufferTextures = nullptr;
		depthStencilTexture = nullptr;
		depthStencilView = nullptr;
	}

	int width, height, depth;
	bool depthStencil;
	int numColorBuffers;
	unsigned int clearMask;
	bool clearTarget;
	ID3D11RenderTargetView **renderTargetViews;
	Texture *frameBufferTextures;
	Texture *depthStencilTexture;
	ID3D11DepthStencilView *depthStencilView;
	D3D11_VIEWPORT viewport;
};


typedef struct ShaderProgram
{

    ID3D11VertexShader   *vertexShader;
    ID3D11PixelShader    *pixelShader;
    ID3D11GeometryShader *geometryShader;
    ID3D11ComputeShader  *computeShader;
    
    ID3D11InputLayout    *inputLayout;

    ID3DBlob             *vertexShaderBlob;
    ID3DBlob             *pixelShaderBlob;
    ID3DBlob             *geometryShaderBlob;
    ID3DBlob             *computeShaderBlob;

} ShaderProgram;

struct Triangle
{
    unsigned int vIndices[3];   // indices
    unsigned int vnIndices[3];  // normals
    unsigned int vtIndices[3];  // texcoords
    unsigned int vatIndices[3]; // atlas texcoords
    unsigned int fnIndex;           /* index of triangle facet normal */
    unsigned int mMaterialIndex;
};

typedef Vector3D Vertex;

typedef Vector2D TexCoord;

struct SubGroup
{
    std::string name;
    std::vector<unsigned int> triangles;
    unsigned int stride;
    unsigned int materialIndex;
};

struct Group
{
    std::string name;
    std::vector<SubGroup> subGroup;
};

struct Materials
{
  std::string name;             /* name of material */
  int id;
  float diffuse[4];             /* diffuse component */
  float ambient[4];             /* ambient component */
  float specular[4];            /* specular component */
  float shininess;              /* specular exponent */
  unsigned int index_map_Kd;    ///< index pointing to diffuse color map
  unsigned int index_map_Ks;    ///< index pointing to specular color map
  unsigned int index_map_bump;  ///< index pointing to bump or normal map
  bool has_map_Kd;
  bool has_map_Ks;
  bool has_map_bump;
};





struct BSphere
{
    Vector3D _center;
    float _radius;
};

struct Instance
{
    float                   X;
	float                   Y;
	float                   Z;
    float                   scale;
    float                   rotationAngleX;
    float                   rotationAngleY;
    float                   rotationAngleZ;
    unsigned int                    pAtlasWidth;
    unsigned int                    pAtlasHeight;
    unsigned int                    pAtlasTexture;
    unsigned int                    pNumPixels;
    unsigned int                    vao_pixels;
    unsigned int                    vbo_pixels_position;
    float                   AABB[6];
};

struct Model
{
    std::vector<Group>        pGroups;
    std::vector<Materials>     pMaterials;
    std::vector<Texture*>     pTextures;
    ID3D11Buffer              *vertexBuffer;
    ID3D11Buffer              *normalBuffer;
    ID3D11Buffer              *indexBuffer;
    ID3D11Buffer              *texcoordBuffer;
    ID3D11Buffer              *tangentBuffer;
    ID3D11Buffer              *colorBuffer;
    ID3D11Buffer              *none;    // for alignment - need to see alignment 
    BSphere                 bsphere;
    float                   X;
	float                   Y;
	float                   Z;
    float                   scale;
    float                   rotationAngleX;
    float                   rotationAngleY;
    float                   rotationAngleZ;
    int                     numInstances;
    std::vector<Instance>   pInstances;
    unsigned int            pAtlasWidth;
    unsigned int            pAtlasHeight;
    unsigned int            pAtlasTexture;
    unsigned int            pNumPixels;
    unsigned int            vao_pixels;
    unsigned int            vbo_pixels_position;
    float                   AABB[6];
    Vector4D                mOriginalAABBCorners[8];
};



struct ModelInstance
{
    float                 X;
	float                 Y;
	float                 Z;
    float                 scaleX;
	float                 scaleY;
	float                 scaleZ;
    float                 rotationAngleX;
    float                 rotationAngleY;
    float                 rotationAngleZ;
};

struct ModelPath
{
    char *path;
};

struct mcontroll
{
	bool modelLocked;
	bool modelInstanceLocked;
	int modelIndex;
	int modelInstanceIndex;
	bool modelAndInstanceLocked;
	bool X;
	bool Y;
	bool Z;
};

extern mcontroll model;

struct vertex
{
    float position[3];
    float texCoord[2];
    float normal[3];
    float tangent[4];
    float bitangent[3];
};

#endif