#include "utils.h"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <random>
using namespace std;
string urlDecode(const string& str) {
    string result;
    for (size_t i = 0; i < str.length(); i++) {
        if (str[i] == '%' && i + 2 < str.length()) {
            int hex;
            istringstream iss(str.substr(i + 1, 2));
            if (iss >> hex >> hex) {
                result += static_cast<char>(hex);
                i += 2;
            } else {
                result += str[i];
            }
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}

string urlEncode(const string& str) {
    ostringstream escaped;
    escaped.fill('0');
    escaped << hex;
    for (char c : str) {
        if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else {
            escaped << uppercase;
            escaped << '%' << setw(2) << int(static_cast<unsigned char>(c));
            escaped << nouppercase;
        }
    }
    return escaped.str();
}

map<string, string> parseQueryString(const string& query) {
    map<string, string> result;
    istringstream stream(query);
    string pair;
    while (getline(stream, pair, '&')) {
        istringstream pairStream(pair);
        string key, value;
        if (getline(pairStream, key, '=')) {
            getline(pairStream, value);
            result[urlDecode(key)] = urlDecode(value);
        }
    }
    return result;
}

string trim(const string& str) {
    auto start = find_if_not(str.begin(), str.end(), [](unsigned char c) {
        return isspace(c);
    });
    auto end = find_if_not(str.rbegin(), str.rend(), [](unsigned char c) {
        return isspace(c);
    }).base();
    return (start < end) ? string(start, end) : string();
}

vector<string> split(const string& str, char delimiter) {
    vector<string> result;
    istringstream stream(str);
    string token;
    while (getline(stream, token, delimiter)) {
        result.push_back(token);
    }
    return result;
}

string toLower(const string& str) {
    string result = str;
    transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

string getCurrentTimestamp() {
    auto now = time(nullptr);
    auto tm = *gmtime(&now);
    ostringstream oss;
    oss << put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

long long getCurrentUnixTime() {
    return static_cast<long long>(time(nullptr));
}

string generateRandomString(size_t length) {
    static const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(0, sizeof(charset) - 2);
    string result;
    result.reserve(length);
    for (size_t i = 0; i < length; i++) {
        result += charset[dist(gen)];
    }
    return result;
}

bool startsWith(const string& str, const string& prefix) {
    return str.size() >= prefix.size() && str.compare(0, prefix.size(), prefix) == 0;
}

bool endsWith(const string& str, const string& suffix) {
    return str.size() >= suffix.size() && str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

string replaceAll(const string& str, const string& from, const string& to) {
    if (from.empty()) return str;
    string result;
    istringstream iss(str);
    string part;
    bool first = true;
    size_t pos = 0;
    size_t lastPos = 0;
    string remaining = str;
    result.reserve(str.size());
    
    while (true) {
        size_t found = remaining.find(from);
        if (found == string::npos) {
            result += remaining;
            break;
        }
        result += remaining.substr(0, found);
        result += to;
        remaining = remaining.substr(found + from.length());
    }
    return result;
}

string escapeJsonString(const string& str) {
    ostringstream oss;
    for (char c : str) {
        switch (c) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if ('\x00' <= c && c <= '\x1f') {
                    oss << "\\u" << hex << setw(4) << setfill('0') << static_cast<int>(c);
                } else {
                    oss << c;
                }
        }
    }
    return oss.str();
}
