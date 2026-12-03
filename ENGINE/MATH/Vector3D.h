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

#ifndef VECTOR3D_H
#define VECTOR3D_H

#include <cmath>
#include "Maths.h"
#include <float.h>

// Vector3D
//   3D vector.
class Vector3D
{
public:
	Vector3D()
	{
		x = y = z = 0.0f;
	}

	Vector3D(float x,float y,float z)
	{
		this->x = x;
		this->y = y;
		this->z = z;
	}

	Vector3D(const Vector3D &rhs)
	{
		x = rhs.x;
		y = rhs.y;
		z = rhs.z;
	}

	bool operator== (const Vector3D &vec) const
	{
		if((x<(vec.x-EPSILON))||(x>(vec.x+EPSILON)))
			return false;
		if((y<(vec.y-EPSILON))||(y>(vec.y+EPSILON)))
			return false;
		if((z<(vec.z-EPSILON))||(z>(vec.z+EPSILON)))
			return false;
		return true;
	}

	bool operator!= (const Vector3D &vec) const
	{	
		return !((*this)==vec);
	}

	bool IsValid() const
	{
		return  std::isfinite(this->x) &&
				std::isfinite(this->y) &&
				std::isfinite(this->z);
	}

	Vector3D operator+ (const Vector3D &vec) const
	{
		return Vector3D(x+vec.x,y+vec.y,z+vec.z);
	}

	Vector3D operator- (const Vector3D &vec) const
	{
		return Vector3D(x-vec.x,y-vec.y,z-vec.z);
	}

	Vector3D operator- () const
	{
		return Vector3D(-x,-y,-z);
	}	
	
	Vector3D operator* (float scalar) const
	{
		return Vector3D(x*scalar,y*scalar,z*scalar);
	}

	Vector3D operator/ (float scalar) const
	{
		float inv = 1/scalar;
		return Vector3D(x*inv,y*inv,z*inv);
	}

	void operator+= (const Vector3D &rhs)
	{	
		x += rhs.x;	
		y += rhs.y;	
		z += rhs.z;	
	}

	void operator-= (const Vector3D &rhs)
	{	
		x -= rhs.x;	
		y -= rhs.y;	
		z -= rhs.z;	
	}

	void operator*= (const float rhs)
	{	
		x *= rhs;	 
		y *= rhs;
		z *= rhs;	  
	}
 
	void operator/= (const float rhs)
	{
	  float inv = 1/rhs;
		x *= inv;  
		y *= inv; 
		z *= inv;	
  }

  operator float* () const 
  {
	  return (float*) this;
  }

  operator const float* () const 
  {
	  return (const float*) this;  
  }
 
	void Set(float x,float y,float z)
	{ 
		this->x = x;
		this->y = y;
		this->z = z; 
	}

	void SetZero()
	{  
		x = y = z = 0.0f; 
	}

	void SetMin()
	{
		x = y = z = -FLT_MAX;
	}

	void SetMax()
	{
		x = y = z = FLT_MAX;
	}

	float* GetElements()
	{
		return &x;
	}

	float DotProduct(const Vector3D &vec) const
	{
		return ((vec.x*x)+(vec.y*y)+(vec.z*z));
	}

	Vector3D CrossProduct(const Vector3D &vec) const
	{
		return Vector3D((y*vec.z)-(z*vec.y),
			              (z*vec.x)-(x*vec.z),
			              (x*vec.y)-(y*vec.x));
	}

	float GetLength() const
	{
		return sqrt((x*x)+(y*y)+(z*z));
	}

	float GetSquaredLength() const
	{
		return ((x*x)+(y*y)+(z*z));
	}

	float Distance(const Vector3D &vec) const
	{
		return (*this-vec).GetLength();
	}

	void Normalize()
	{
		float length = sqrt((x*x)+(y*y)+(z*z));
		if(length==0.0f)
			return;
		float inv = 1/length;
		x *= inv;
		y *= inv;
		z *= inv;
	}

	Vector3D GetNormalized() const
	{
		Vector3D result(*this);
		result.Normalize();
		return result;
	}	

	void Floor()
	{
		x = floor(x);
		y = floor(y);
		z = floor(z);
	}

	Vector3D GetFloored()
	{
		Vector3D result(*this);
		result.Floor();
		return result;
	}

	float x,y,z;

};

#endif