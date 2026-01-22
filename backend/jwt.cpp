#include "jwt.h"
#include "crypto.h"
#include <ctime>
#include <sstream>
using namespace std;
static const string base64Chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

string Base64::encode(const string& input) {
    string result;
    int val = 0, bits = -6;
    for (unsigned char c : input) {
        val = (val << 8) + c;
        bits += 8;
        while (bits >= 0) {
            result += base64Chars[(val >> bits) & 0x3F];
            bits -= 6;
        }
    }
    if (bits > -6) result += base64Chars[((val << 8) >> (bits + 8)) & 0x3F];
    return result;
}

string Base64::encodeUrl(const string& input) {
    string result = encode(input);
    for (char& c : result) {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }
    while (!result.empty() && result.back() == '=') result.pop_back();
    return result;
}

string Base64::decode(const string& input) {
    string result;
    vector<int> T(256, -1);
    for (int i = 0; i < 64; i++) T[base64Chars[i]] = i;
    T['-'] = 62; T['_'] = 63;
    int val = 0, bits = -8;
    for (unsigned char c : input) {
        if (T[c] == -1) continue;
        val = (val << 6) + T[c];
        bits += 6;
        if (bits >= 0) {
            result += char((val >> bits) & 0xFF);
            bits -= 8;
        }
    }
    return result;
}

string Base64::encodeBytes(const vector<uint8_t>& input) {
    return encode(string(input.begin(), input.end()));
}

string Base64::encodeUrlBytes(const vector<uint8_t>& input) {
    return encodeUrl(string(input.begin(), input.end()));
}

string JWT::create(const JsonValue& payload, const string& secret, long long expirySeconds) {
    JsonObject header;
    header["alg"] = "HS256";
    header["typ"] = "JWT";
    JsonValue headerJson(header);

    JsonObject payloadObj = payload.as_object();
    long long now = static_cast<long long>(time(nullptr));
    payloadObj["iat"] = now;
    payloadObj["exp"] = now + expirySeconds;
    JsonValue payloadJson(payloadObj);

    string headerB64 = Base64::encodeUrl(headerJson.to_string());
    string payloadB64 = Base64::encodeUrl(payloadJson.to_string());
    string signatureInput = headerB64 + "." + payloadB64;
    auto signature = HMAC_SHA256::compute(secret, signatureInput);
    string signatureB64 = Base64::encodeUrlBytes(signature);

    return headerB64 + "." + payloadB64 + "." + signatureB64;
}

bool JWT::verify(const string& token, const string& secret, JsonValue& payloadOut) {
    // Parse token using stringstream
    istringstream iss(token);
    string headerB64, payloadB64, signatureB64;
    
    if (!getline(iss, headerB64, '.')) return false;
    if (!getline(iss, payloadB64, '.')) return false;
    if (!getline(iss, signatureB64, '.')) return false;

    string signatureInput = headerB64 + "." + payloadB64;
    auto expectedSig = HMAC_SHA256::compute(secret, signatureInput);
    string expectedSigB64 = Base64::encodeUrlBytes(expectedSig);

    if (signatureB64.size() != expectedSigB64.size()) return false;
    int result = 0;
    for (size_t i = 0; i < signatureB64.size(); ++i)
        result |= signatureB64[i] ^ expectedSigB64[i];
    if (result != 0) return false;

    string payloadStr = Base64::decode(payloadB64);
    try {
        payloadOut = JsonParser::parseJson(payloadStr);
    } catch (...) {
        return false;
    }

    if (payloadOut.has("exp")) {
        long long exp = static_cast<long long>(payloadOut.get("exp").as_number());
        long long now = static_cast<long long>(time(nullptr));
        if (now > exp) return false;
    }

    return true;
}

string JWT::extractUserId(const string& token, const string& secret) {
    JsonValue payload;
    if (!verify(token, secret, payload)) return "";
    if (!payload.has("user_id")) return "";
    return to_string(payload.get("user_id").as_int());
}
