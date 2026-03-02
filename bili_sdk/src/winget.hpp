#pragma once

#include <windows.h>
#include <winhttp.h>
#include <string>
#include <map>

namespace wgt {
    // Helper to convert UTF-8 std::string to std::wstring
    inline std::wstring s2ws(const std::string& str) {
        if (str.empty()) {
            return L"";
        }
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
        std::wstring wstrTo(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
        return wstrTo;
    }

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

    inline HttpResponse Get(const std::string& url, const Header& headers = {}, const std::string& user_agent = "HTTPGET/1.0") {
        std::wstring w_user_agent = s2ws(user_agent);
        WinHttpHandle hSession = WinHttpHandle(WinHttpOpen(
            w_user_agent.c_str(),
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME, 
            WINHTTP_NO_PROXY_BYPASS,
            0
        ));
        if (!hSession.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpOpen failed. Error: " + std::to_string(error_code) };
        }

        URL_COMPONENTS urlComp;
        memset(&urlComp, 0, sizeof(urlComp));
        urlComp.dwStructSize = sizeof(urlComp);

        // Dynamically handle URL parsing to avoid fixed-size buffer limitations.
        std::wstring wurl = s2ws(url);

        // First, call WinHttpCrackUrl to get the required buffer sizes.
        // We set the buffer pointers to NULL and lengths to 1 to trigger this behavior.
        urlComp.lpszHostName = NULL;
        urlComp.dwHostNameLength = 1; // Non-zero
        urlComp.lpszUrlPath = NULL;
        urlComp.dwUrlPathLength = 1;    // Non-zero

        WinHttpCrackUrl(wurl.c_str(), wurl.length(), 0, &urlComp);

        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpCrackUrl failed to get buffer sizes. Error: " + std::to_string(error_code) };
        }

        // Allocate buffers of the correct size.
        std::wstring hostName(urlComp.dwHostNameLength);
        std::wstring urlPath(urlComp.dwUrlPathLength);

        urlComp.lpszHostName = &hostName[0];
        urlComp.lpszUrlPath = &urlPath[0];

        // Second call to actually parse the components into our new buffers.
        if (!WinHttpCrackUrl(wurl.c_str(), wurl.length(), 0, &urlComp)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpCrackUrl failed. Error: " + std::to_string(error_code) };
        }

        WinHttpHandle hConnect = WinHttpHandle(WinHttpConnect(hSession.handle, urlComp.lpszHostName, urlComp.nPort, 0));
        if (!hConnect.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpConnect failed. Error: " + std::to_string(error_code) };
        }

        WinHttpHandle hRequest = WinHttpHandle(WinHttpOpenRequest(hConnect.handle, L"GET", urlComp.lpszUrlPath, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, urlComp.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
        if (!hRequest.handle) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpOpenRequest failed. Error: " + std::to_string(error_code) };
        }

        for (const auto& [key, value] : headers) {
            std::wstring header = s2ws(key) + L": " + s2ws(value);
            if (!WinHttpAddRequestHeaders(hRequest.handle, header.c_str(), -1, WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
                int error_code = static_cast<int>(GetLastError());
                return { error_code, "WinHttpAddRequestHeaders failed. Error: " + std::to_string(error_code) };
            }
        }

        if (!WinHttpSendRequest(hRequest.handle, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpSendRequest failed. Error: " + std::to_string(error_code) };
        }

        if (!WinHttpReceiveResponse(hRequest.handle, NULL)) {
            int error_code = static_cast<int>(GetLastError());
            return { error_code, "WinHttpReceiveResponse failed. Error: " + std::to_string(error_code) };
        }

        char buffer[4096];
        DWORD bytesRead;
        std::string response;

        while (true) {
            if (!WinHttpReadData(hRequest.handle, buffer, sizeof(buffer), &bytesRead)) {
                int error_code = static_cast<int>(GetLastError());
                if (error_code != ERROR_SUCCESS) {
                    return { error_code, "WinHttpReadData failed. Error: " + std::to_string(error_code) };
                }
                break;
            }
            if (bytesRead == 0) {
                break;
            }
            response.append(buffer, bytesRead);
        }
    
        return { 0, response };
    }
}