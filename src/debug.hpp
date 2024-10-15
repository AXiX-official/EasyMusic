#pragma once

#include <iostream>
#include <string>

void LogDebug(const std::string& message) {
    std::cout << "DEBUG: " << message << std::endl;
}

void LogDebug(const std::wstring& message) {
    std::wcout << L"DEBUG: " << message << std::endl;
}

#ifdef DEBUG
#define LOGD(message) LogDebug(message)
#else
#define LOGD(message)
#endif