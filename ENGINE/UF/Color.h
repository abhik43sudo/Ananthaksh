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


#ifndef COLOR_H
#define COLOR_H

#include "Maths.h"

// Color
//  RGBA color.

class Color
{
public:
	Color()
	{
		r = g = b = a = 0.0f;
	}

	Color(float r,float g,float b,float a=1.0f)
	{
		this->r = r;
		this->g = g;
		this->b = b;
		this->a = a;
	}

	Color(const Color &rhs)
	{
		r = rhs.r;
		g = rhs.g;
		b = rhs.b;
		a = rhs.a;
	}
	
	bool operator== (const Color &color) const
	{
		if((r<(color.r-EPSILON))||(r>(color.r+EPSILON)))
			return false;
		if((g<(color.g-EPSILON))||(g>(color.g+EPSILON)))
			return false;
		if((b<(color.b-EPSILON))||(b>(color.b+EPSILON)))
			return false;
		if((a<(color.a-EPSILON))||(a>(color.a+EPSILON)))
			return false;
		return true;
	}

	bool operator!= (const Color &color) const
	{	
		return !((*this)==color);
	} 
	
	operator float* () const 
	{
		return (float*) this;
	}
	operator const float* () const 
	{
		return (const float*) this;
	}

	void Set(float r,float g,float b,float a=1.0f)
	{
		this->r = r;
		this->g = g;
		this->b = b;
		this->a = a;
	}

	float r,g,b,a;
	
};

#endif