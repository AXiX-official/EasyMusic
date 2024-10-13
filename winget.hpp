#pragma once

#include <windows.h>
#include <winhttp.h>
#include <string>
#include <map>
#include <vector>

namespace wgt {
    using Header = std::map<std::string, std::string>;

    struct HttpResponse {
        int error_code;
        std::string text;
    };

    inline HttpResponse Get(const std::string& url, const Header& headers = {}) {
        HINTERNET hSession = WinHttpOpen(L"HTTPGET/1.0",  
                                         WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                         WINHTTP_NO_PROXY_NAME, 
                                         WINHTTP_NO_PROXY_BYPASS, 0);
        if (!hSession) {
            return { static_cast<int>(GetLastError()), "WinHttpOpen failed" };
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
            WinHttpCloseHandle(hSession);
            return { error_code, "WinHttpCrackUrl failed" };
        }

        HINTERNET hConnect = WinHttpConnect(hSession, urlComp.lpszHostName, urlComp.nPort, 0);
        if (!hConnect) {
            int error_code = static_cast<int>(GetLastError());
            WinHttpCloseHandle(hSession);
            return { error_code, "WinHttpConnect failed" };
        }

        HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", urlComp.lpszUrlPath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, urlComp.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
        if (!hRequest) {
            int error_code = static_cast<int>(GetLastError());
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return { error_code, "WinHttpOpenRequest failed" };
        }

        for (const auto& [key, value] : headers) {
            std::wstring header = std::wstring(key.begin(), key.end()) + L": " + std::wstring(value.begin(), value.end());
            if (!WinHttpAddRequestHeaders(hRequest, header.c_str(), -1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
                int error_code = static_cast<int>(GetLastError());
                WinHttpCloseHandle(hRequest);
                WinHttpCloseHandle(hConnect);
                WinHttpCloseHandle(hSession);
                return { error_code, "WinHttpAddRequestHeaders failed" };
            }
        }

        if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            int error_code = static_cast<int>(GetLastError());
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return { error_code, "WinHttpSendRequest failed" };
        }

        if (!WinHttpReceiveResponse(hRequest, NULL)) {
            int error_code = static_cast<int>(GetLastError());
            WinHttpCloseHandle(hRequest);
            WinHttpCloseHandle(hConnect);
            WinHttpCloseHandle(hSession);
            return { error_code, "WinHttpReceiveResponse failed" };
        }

        std::vector<char> buffer(4096);
        DWORD bytesRead;
        std::string response;

        while (WinHttpReadData(hRequest, buffer.data(), buffer.size() - 1, &bytesRead) && bytesRead != 0) {
            buffer[bytesRead] = '\0';
            response.append(buffer.data(), bytesRead);
        }

        int error_code = static_cast<int>(GetLastError());
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);

        return { error_code, response };
    }
}