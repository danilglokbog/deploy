#ifndef AUTH_H
#define AUTH_H

#include <string>
#include <optional>
#include "database.h"
#include "json.h"

struct UserInfo {
    int id;
    std::string lastName;
    std::string firstName;
    std::string middleName;
    std::string role;
};

class Auth {
private:
    Database& db;
    std::string jwtSecret;

public:
    Auth(Database& database, const std::string& secret);

    JsonValue registerUser(const std::string& lastName, const std::string& firstName,
                           const std::string& middleName, const std::string& password,
                           const std::string& role = "user");
    JsonValue login(const std::string& lastName, const std::string& firstName,
                   const std::string& middleName, const std::string& password);
    bool verifyToken(const std::string& token);
    std::optional<UserInfo> getUserFromToken(const std::string& token);
    bool isAdmin(const std::string& token);
};

#endif
