#include <string>
#include <windows.h>

static std::wstring s2ws(const std::string& str) {
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

static std::string ws2s(const std::wstring& wstr) {
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

class String {
public:
    // 构造函数
    String(const std::string& str) 
        : str_(str), wstr_(s2ws(str)), is_str_cached_(true), is_wstr_cached_(true) {}
    String(const std::wstring& wstr) 
        : wstr_(wstr), str_(ws2s(wstr)), is_str_cached_(true), is_wstr_cached_(true) {}
    String(const char* str) 
        : str_(str), wstr_(s2ws(str)), is_str_cached_(true), is_wstr_cached_(true) {}
    String(const wchar_t* wstr) 
        : wstr_(wstr), str_(ws2s(wstr)), is_str_cached_(true), is_wstr_cached_(true) {}

    ~String() = default;

    operator std::string() const {
        return str_;
    }

    operator std::wstring() const {
        return wstr_;
    }

    operator std::string_view() const {
        return std::string_view(str_);
    }

    operator std::wstring_view() const {
        return std::wstring_view(wstr_);
    }

    /*operator const char*() const {
        return str_.c_str();
    }

    operator const wchar_t*() const {
        return wstr_.c_str();
    }*/

private:
    const std::string str_;
    const std::wstring wstr_;
    mutable bool is_str_cached_;
    mutable bool is_wstr_cached_;
};