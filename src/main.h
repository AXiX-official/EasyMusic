#pragma once

#include <string>
#include <map>
#include <windows.h>

inline std::wstring appName = L"MoMo";
inline std::map<int,HWND> HWND_MAP;

inline double DEVICE_DPI = 1;

inline HINSTANCE Main_hInstance;
inline HINSTANCE Main_hPrevInstance;
inline HWND hMainWin;