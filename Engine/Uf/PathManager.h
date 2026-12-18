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


#ifndef PATH_MANAGER_H
#define PATH_MANAGER_H

#include <string>
#include <unordered_map>

class PathManager
{
private:
    std::unordered_map<std::string, std::string> paths;
    std::string rootPath;
    bool initialized = false;

    std::string NormalizePath(const std::string& path);
    std::string CombinePath(const std::string& first, const std::string& second);

public:
    bool Initialize(void);

    const std::string& GetRootPath(void);
    std::string GetPath(const char* category, const char* relativePath = nullptr);
    std::string GetRootPathFor(const char* relativePath);

    bool IsInitialized(void);
    void Deallocate(void);
};

#endif