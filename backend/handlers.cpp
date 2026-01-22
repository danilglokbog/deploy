#include "handlers.h"
#include "utils.h"
using namespace std;
Handlers::Handlers(Database& database, Auth& authentication) : db(database), auth(authentication) {}

string Handlers::extractToken(const HttpRequest& req) {
    auto it = req.headers.find("authorization");
    if (it == req.headers.end()) return "";
    string authHeader = it->second;
    if (authHeader.substr(0, 7) == "Bearer ") {
        return authHeader.substr(7);
    }
    return "";
}

HttpResponse Handlers::jsonResponse(const JsonValue& data, int code) {
    HttpResponse res;
    res.statusCode = code;
    res.headers["Content-Type"] = "application/json; charset=utf-8";
    res.body = data.serialize();
    return res;
}

HttpResponse Handlers::errorResponse(const string& message, int code) {
    JsonObject obj;
    obj["success"] = false;
    obj["error"] = message;
    return jsonResponse(JsonValue(obj), code);
}

HttpResponse Handlers::unauthorizedResponse() {
    return errorResponse("Требуется авторизация", 401);
}

static string getString(const JsonObject& obj, const string& key, const string& def = "") {
    auto it = obj.find(key);
    if (it != obj.end() && it->second.isString()) return it->second.as_string();
    return def;
}

static double getNumber(const JsonObject& obj, const string& key, double def = 0) {
    auto it = obj.find(key);
    if (it != obj.end() && it->second.isNumber()) return it->second.as_number();
    return def;
}

static bool getBool(const JsonObject& obj, const string& key, bool def = false) {
    auto it = obj.find(key);
    if (it != obj.end() && it->second.isBool()) return it->second.as_bool();
    return def;
}

HttpResponse Handlers::handleRegister(const HttpRequest& req) {
    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    string lastName = getString(obj, "last_name");
    string firstName = getString(obj, "first_name");
    string password = getString(obj, "password");
    
    if (lastName.empty() || firstName.empty() || password.empty()) {
        return errorResponse("Фамилия, имя и пароль обязательны");
    }

    string middleName = getString(obj, "middle_name");
    string role = getString(obj, "role", "user");

    auto result = auth.registerUser(lastName, firstName, middleName, password, role);
    bool success = getBool(result.as_object(), "success");
    return jsonResponse(result, success ? 201 : 400);
}

HttpResponse Handlers::handleLogin(const HttpRequest& req) {
    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    string lastName = getString(obj, "last_name");
    string firstName = getString(obj, "first_name");
    string password = getString(obj, "password");
    
    if (lastName.empty() || firstName.empty() || password.empty()) {
        return errorResponse("Фамилия, имя и пароль обязательны");
    }

    string middleName = getString(obj, "middle_name");

    auto result = auth.login(lastName, firstName, middleName, password);
    bool success = getBool(result.as_object(), "success");
    return jsonResponse(result, success ? 200 : 401);
}

HttpResponse Handlers::handleMe(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    JsonObject result;
    result["id"] = user->id;
    result["last_name"] = user->lastName;
    result["first_name"] = user->firstName;
    result["middle_name"] = user->middleName;
    result["role"] = user->role;
    return jsonResponse(JsonValue(result));
}

HttpResponse Handlers::handleGetIncidents(const HttpRequest& req) {
    string token = extractToken(req);
    if (!auth.verifyToken(token)) return unauthorizedResponse();

    auto incidents = db.execute("get_all_incidents", {});
    return jsonResponse(incidents);
}

HttpResponse Handlers::handleCreateIncident(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    string title = getString(obj, "title");
    if (title.empty()) return errorResponse("Название инцидента обязательно");
    
    string description = getString(obj, "description");
    string severity = getString(obj, "severity", "medium");
    string status = getString(obj, "status", "open");
    
    string assetId;
    auto it = obj.find("asset_id");
    if (it != obj.end() && it->second.isNumber()) {
        assetId = to_string(static_cast<int>(it->second.as_number()));
    }

    auto result = db.execute("create_incident", {
        title, description, severity, status, to_string(user->id), assetId
    });

    db.execute("create_audit_log", {
        to_string(user->id), "CREATE_INCIDENT", "Создан инцидент: " + title
    });

    JsonObject response;
    response["success"] = true;
    response["message"] = "Инцидент создан";
    return jsonResponse(JsonValue(response), 201);
}

