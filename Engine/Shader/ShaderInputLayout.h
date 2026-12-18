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


#ifndef SHADERINPUTLAYOUT_H
#define SHADERINPUTLAYOUT_H

#define INPUT_POSITION \
{ \
    "POSITION", \
    0, \
    DXGI_FORMAT_R32G32B32_FLOAT, \
    0, \
    0, \
    D3D11_INPUT_PER_VERTEX_DATA, \
    0 \
}

#define INPUT_TEXCOORD \
{ \
    "TEXCOORD", \
    0, \
    DXGI_FORMAT_R32G32_FLOAT, \
    0, \
    12, \
    D3D11_INPUT_PER_VERTEX_DATA, \
    0 \
}

#define INPUT_NORMAL \
{ \
    "NORMAL", \
    0, \
    DXGI_FORMAT_R32G32B32_FLOAT, \
    0, \
    20, \
    D3D11_INPUT_PER_VERTEX_DATA, \
    0 \
}

#define INPUT_TANGENT \
{ \
    "TANGENT", \
    0, \
    DXGI_FORMAT_R32G32B32A32_FLOAT, \
    0, \
    32, \
    D3D11_INPUT_PER_VERTEX_DATA, \
    0 \
}


#endif