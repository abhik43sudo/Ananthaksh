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


#include "AUDIO.h"

#include <Windows.h>
#include <xaudio2.h>
#include <vector>
#include <cwchar>

#include "SDKwavefile.h"

//------------------------------------------------------------
// XAudio2 objects
//------------------------------------------------------------

static IXAudio2* pXAudio2 = nullptr;
static IXAudio2MasteringVoice* pMasteringVoice = nullptr;
static IXAudio2SourceVoice* pSourceVoice = nullptr;

static XAUDIO2_BUFFER buffer = {};

static std::vector<BYTE> audioData;

static bool comInitialized = false;

//Audio* Audio::activeAudio = nullptr;

//------------------------------------------------------------
// Find media file
//------------------------------------------------------------

static HRESULT FindMediaFileCch(
    WCHAR* strDestPath,
    int cchDest,
    LPCWSTR strFilename)
{
    if (!strDestPath || !strFilename || cchDest <= 0)
        return E_INVALIDARG;

    WCHAR fullPath[MAX_PATH] = {};

    DWORD length = GetFullPathNameW(
        strFilename,
        MAX_PATH,
        fullPath,
        nullptr);

    if (length == 0 || length >= MAX_PATH)
        return HRESULT_FROM_WIN32(GetLastError());

    if (GetFileAttributesW(fullPath) == INVALID_FILE_ATTRIBUTES)
        return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);

    return wcscpy_s(strDestPath, cchDest, fullPath) == 0
        ? S_OK
        : E_FAIL;
}

//------------------------------------------------------------
// Load WAV file
//------------------------------------------------------------

static HRESULT LoadPCM(LPCWSTR filename)
{
    HRESULT hr;

    WCHAR filePath[MAX_PATH] = {};

    hr = FindMediaFileCch(
        filePath,
        MAX_PATH,
        filename);

    if (FAILED(hr))
        return hr;

    CWaveFile wav;

    hr = wav.Open(filePath, nullptr, WAVEFILE_READ);

    if (FAILED(hr))
        return hr;

    WAVEFORMATEX* waveFormat = wav.GetFormat();

    DWORD waveSize = wav.GetSize();

    if (!waveFormat || waveSize == 0)
        return E_FAIL;

    audioData.resize(waveSize);

    DWORD bytesRead = waveSize;

    hr = wav.Read(
        audioData.data(),
        waveSize,
        &bytesRead);

    if (FAILED(hr))
    {
        audioData.clear();
        return hr;
    }

    if (bytesRead == 0)
    {
        audioData.clear();
        return E_FAIL;
    }

    hr = pXAudio2->CreateSourceVoice(
        &pSourceVoice,
        waveFormat);

    if (FAILED(hr))
    {
        audioData.clear();
        return hr;
    }

    buffer = {};

    buffer.AudioBytes = bytesRead;
    buffer.pAudioData = audioData.data();
    buffer.Flags = XAUDIO2_END_OF_STREAM;

    hr = pSourceVoice->SubmitSourceBuffer(&buffer);

    if (FAILED(hr))
    {
        pSourceVoice->DestroyVoice();
        pSourceVoice = nullptr;

        audioData.clear();
        buffer = {};

        return hr;
    }

    return S_OK;
}

//------------------------------------------------------------
// Prepare Audio
//------------------------------------------------------------

bool Audio::Prepare_Audio(void)
{
    HRESULT hr;

    if (pXAudio2)
        return true;

    hr = CoInitializeEx(
        nullptr,
        COINIT_MULTITHREADED);

    if (SUCCEEDED(hr))
        comInitialized = true;
    else if (hr != RPC_E_CHANGED_MODE)
        return false;

    //--------------------------------------------------------
    // Initialize XAudio2
    //--------------------------------------------------------

    UINT32 flags = 0;

    hr = XAudio2Create(
        &pXAudio2,
        flags);

    if (FAILED(hr))
    {
        Cleanup_Audio();
        return false;
    }

    //--------------------------------------------------------
    // Create mastering voice
    //--------------------------------------------------------

    hr = pXAudio2->CreateMasteringVoice(
        &pMasteringVoice);

    if (FAILED(hr))
    {
        Cleanup_Audio();
        return false;
    }

    //--------------------------------------------------------
    // Load impact sound
    //--------------------------------------------------------

    hr = LoadPCM(L"./media/audio/impact.wav");

    if (FAILED(hr))
    {
        Cleanup_Audio();
        return false;
    }

    //activeAudio = this;

    return true;
}

//------------------------------------------------------------
// Play Impact Audio
//------------------------------------------------------------

void Audio::Play_Impact_Audio(void)
{
    if (!pSourceVoice)
        return;

    // Restart the impact sound if it is already playing.

    pSourceVoice->Stop(0);

    pSourceVoice->FlushSourceBuffers();

    HRESULT hr = pSourceVoice->SubmitSourceBuffer(&buffer);

    if (FAILED(hr))
        return;

    pSourceVoice->Start(0);
}

//------------------------------------------------------------
// Cleanup Audio
//------------------------------------------------------------

void Audio::Cleanup_Audio(void)
{
    if (pSourceVoice)
    {
        pSourceVoice->Stop(0);
        pSourceVoice->FlushSourceBuffers();
        pSourceVoice->DestroyVoice();

        pSourceVoice = nullptr;
    }

    if (pMasteringVoice)
    {
        pMasteringVoice->DestroyVoice();
        pMasteringVoice = nullptr;
    }

    if (pXAudio2)
    {
        pXAudio2->Release();
        pXAudio2 = nullptr;
    }

    buffer = {};
    audioData.clear();

    if (comInitialized)
    {
        CoUninitialize();
        comInitialized = false;
    }
}
