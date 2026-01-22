#include "auth.h"
#include "crypto.h"
#include "jwt.h"
#include <sstream>

using namespace std;

Auth::Auth(Database& database, const string& secret) : db(database), jwtSecret(secret) {}

JsonValue Auth::registerUser(const string& lastName, const string& firstName,
                             const string& middleName, const string& password,
                             const string& role) {
    auto existing = db.execute("get_user_by_fio", {lastName, firstName, middleName});
    if (existing.isArray() && existing.as_array().size() > 0) {
        JsonObject result;
        result["success"] = false;
        result["error"] = "Пользователь с таким ФИО уже существует";
        return JsonValue(result);
    }
    string passwordHash = PasswordHasher::hashPassword(password);

    string salt;
    istringstream iss(passwordHash);
    getline(iss, salt, '$');
    
    auto res = db.execute("create_user", {lastName, firstName, middleName, passwordHash, salt, role});
    if (res.isObject()) {
        auto it = res.as_object().find("error");
        if (it != res.as_object().end()) {
            JsonObject result;
            result["success"] = false;
            result["error"] = it->second.as_string();
            return JsonValue(result);
        }
    }
    JsonObject result;
    result["success"] = true;
    result["message"] = "Регистрация успешна";
    return JsonValue(result);
}

JsonValue Auth::login(const string& lastName, const string& firstName,
                      const string& middleName, const string& password) {
    auto users = db.execute("get_user_by_fio", {lastName, firstName, middleName});
    if (!users.isArray() || users.as_array().empty()) {
        JsonObject result;
        result["success"] = false;
        result["error"] = "Пользователь не найден";
        return JsonValue(result);
    }
    const auto& user = users.as_array()[0].as_object();
    auto hashIt = user.find("password_hash");
    if (hashIt == user.end()) {
        JsonObject result;
        result["success"] = false;
        result["error"] = "Ошибка данных пользователя";
        return JsonValue(result);
    }
    string storedHash = hashIt->second.as_string();
    if (!PasswordHasher::verifyPassword(password, storedHash)) {
        JsonObject result;
        result["success"] = false;
        result["error"] = "Неверный пароль";
        return JsonValue(result);
    }
    auto idIt = user.find("id");
    auto roleIt = user.find("role");
    auto lnIt = user.find("last_name");
    auto fnIt = user.find("first_name");
    auto mnIt = user.find("middle_name");
    int userId = (idIt != user.end()) ? static_cast<int>(idIt->second.as_number()) : 0;
    string userRole = (roleIt != user.end()) ? roleIt->second.as_string() : "user";
    JsonObject payload;
    payload["user_id"] = userId;
    payload["role"] = userRole;
    string token = JWT::create(JsonValue(payload), jwtSecret);
    db.execute("create_audit_log", {
        to_string(userId),
        "LOGIN",
        "Пользователь вошел в систему"
    });
    JsonObject result;
    result["success"] = true;
    result["token"] = token;
    result["user_id"] = userId;
    result["last_name"] = (lnIt != user.end()) ? lnIt->second : JsonValue("");
    result["first_name"] = (fnIt != user.end()) ? fnIt->second : JsonValue("");
    result["middle_name"] = (mnIt != user.end()) ? mnIt->second : JsonValue("");
    result["role"] = userRole;
    return JsonValue(result);
}

bool Auth::verifyToken(const string& token) {
    JsonValue payload;
    return JWT::verify(token, jwtSecret, payload);
}

optional<UserInfo> Auth::getUserFromToken(const string& token) {
    JsonValue payload;
    if (!JWT::verify(token, jwtSecret, payload)) return nullopt;

    string userIdStr = JWT::extractUserId(token, jwtSecret);
    if (userIdStr.empty()) return nullopt;
    int userId = stoi(userIdStr);
    if (userId <= 0) return nullopt;
    auto users = db.execute("get_user_by_id", {to_string(userId)});
    if (!users.isArray() || users.as_array().empty()) return nullopt;
    const auto& user = users.as_array()[0].as_object();
    UserInfo info;
    info.id = userId;
    auto lnIt = user.find("last_name");
    auto fnIt = user.find("first_name");
    auto mnIt = user.find("middle_name");
    auto roleIt = user.find("role");
    info.lastName = (lnIt != user.end()) ? lnIt->second.as_string() : "";
    info.firstName = (fnIt != user.end()) ? fnIt->second.as_string() : "";
    info.middleName = (mnIt != user.end()) ? mnIt->second.as_string() : "";
    info.role = (roleIt != user.end()) ? roleIt->second.as_string() : "user";
    return info;
}

bool Auth::isAdmin(const string& token) {
    auto user = getUserFromToken(token);
    return user.has_value() && user->role == "admin";
}

