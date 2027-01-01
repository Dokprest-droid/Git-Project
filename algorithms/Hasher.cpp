#include "Hasher.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/sha.h>
#endif

namespace algorithms {
    using std::string;

    string Hasher::digest(const string& type, const string& bytes) {
        string input = type + " " + std::to_string(bytes.size()) + '\0' + bytes;
        unsigned char result[20];
#ifdef _WIN32
        core::require(input.size() <= 0xffffffffu, "Input too large");
        BCRYPT_ALG_HANDLE alg = nullptr;
        core::require(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM,
                      nullptr, 0) >= 0, "SHA-1 unavailable");
        auto status = BCryptHash(alg, nullptr, 0, reinterpret_cast<PUCHAR>(input.data()),
                                 static_cast<ULONG>(input.size()), result, 20);
        BCryptCloseAlgorithmProvider(alg, 0);
        core::require(status >= 0, "Hash failed");
#else
        core::require(SHA1(reinterpret_cast<const unsigned char*>(input.data()),
                           input.size(), result), "Hash failed");
#endif
        const char* digits = "0123456789abcdef";
        string hex;
        for (auto byte : result) {
            hex += digits[byte >> 4];
            hex += digits[byte & 15];
        }
        return hex;
    }

    string Hasher::commit(const core::Commit& c) {
        string bytes = c.parentHash + '\n';
        core::Paths paths;
        c.files.forEach([&](const string& path, const auto&) { paths.add(path); });
        for (const auto& path : paths)
            bytes += path + '\0' + c.files.find(path)->hash + '\n';
        bytes += c.author + '\0' + c.email + '\0' + std::to_string(c.timestamp) + '\0' + c.message;
        return digest("commit", bytes);
    }
}
