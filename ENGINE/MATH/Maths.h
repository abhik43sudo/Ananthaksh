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

#ifndef maths_h 
#define maths_h

#ifndef M_PI
#define M_PI 3.14159265358979323846f 
#endif
#define TWOPI 6.28318530717958f
#define PIDIV2 1.57079632679489f
#define EPSILON 0.0001f

#define DEG2RAD(i) ((i)*M_PI/180)
#define RAD2DEG(i) ((i)*180/M_PI)
#define CLAMP(i,x,y) if((i)>(y)) (i)=(y); if((i)<(x)) (i)=(x);
#define IS_EQUAL(a,b) (((a)>=((b)-EPSILON))&&((a)<=((b)+EPSILON)))


#endif













