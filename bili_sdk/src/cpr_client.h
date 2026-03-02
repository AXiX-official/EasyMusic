#pragma once

#include "http_client.h"
#include <cpr/cpr.h>

namespace http_client {

class CprHttpClient : public IHttpClient {
public:
    HttpResponse Get(const std::string& url, const Header& headers = {}) override {
        cpr::Header cpr_headers;
        for (const auto& [key, value] : headers) {
            cpr_headers[key] = value;
        }

        cpr::Response r = cpr::Get(cpr::Url{url}, cpr_headers);

        HttpResponse response;
        response.error_code = r.status_code; // cpr status_code can be used as error_code
        response.text = r.text;

        return response;
    }
};

} // namespace http_client
