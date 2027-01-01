#include "Hasher.h"
#include "../core/VcsException.h"
#include <openssl/sha.h>
namespace algorithms {
std::string Hasher::hash(const std::string& type, const std::string& content) {
    std::string input = type + " " + std::to_string(content.size()) + '\0' + content;
    unsigned char digest[SHA_DIGEST_LENGTH];
    if (!SHA1(reinterpret_cast<const unsigned char*>(input.data()), input.size(), digest))
        throw core::VcsException("SHA-1 failed");
    const char* hex = "0123456789abcdef";
    std::string result;
    for (unsigned char b : digest) { result += hex[b >> 4]; result += hex[b & 15]; }
    return result;
}
}
