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


#include "PathManager.h"

#include <iostream>
#include <Windows.h>
#include <fstream>
#include <cctype>


namespace
{
    std::string Trim(const std::string& value)
    {
        size_t first = value.find_first_not_of(" \t\r\n");

        if (first == std::string::npos)
        {
            return "";
        }

        size_t last = value.find_last_not_of(" \t\r\n");
        
        return value.substr(first, last - first + 1);
    }

    std::string ToUpper(const std::string& value)
    {
        std::string result = value;

        for (size_t i = 0; i < result.size(); ++i)
            result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));

        return result;
    }

    bool IsAbsolutePath(const std::string& path)
    {
        return (path.size() >= 3 && std::isalpha(static_cast<unsigned char>(path[0])) &&
                path[1] == ':' && (path[2] == '\\' || path[2] == '/')) ||
               (path.size() >= 2 && path[0] == '\\' && path[1] == '\\');
    }
}

std::string PathManager::NormalizePath(const std::string& path)
{
    std::string result = path;

    for (size_t i = 0; i < result.size(); ++i)
    {
        if (result[i] == '/')
        {
            result[i] = '\\';
        }
    }

    while (result.size() > 3 && result[result.size() - 1] == '\\')
    {
        result.erase(result.size() - 1);
    }

    return result;
}

std::string PathManager::CombinePath(const std::string& first, const std::string& second)
{
    if (second.empty())
    {
        return NormalizePath(first);
    }

    if (IsAbsolutePath(second))
    {
        return NormalizePath(second);
    }

    if (first.empty())
    {   
        return NormalizePath(second);
    }

    std::string combined = first;

    if (combined[combined.size() - 1] != '\\' && combined[combined.size() - 1] != '/')
    {
        combined += '\\';
    }

    combined += second;
    return NormalizePath(combined);
}

bool PathManager::Initialize(void)
{
    char executablePath[MAX_PATH] = {};
    DWORD length = GetModuleFileNameA(nullptr, executablePath, MAX_PATH);

    if (length == 0 || length >= MAX_PATH)
    { 
        return false; 
    }

    std::string executableDirectory(executablePath, length);
    size_t lastSeparator = executableDirectory.find_last_of("\\/");

    if (lastSeparator == std::string::npos)
    { 
        return false; 
    }


    executableDirectory.erase(lastSeparator);

    // Expected layout: <ProjectRoot>\BUILD\<Executable>.
    char resolvedRoot[MAX_PATH] = {};
    DWORD rootLength = GetFullPathNameA(
        CombinePath(executableDirectory, "..").c_str(),
        MAX_PATH,
        resolvedRoot,
        nullptr
    );

    if (rootLength == 0 || rootLength >= MAX_PATH)
    { 
        return false; 
    }


    rootPath = NormalizePath(std::string(resolvedRoot, rootLength));


    std::string configPath = CombinePath(rootPath, "CONFIG\\paths.ini");

    std::ifstream configFile(configPath.c_str());


    if (!configFile.is_open())
    { 
        return false; 
    }


    paths.clear();

    std::string line;
    std::string currentSection;

    while (std::getline(configFile, line))
    {
        line = Trim(line);

        if (line.empty() || line[0] == ';' || line[0] == '#')
            continue;

        if (line[0] == '[' && line[line.size() - 1] == ']')
        {
            currentSection = ToUpper(Trim(line.substr(1, line.size() - 2)));
            continue;
        }

        if (currentSection != "PATHS")
            continue;

        size_t separator = line.find('=');

        if (separator == std::string::npos)
            continue;

        std::string key = ToUpper(Trim(line.substr(0, separator)));
        std::string value = Trim(line.substr(separator + 1));


        if (!key.empty() && !value.empty())
        {
            paths[key] = value;
        }
    }

    configFile.close();
    initialized = true;
    return true;
}

const std::string& PathManager::GetRootPath(void)
{
    return rootPath;
}

std::string PathManager::GetPath(const char* category, const char* relativePath)
{
    std::cout << "Initialized: " << initialized << std::endl;
    
    std::cout << "Category: " << (category ? category : "NULL") << std::endl;

    if (!initialized || category == nullptr)
    {
        return "";
    }

    std::cout << "Inside Get Path " << std::endl;

    std::unordered_map<std::string, std::string>::const_iterator entry = paths.find(ToUpper(category));

    if (entry == paths.end())
    {
        return "";
    }

    std::cout << "After entry " << std::endl;

    std::string resolved = entry->second;

    if (IsAbsolutePath(resolved))
    {
        if (relativePath != nullptr && relativePath[0] != '\0')
        {
            resolved = CombinePath(resolved, relativePath);
        }
    }
    else
    {
        resolved = CombinePath(rootPath, resolved);

        if (relativePath != nullptr && relativePath[0] != '\0')
        {
            resolved = CombinePath(resolved, relativePath);
        }
    }

    std::cout << "Resolved " << resolved << std::endl;


    char absolutePath[MAX_PATH] = {};
    DWORD length = GetFullPathNameA(resolved.c_str(), MAX_PATH, absolutePath, nullptr);

    if (length == 0 || length >= MAX_PATH)
    {
        return "";
    }

    return NormalizePath(std::string(absolutePath, length));
}

std::string PathManager::GetRootPathFor(const char* relativePath)
{
    if (!initialized || relativePath == nullptr)
    {
        return "";
    }

    std::string resolved = CombinePath(rootPath, relativePath);

    char absolutePath[MAX_PATH] = {};
    DWORD length = GetFullPathNameA(resolved.c_str(), MAX_PATH, absolutePath, nullptr);

    if (length == 0 || length >= MAX_PATH)
    {
        return "";
    }

    return NormalizePath(std::string(absolutePath, length));
}

bool PathManager::IsInitialized(void)
{
    return initialized;
}

void PathManager::Deallocate(void)
{
    paths.clear();
    rootPath.clear();
    initialized = false;
}
