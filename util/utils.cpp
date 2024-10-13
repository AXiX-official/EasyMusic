#include "utils.h"

#include <string>

std::string URLEncode(const std::wstring& originalText)
{
    std::string ret;
    constexpr auto hex = L"0123456789abcdef";
    for (auto& ch : originalText)
    {
        if ((L'a' <= ch && ch <= L'z')
            || (L'A' <= ch && ch <= L'Z')
            || (L'0' <= ch && ch <= L'9')) {
            ret += ch;
        }
        else {
            ret += L'%';
            ret += hex[ch >> 4];
            ret += hex[ch & 15];
        }
    }
    return std::move(ret);
}

HBITMAP LoadJPGAsBitmap(const std::string& data) {
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE, data.size());
    if (!hGlobal) {
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return nullptr;
    }

    void* pData = GlobalLock(hGlobal);
    if (!pData) {
        GlobalFree(hGlobal);
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return nullptr;
    }

    memcpy(pData, data.data(), data.size());
    GlobalUnlock(hGlobal);

    IStream* pStream = nullptr;
    if (CreateStreamOnHGlobal(hGlobal, TRUE, &pStream) != S_OK) {
        GlobalFree(hGlobal);
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return nullptr;
    }

    Gdiplus::Bitmap* bitmap = Gdiplus::Bitmap::FromStream(pStream);
    HBITMAP hBitmap = NULL;
    if (bitmap && bitmap->GetLastStatus() == Gdiplus::Ok) {
        bitmap->GetHBITMAP(Gdiplus::Color(0, 0, 0), &hBitmap);
    }

    if (pStream) {
        pStream->Release();
    }
    if (hGlobal) {
        GlobalFree(hGlobal);
    }
    if (bitmap) {
        delete bitmap;
    }
    
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return hBitmap;
}

std::string Second2WString(uint32_t second) {
    uint32_t hours = second / 3600;
    uint32_t minutes = (second % 3600) / 60;
    uint32_t seconds = second % 60;

    std::stringstream ss;
    if (hours > 0) {
        ss << std::setw(2) << std::setfill('0') << hours << ":";
    }
    ss << std::setw(2) << std::setfill('0') << minutes << ":"
       << std::setw(2) << std::setfill('0') << seconds;

    return ss.str();
}