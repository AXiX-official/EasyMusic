#ifndef EASYMUSIC_UTILS_H_
#define EASYMUSIC_UTILS_H_

#include <string>
#include <sstream>
#include <iomanip>
#include <windows.h>
#include <gdiplus.h>
#include <vector>

//https://www.cnblogs.com/oloroso/p/6801076.html
#include "utfconvert.h"

//字符集转换
std::string URLEncode(const std::wstring& originalText);

HBITMAP LoadJPGAsBitmap(const std::string& content);

inline constexpr uint8_t HexCharToInt(char c) {
    return (c >= '0' && c <= '9') ? (c - '0') :
           (c >= 'a' && c <= 'f') ? (c - 'a' + 10) :
           (c >= 'A' && c <= 'F') ? (c - 'A' + 10) : 0;
}

inline constexpr uint8_t HexToByte(const char* hex) {
    return (HexCharToInt(hex[0]) << 4) | HexCharToInt(hex[1]);
}

inline constexpr COLORREF HexRGB(const char* hex) {
	return RGB(HexToByte(hex + 1), HexToByte(hex + 3), HexToByte(hex + 5));
}

std::string Second2WString(uint32_t second);

#endif // !EASYMUSIC_UTILS_H_