HttpResponse Handlers::handleUpdateIncident(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    int id = static_cast<int>(getNumber(obj, "id"));
    if (id == 0) return errorResponse("ID инцидента обязателен");
    
    string title = getString(obj, "title");
    string description = getString(obj, "description");
    string severity = getString(obj, "severity");
    string status = getString(obj, "status");

    db.execute("update_incident", {title, description, severity, status, to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "UPDATE_INCIDENT", "Обновлен инцидент ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleDeleteIncident(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("ID инцидента обязателен");

    int id = static_cast<int>(getNumber(json.as_object(), "id"));
    if (id == 0) return errorResponse("ID инцидента обязателен");
    
    db.execute("delete_incident", {to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "DELETE_INCIDENT", "Удален инцидент ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleGetAssets(const HttpRequest& req) {
    string token = extractToken(req);
    if (!auth.verifyToken(token)) return unauthorizedResponse();

    auto assets = db.execute("get_all_assets", {});
    return jsonResponse(assets);
}

HttpResponse Handlers::handleCreateAsset(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    string name = getString(obj, "name");
    if (name.empty()) return errorResponse("Название актива обязательно");
    
    string type = getString(obj, "type");
    string ipAddress = getString(obj, "ip_address");
    string location = getString(obj, "location");
    string status = getString(obj, "status", "active");

    db.execute("create_asset", {name, type, ipAddress, location, status});

    db.execute("create_audit_log", {
        to_string(user->id), "CREATE_ASSET", "Создан актив: " + name
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response), 201);
}

HttpResponse Handlers::handleUpdateAsset(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    int id = static_cast<int>(getNumber(obj, "id"));
    if (id == 0) return errorResponse("ID актива обязателен");
    
    string name = getString(obj, "name");
    string type = getString(obj, "type");
    string ipAddress = getString(obj, "ip_address");
    string location = getString(obj, "location");
    string status = getString(obj, "status");

    db.execute("update_asset", {name, type, ipAddress, location, status, to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "UPDATE_ASSET", "Обновлен актив ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleDeleteAsset(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("ID актива обязателен");

    int id = static_cast<int>(getNumber(json.as_object(), "id"));
    if (id == 0) return errorResponse("ID актива обязателен");
    
    db.execute("delete_asset", {to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "DELETE_ASSET", "Удален актив ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleGetReports(const HttpRequest& req) {
    string token = extractToken(req);
    if (!auth.verifyToken(token)) return unauthorizedResponse();

    auto reports = db.execute("get_all_reports", {});
    return jsonResponse(reports);
}

HttpResponse Handlers::handleCreateReport(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("Неверный формат данных");

    const auto& obj = json.as_object();
    string title = getString(obj, "title");
    if (title.empty()) return errorResponse("Название отчета обязательно");
    
    string type = getString(obj, "type");
    string content = getString(obj, "content");

    db.execute("create_report", {title, type, content, to_string(user->id)});

    db.execute("create_audit_log", {
        to_string(user->id), "CREATE_REPORT", "Создан отчет: " + title
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response), 201);
}

HttpResponse Handlers::handleDeleteReport(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("ID отчета обязателен");

    int id = static_cast<int>(getNumber(json.as_object(), "id"));
    if (id == 0) return errorResponse("ID отчета обязателен");
    
    db.execute("delete_report", {to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "DELETE_REPORT", "Удален отчет ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleGetAuditLogs(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto logs = db.execute("get_audit_logs", {});
    return jsonResponse(logs);
}

HttpResponse Handlers::handleGetUsers(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto users = db.execute("get_all_users", {});
    return jsonResponse(users);
}

HttpResponse Handlers::handleDeleteUser(const HttpRequest& req) {
    string token = extractToken(req);
    auto user = auth.getUserFromToken(token);
    if (!user) return unauthorizedResponse();
    if (user->role != "admin") return errorResponse("Нет прав доступа", 403);

    auto json = JsonParser::parse(req.body);
    if (!json.isObject()) return errorResponse("ID пользователя обязателен");

    int id = static_cast<int>(getNumber(json.as_object(), "id"));
    if (id == 0) return errorResponse("ID пользователя обязателен");
    if (id == user->id) return errorResponse("Нельзя удалить самого себя");
    
    db.execute("delete_user", {to_string(id)});

    db.execute("create_audit_log", {
        to_string(user->id), "DELETE_USER", "Удален пользователь ID: " + to_string(id)
    });

    JsonObject response;
    response["success"] = true;
    return jsonResponse(JsonValue(response));
}

HttpResponse Handlers::handleGetStats(const HttpRequest& req) {
    string token = extractToken(req);
    if (!auth.verifyToken(token)) return unauthorizedResponse();

    auto incidentsCount = db.execute("count_incidents", {});
    auto assetsCount = db.execute("count_assets", {});
    auto usersCount = db.execute("count_users", {});
    auto openIncidents = db.execute("count_open_incidents", {});
    auto criticalIncidents = db.execute("count_critical_incidents", {});
    auto inProgressIncidents = db.execute("count_in_progress_incidents", {});
    auto activitiesToday = db.execute("count_activities_today", {});

    JsonObject stats;
    
    if (incidentsCount.isArray() && !incidentsCount.as_array().empty()) {
        const auto& row = incidentsCount.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["total_incidents"] = it->second;
    }
    if (assetsCount.isArray() && !assetsCount.as_array().empty()) {
        const auto& row = assetsCount.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["total_assets"] = it->second;
    }
    if (usersCount.isArray() && !usersCount.as_array().empty()) {
        const auto& row = usersCount.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["total_users"] = it->second;
    }
    if (openIncidents.isArray() && !openIncidents.as_array().empty()) {
        const auto& row = openIncidents.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["open_incidents"] = it->second;
    }
    if (criticalIncidents.isArray() && !criticalIncidents.as_array().empty()) {
        const auto& row = criticalIncidents.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["critical_incidents"] = it->second;
    }
    if (inProgressIncidents.isArray() && !inProgressIncidents.as_array().empty()) {
        const auto& row = inProgressIncidents.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["in_progress_incidents"] = it->second;
    }
    if (activitiesToday.isArray() && !activitiesToday.as_array().empty()) {
        const auto& row = activitiesToday.as_array()[0].as_object();
        auto it = row.find("count");
        if (it != row.end()) stats["activities_today"] = it->second;
    }

    return jsonResponse(JsonValue(stats));
}
