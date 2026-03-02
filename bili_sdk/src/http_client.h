#pragma once

#include <string>
#include <map>
#include <tuple>

namespace http_client {

using Header = std::map<std::string, std::string>;

struct HttpResponse {
    int error_code;
    std::string text;
};

// Abstract interface for HTTP client
class IHttpClient {
public:
    virtual ~IHttpClient() = default;
    virtual HttpResponse Get(const std::string& url, const Header& headers = {}) = 0;
};

} // namespace http_client
