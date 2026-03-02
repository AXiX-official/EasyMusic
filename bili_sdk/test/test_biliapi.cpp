
#include <iostream>
#include <string>
#include <windows.h> // For MultiByteToWideChar and WideCharToMultiByte
#include "../src/biliapi.h"

// Helper function to convert UTF-8 string to console's current encoding
std::string ConvertUtf8ToConsoleEncoding(const std::string& utf8_string) {
    if (utf8_string.empty()) {
        return "";
    }

    // Get the required buffer size for wide characters
    int wide_char_len = MultiByteToWideChar(CP_UTF8, 0, utf8_string.c_str(), -1, nullptr, 0);
    if (wide_char_len == 0) {
        return ""; // Error or empty string
    }

    // Convert to wide characters (UTF-16)
    std::wstring wide_string(wide_char_len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8_string.c_str(), -1, &wide_string[0], wide_char_len);

    // Get the console's current output code page
    UINT console_code_page = GetConsoleOutputCP();

    // Get the required buffer size for the console's encoding
    int multi_byte_len = WideCharToMultiByte(console_code_page, 0, wide_string.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (multi_byte_len == 0) {
        return ""; // Error or empty string
    }

    // Convert to the console's encoding
    std::string console_string(multi_byte_len, '\0');
    WideCharToMultiByte(console_code_page, 0, wide_string.c_str(), -1, &console_string[0], multi_byte_len, nullptr, nullptr);

    return console_string;
}

int main() {
    biliapi::Init();
    std::string keyword = "C++";
    auto [code, result] = biliapi::search::SearchVideo(keyword);
    if (code == 0) {
        std::cout << "Search successful!" << std::endl;
        for (const auto& video : result->videos) {
            std::cout << ConvertUtf8ToConsoleEncoding(video.title) << std::endl;
        }
    } else {
        std::cout << "Search failed with code: " << code << std::endl;
    }
    return 0;
}
