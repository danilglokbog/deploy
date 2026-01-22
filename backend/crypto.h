#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>
#include <vector>
#include <cstdint>

class SHA256 {
private:
    uint32_t state[8];
    uint8_t data[64];
    uint32_t datalen;
    uint64_t bitlen;
    static const uint32_t k[64];

    static uint32_t rotr(uint32_t x, uint32_t n);
    static uint32_t ch(uint32_t x, uint32_t y, uint32_t z);
    static uint32_t maj(uint32_t x, uint32_t y, uint32_t z);
    static uint32_t sig0(uint32_t x);
    static uint32_t sig1(uint32_t x);
    static uint32_t ep0(uint32_t x);
    static uint32_t ep1(uint32_t x);
    void transform();

public:
    SHA256();
    void reset();
    void update(const uint8_t* input, size_t len);
    void update(const std::string& input);
    std::vector<uint8_t> finalize();
    static std::string hashString(const std::string& input);
};

class HMAC_SHA256 {
public:
    static std::vector<uint8_t> compute(const std::string& key, const std::string& message);
    static std::string computeHex(const std::string& key, const std::string& message);
};

class PasswordHasher {
public:
    static std::string generateSalt(size_t length = 32);
    static std::string hashPassword(const std::string& password, const std::string& salt, int iterations = 10000);
    static std::string hashPassword(const std::string& password);
    static bool verifyPassword(const std::string& password, const std::string& hash);
};

#endif
