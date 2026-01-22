#ifndef HANDLERS_H
#define HANDLERS_H

#include "http_server.h"
#include "database.h"
#include "auth.h"
#include "json.h"
#include <functional>

class Handlers {
private:
    Database& db;
    Auth& auth;

    std::string extractToken(const HttpRequest& req);
    HttpResponse jsonResponse(const JsonValue& data, int code = 200);
    HttpResponse errorResponse(const std::string& message, int code = 400);
    HttpResponse unauthorizedResponse();

public:
    Handlers(Database& database, Auth& authentication);

    // Auth endpoints
    HttpResponse handleRegister(const HttpRequest& req);
    HttpResponse handleLogin(const HttpRequest& req);
    HttpResponse handleMe(const HttpRequest& req);

    // Incidents
    HttpResponse handleGetIncidents(const HttpRequest& req);
    HttpResponse handleCreateIncident(const HttpRequest& req);
    HttpResponse handleUpdateIncident(const HttpRequest& req);
    HttpResponse handleDeleteIncident(const HttpRequest& req);

    // Assets
    HttpResponse handleGetAssets(const HttpRequest& req);
    HttpResponse handleCreateAsset(const HttpRequest& req);
    HttpResponse handleUpdateAsset(const HttpRequest& req);
    HttpResponse handleDeleteAsset(const HttpRequest& req);

    // Reports
    HttpResponse handleGetReports(const HttpRequest& req);
    HttpResponse handleCreateReport(const HttpRequest& req);
    HttpResponse handleDeleteReport(const HttpRequest& req);

    // Audit logs
    HttpResponse handleGetAuditLogs(const HttpRequest& req);

    // Users (admin)
    HttpResponse handleGetUsers(const HttpRequest& req);
    HttpResponse handleDeleteUser(const HttpRequest& req);

    // Stats
    HttpResponse handleGetStats(const HttpRequest& req);
};

#endif
