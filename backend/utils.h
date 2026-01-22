#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <map>

std::string urlDecode(const std::string& str);
std::string urlEncode(const std::string& str);
std::map<std::string, std::string> parseQueryString(const std::string& query);
std::string trim(const std::string& str);
std::vector<std::string> split(const std::string& str, char delimiter);
std::string toLower(const std::string& str);
std::string getCurrentTimestamp();
long long getCurrentUnixTime();
std::string generateRandomString(size_t length);
bool startsWith(const std::string& str, const std::string& prefix);
bool endsWith(const std::string& str, const std::string& suffix);
std::string replaceAll(const std::string& str, const std::string& from, const std::string& to);
std::string escapeJsonString(const std::string& str);

#endif
