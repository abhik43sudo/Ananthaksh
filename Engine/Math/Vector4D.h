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

#ifndef VECTOR4D_H
#define VECTOR4D_H

#include <cmath>
#include <float.h>
#include "Vector3D.h"

class Vector3D;

// Vector4D
//   4D vector.

class Vector4D
{
public:
	Vector4D()
	{
		x = y = z = w = 0.0f;
	}

	Vector4D(float x,float y,float z,float w)	
	{
		this->x = x;
		this->y = y;
		this->z = z;
		this->w = w;
	}	

	Vector4D(const Vector4D &rhs)
	{
		x = rhs.x;
		y = rhs.y;
		z = rhs.z;
		w = rhs.w;
	}

	Vector4D(const Vector3D &rhs)
	{
		x = rhs.x;
		y = rhs.y;
		z = rhs.z;
		w = 1.0f;
	}
	
	bool operator== (const Vector4D &vec) const
	{
		if((x<(vec.x-EPSILON))||(x>(vec.x+EPSILON)))
			return false;
		if((y<(vec.y-EPSILON))||(y>(vec.y+EPSILON)))
			return false;
		if((z<(vec.z-EPSILON))||(z>(vec.z+EPSILON)))
			return false;
		if((w<(vec.w-EPSILON))||(w>(vec.w+EPSILON)))
			return false;
		return true;
	}

	bool operator!= (const Vector4D &vec) const
	{	
		return !((*this)==vec);
	}

	Vector4D operator+ (const Vector4D &vec) const
	{	
		return Vector4D(x+vec.x,y+vec.y,z+vec.z,w+vec.w);	
	}

	Vector4D operator- (const Vector4D &vec) const
	{	
		return Vector4D(x-vec.x,y-vec.y,z-vec.z,w-vec.w);	
	}

	Vector4D operator- () const 
	{
		return Vector4D(-x,-y,-z,-w);
	}

	Vector4D operator* (const float scalar) const
	{	
		return Vector4D(x*scalar,y*scalar,z*scalar,w*scalar);	
	}

	Vector4D operator/ (const float scalar) const
	{	
		float inv = 1/scalar;
		return Vector4D(x*inv,y*inv,z*inv,w*inv);	
	}

	void operator+= (const Vector4D &rhs)
	{	
		x += rhs.x; 
		y += rhs.y; 
		z += rhs.z; 
		w += rhs.w;	
	}

	void operator-= (const Vector4D &rhs)
	{	
		x -= rhs.x;  
		y -= rhs.y;
		z -= rhs.z; 
		w -= rhs.w;	
	}

	void operator*= (float rhs)
	{	
		x *= rhs; 
		y *= rhs; 
		z *= rhs; 
		w *= rhs;	
	}

	void operator/= (float rhs)
	{	
    float inv = 1/rhs;
		x *= inv; 
		y *= inv; 
		z *= inv; 
		w *= inv;	
	}

	operator float* () const 
	{
		return (float*) this;
	}

	operator const float* () const 
	{
		return (const float*) this;
	}

	void Set(float x,float y,float z,float w)
	{	
		this->x = x;	
		this->y = y;	
		this->z = z; 
		this->w = w;	
	}

	void Set(const Vector3D &vec)
	{
    x = vec.x;
    y = vec.y;
		z = vec.z;
		w = 1.0f;
	}

	void SetZero()
	{ 
		x = y = z = w = 0.0f; 
	}

	float* GetElements()
	{
		return &x;
	}

	float x,y,z,w;

	bool IsValid() const
	{
		return  std::isfinite(this->x) &&
				std::isfinite(this->y) &&
				std::isfinite(this->z) &&
				std::isfinite(this->w);
	}

};

#endif