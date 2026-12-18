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

#ifndef PICKER_H
#define PICKER_H

class Renderer;

class Picker 
{

	private:

		Renderer *renderer = nullptr;
		
	public:

		void SetRenderer(Renderer* renderer);

		int Pick(float mouseX, float mouseY);
};


#endif