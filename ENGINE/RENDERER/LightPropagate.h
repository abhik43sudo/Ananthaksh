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

#ifndef LIGHT_PROPAGATE_H
#define LIGHT_PROPAGATE_H


#include "LoadShader.h"


class Renderer;

class LightPropagate
{
private:
    Renderer* renderer = nullptr;

    int currentLightRTIndices[2] = {0, 0};
    bool useOcclusion = true;



public:
    bool PreparePipeline(void);
    void PropogateLightFineGrid(void);
    void PropogateLightCoarseGrid(void);

    int *GetCurrentLightRTIndices();
    bool GetUseOcclusion() const;
    void SetUseOcclusion(bool value);

    void SetRenderer(Renderer* renderer);

    void Deallocate();
};

#endif
