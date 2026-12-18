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

#ifndef VECTOR2D_H
#define VECTOR2D_H

#include <cmath>
#include "Maths.h"
#include <float.h>

// Vector2D
//   2D vector.
class Vector2D
{
public:
	Vector2D()
	{
		x = y = 0.0f;
	}

	Vector2D(float x,float y)
	{
		this->x = x;
		this->y = y;
	}

	Vector2D(const Vector2D &rhs)
	{
		x = rhs.x;
		y = rhs.y;
	}

	bool operator== (const Vector2D &vec) const
	{
		if((x<(vec.x-EPSILON))||(x>(vec.x+EPSILON)))
			return false;
		if((y<(vec.y-EPSILON))||(y>(vec.y+EPSILON)))
			return false;
		return true;
	}

	bool operator!= (const Vector2D &vec) const
	{	
		return !((*this)==vec);
	}

	Vector2D operator+ (const Vector2D &vec) const
	{
		return Vector2D(x+vec.x,y+vec.y);
	}

	Vector2D operator- (const Vector2D &vec) const
	{
		return Vector2D(x-vec.x,y-vec.y);
	}

	Vector2D operator- () const
	{
		return Vector2D(-x,-y);
	}

	Vector2D operator* (float scalar) const
	{
		return Vector2D(x*scalar,y*scalar);
	}

	Vector2D operator/ (float scalar) const
	{	
		float inv = 1/scalar;
	  return Vector2D(x*inv,y*inv);	
	}

	void operator+= (const Vector2D &rhs)
	{	
		x += rhs.x;	
		y += rhs.y;
	}

	void operator-= (const Vector2D &rhs)
	{	
	  x -= rhs.x;	
	  y -= rhs.y;
	}

	void operator*= (float rhs)
	{	
	  x *= rhs;	
		y *= rhs;	
	}

	void operator/= (float rhs)
	{	
	  float inv = 1/rhs;
	 	x *= inv; 
		y *= inv;	
	}

	operator float* () const 
	{
		return (float*) this;
	}

	operator const float* () const 
	{
		return (const float*) this;
	}

	void Set(float x,float y)
	{
		this->x = x;
		this->y = y; 
	}

	void SetZero()
	{  
		x = y = 0.0f; 
	}

	void SetMin()
	{
		x = y = -FLT_MAX;
	}

	void SetMax()
	{
		x = y = FLT_MAX;
	}

	float* GetElements()
	{
		return &x;
	}

	float x,y;
	
};

#endif
