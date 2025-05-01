#pragma once

#include <windows.h>
#include <winhttp.h>
#include <string>
#include <map>

namespace wgt {
    using Header = std::map<std::string, std::string>;

    struct HttpResponse {
        int error_code;
        std::string text;
    };

    struct WinHttpHandle {
        HINTERNET handle;
        WinHttpHandle(HINTERNET h) : handle(h) {}
        ~WinHttpHandle() {
            if (handle) {
                WinHttpCloseHandle(handle);
            }
        }
    };

    inline HttpResponse Get(const std::string& url, const Header& headers = {}) {
        WinHttpHandle hSession = WinHttpHandle(WinHttpOpen(
            L"HTTPGET/1.0",  
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, 
            WINHTTP_NO_PROXY_BYPASS,
            0
        ));
        if (!hSession.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpOpen failed" };
        }

        URL_COMPONENTS urlComp;
        memset(&urlComp, 0, sizeof(urlComp));
        urlComp.dwStructSize = sizeof(urlComp);

        wchar_t hostName[256];
        wchar_t urlPath[2048];
        urlComp.lpszHostName = hostName;
        urlComp.dwHostNameLength = ARRAYSIZE(hostName);
        urlComp.lpszUrlPath = urlPath;
        urlComp.dwUrlPathLength = ARRAYSIZE(urlPath);

        std::wstring wurl(url.begin(), url.end());
        if (!WinHttpCrackUrl(wurl.c_str(), wurl.length(), 0, &urlComp)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpCrackUrl failed" };
        }

        WinHttpHandle hConnect = WinHttpHandle(WinHttpConnect(hSession.handle, urlComp.lpszHostName, urlComp.nPort, 0));
        if (!hConnect.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpConnect failed" };
        }

        WinHttpHandle hRequest = WinHttpHandle(WinHttpOpenRequest(hConnect.handle, L"GET", urlComp.lpszUrlPath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, urlComp.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
        if (!hRequest.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpOpenRequest failed" };
        }

        for (const auto& [key, value] : headers) {
            std::wstring header = std::wstring(key.begin(), key.end()) + L": " + std::wstring(value.begin(), value.end());
            if (!WinHttpAddRequestHeaders(hRequest.handle, header.c_str(), -1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
                int error_code = static_cast<int>(GetLastError());
                return { error_code, "WinHttpAddRequestHeaders failed" };
            }
        }

        if (!WinHttpSendRequest(hRequest.handle, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpSendRequest failed" };
        }

        if (!WinHttpReceiveResponse(hRequest.handle, NULL)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpReceiveResponse failed" };
        }

        char buffer[4096];
        DWORD bytesRead;
        std::string response;

        while (true) {
            if (!WinHttpReadData(hRequest.handle, buffer, sizeof(buffer) - 1, &bytesRead)) {
                int error_code = static_cast<int>(GetLastError());
                if (error_code != ERROR_SUCCESS) {
                    return { error_code, "WinHttpReadData failed" };
                }
                break;
            }
            if (bytesRead == 0) {
                break;
            }
            buffer[bytesRead] = '\0';
            response.append(buffer, bytesRead);
        }
    
        return { 0, response };
    }
}