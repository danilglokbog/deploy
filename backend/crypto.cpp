#include "crypto.h"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <random>

using namespace std;
const uint32_t SHA256::k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

uint32_t SHA256::rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }
uint32_t SHA256::ch(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (~x & z); }
uint32_t SHA256::maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }
uint32_t SHA256::sig0(uint32_t x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); }
uint32_t SHA256::sig1(uint32_t x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); }
uint32_t SHA256::ep0(uint32_t x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); }
uint32_t SHA256::ep1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }

void SHA256::transform() {
    uint32_t m[64], a, b, c, d, e, f, g, h, t1, t2;
    for (int i = 0, j = 0; i < 16; ++i, j += 4)
        m[i] = (data[j] << 24) | (data[j + 1] << 16) | (data[j + 2] << 8) | data[j + 3];
    for (int i = 16; i < 64; ++i)
        m[i] = ep1(m[i - 2]) + m[i - 7] + ep0(m[i - 15]) + m[i - 16];
    a = state[0]; b = state[1]; c = state[2]; d = state[3];
    e = state[4]; f = state[5]; g = state[6]; h = state[7];
    for (int i = 0; i < 64; ++i) {
        t1 = h + sig1(e) + ch(e, f, g) + k[i] + m[i];
        t2 = sig0(a) + maj(a, b, c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

SHA256::SHA256() { reset(); }

void SHA256::reset() {
    datalen = 0;
    bitlen = 0;
    state[0] = 0x6a09e667; state[1] = 0xbb67ae85;
    state[2] = 0x3c6ef372; state[3] = 0xa54ff53a;
    state[4] = 0x510e527f; state[5] = 0x9b05688c;
    state[6] = 0x1f83d9ab; state[7] = 0x5be0cd19;
}

void SHA256::update(const uint8_t* input, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        data[datalen++] = input[i];
        if (datalen == 64) {
            transform();
            bitlen += 512;
            datalen = 0;
        }
    }
}

void SHA256::update(const string& input) {
    update(reinterpret_cast<const uint8_t*>(input.c_str()), input.size());
}

vector<uint8_t> SHA256::finalize() {
    uint32_t i = datalen;
    if (datalen < 56) {
        data[i++] = 0x80;
        while (i < 56) data[i++] = 0x00;
    } else {
        data[i++] = 0x80;
        while (i < 64) data[i++] = 0x00;
        transform();
        memset(data, 0, 56);
    }
    bitlen += datalen * 8;
    data[63] = bitlen; data[62] = bitlen >> 8;
    data[61] = bitlen >> 16; data[60] = bitlen >> 24;
    data[59] = bitlen >> 32; data[58] = bitlen >> 40;
    data[57] = bitlen >> 48; data[56] = bitlen >> 56;
    transform();
    vector<uint8_t> hash(32);
    for (int j = 0; j < 8; ++j) {
        hash[j * 4] = (state[j] >> 24) & 0xff;
        hash[j * 4 + 1] = (state[j] >> 16) & 0xff;
        hash[j * 4 + 2] = (state[j] >> 8) & 0xff;
        hash[j * 4 + 3] = state[j] & 0xff;
    }
    return hash;
}

string SHA256::hashString(const string& input) {
    SHA256 sha;
    sha.update(input);
    auto hash = sha.finalize();
    ostringstream oss;
    for (uint8_t byte : hash)
        oss << hex << setw(2) << setfill('0') << static_cast<int>(byte);
    return oss.str();
}

vector<uint8_t> HMAC_SHA256::compute(const string& key, const string& message) {
    const size_t blockSize = 64;
    vector<uint8_t> k(blockSize, 0);
    if (key.size() > blockSize) {
        SHA256 sha;
        sha.update(key);
        auto h = sha.finalize();
        copy(h.begin(), h.end(), k.begin());
    } else {
        copy(key.begin(), key.end(), k.begin());
    }
    vector<uint8_t> oKeyPad(blockSize);
    vector<uint8_t> iKeyPad(blockSize);
    for (size_t i = 0; i < blockSize; ++i) {
        oKeyPad[i] = k[i] ^ 0x5c;
        iKeyPad[i] = k[i] ^ 0x36;
    }
    SHA256 inner;
    inner.update(iKeyPad.data(), iKeyPad.size());
    inner.update(message);
    auto innerHash = inner.finalize();
    SHA256 outer;
    outer.update(oKeyPad.data(), oKeyPad.size());
    outer.update(innerHash.data(), innerHash.size());
    return outer.finalize();
}

string HMAC_SHA256::computeHex(const string& key, const string& message) {
    auto hash = compute(key, message);
    ostringstream oss;
    for (uint8_t byte : hash)
        oss << hex << setw(2) << setfill('0') << static_cast<int>(byte);
    return oss.str();
}

string PasswordHasher::generateSalt(size_t length) {
    static const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(0, sizeof(charset) - 2);
    string salt;
    salt.reserve(length);
    for (size_t i = 0; i < length; ++i)
        salt += charset[dist(gen)];
    return salt;
}

string PasswordHasher::hashPassword(const string& password, const string& salt, int iterations) {
    string result = password + salt;
    for (int i = 0; i < iterations; ++i) {
        result = SHA256::hashString(result + salt);
    }
    return salt + "$" + result;
}

string PasswordHasher::hashPassword(const string& password) {
    string salt = generateSalt();
    return hashPassword(password, salt);
}

bool PasswordHasher::verifyPassword(const string& password, const string& hash) {

    istringstream iss(hash);
    string salt;
    if (!getline(iss, salt, '$')) return false;
    
    string expected = hashPassword(password, salt);
    if (expected.size() != hash.size()) return false;
    int result = 0;
    for (size_t i = 0; i < hash.size(); ++i)
        result |= expected[i] ^ hash[i];
    return result == 0;
}
