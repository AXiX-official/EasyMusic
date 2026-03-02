#pragma once

#include "md5_hasher.h"
#include <windows.h>
#include <wincrypt.h>
#include <string>
#include <sstream>
#include <iomanip>

namespace md5_hasher {

class WinMd5Hasher : public IMd5Hasher {
public:
    std::string GetMd5Hex(const std::string& input_str) override {
        HCRYPTPROV hProv = 0;
        HCRYPTHASH hHash = 0;
        BYTE hash[16];
        DWORD hash_len = 16;
        std::ostringstream oss;

        // Initialize the cryptographic provider
        if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
            throw std::runtime_error("CryptAcquireContext failed");
        }

        // Create the hash object
        if (!CryptCreateHash(hProv, CALG_MD5, 0, 0, &hHash)) {
            CryptReleaseContext(hProv, 0);
            throw std::runtime_error("CryptCreateHash failed");
        }

        // Hash the input string
        if (!CryptHashData(hHash, reinterpret_cast<const BYTE*>(input_str.c_str()), input_str.length(), 0)) {
            CryptDestroyHash(hHash);
            CryptReleaseContext(hProv, 0);
            throw std::runtime_error("CryptHashData failed");
        }

        // Get the hash value
        if (!CryptGetHashParam(hHash, HP_HASHVAL, hash, &hash_len, 0)) {
            CryptDestroyHash(hHash);
            CryptReleaseContext(hProv, 0);
            throw std::runtime_error("CryptGetHashParam failed");
        }

        // Convert the hash value to a hexadecimal string
        for (DWORD i = 0; i < hash_len; ++i) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
        }

        // Clean up
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);

        return oss.str();
    }
};

} // namespace md5_hasher
