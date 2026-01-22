#ifndef JWT_H
#define JWT_H

#include <string>
#include <vector>
#include <cstdint>
#include "json.h"

class Base64 {
public:
    static std::string encode(const std::string& input);
    static std::string encodeUrl(const std::string& input);
    static std::string decode(const std::string& input);
    static std::string encodeBytes(const std::vector<uint8_t>& input);
    static std::string encodeUrlBytes(const std::vector<uint8_t>& input);
};

class JWT {
public:
    static std::string create(const JsonValue& payload, const std::string& secret, long long expirySeconds = 86400);
    static bool verify(const std::string& token, const std::string& secret, JsonValue& payloadOut);
    static std::string extractUserId(const std::string& token, const std::string& secret);
};

#endif
