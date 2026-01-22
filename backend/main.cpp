#include <iostream>
#include <cstdlib>
#include <thread>
#include <chrono>
#include "http_server.h"
#include "database.h"
#include "auth.h"
#include "handlers.h"
using namespace std;
int main() {
    string dbHost = getenv("DB_HOST");
    string dbPort = getenv("DB_PORT");
    string dbName = getenv("DB_NAME");
    string dbUser = getenv("DB_USER");
    string dbPass = getenv("DB_PASSWORD");
    string jwtSecret = getenv("JWT_SECRET");
    int port = stoi(getenv("SERVER_PORT"));

    Database db;

    for (int i = 0; i < 30; i++) {
        if (db.connect(dbHost, dbPort, dbName, dbUser, dbPass, "/app/queries.sql")) {
            cout << "Connected to database" << endl;
            break;
        }
        cout << "Waiting for database... (" << (i + 1) << "/30)" << endl;
        this_thread::sleep_for(chrono::seconds(2));
    }

    if (!db.isConnected()) {
        cerr << "Failed to connect to database" << endl;
        return 1;
    }

    Auth auth(db, jwtSecret);
    Handlers handlers(db, auth);
    HttpServer server;

    server.route("POST", "/api/register", [&](const HttpRequest& req) {
        return handlers.handleRegister(req);
    });
    server.route("POST", "/api/login", [&](const HttpRequest& req) {
        return handlers.handleLogin(req);
    });
    server.route("GET", "/api/me", [&](const HttpRequest& req) {
        return handlers.handleMe(req);
    });

    server.route("GET", "/api/incidents", [&](const HttpRequest& req) {
        return handlers.handleGetIncidents(req);
    });
    server.route("POST", "/api/incidents", [&](const HttpRequest& req) {
        return handlers.handleCreateIncident(req);
    });
    server.route("PUT", "/api/incidents", [&](const HttpRequest& req) {
        return handlers.handleUpdateIncident(req);
    });
    server.route("DELETE", "/api/incidents", [&](const HttpRequest& req) {
        return handlers.handleDeleteIncident(req);
    });

    server.route("GET", "/api/assets", [&](const HttpRequest& req) {
        return handlers.handleGetAssets(req);
    });
    server.route("POST", "/api/assets", [&](const HttpRequest& req) {
        return handlers.handleCreateAsset(req);
    });
    server.route("PUT", "/api/assets", [&](const HttpRequest& req) {
        return handlers.handleUpdateAsset(req);
    });
    server.route("DELETE", "/api/assets", [&](const HttpRequest& req) {
        return handlers.handleDeleteAsset(req);
    });

    server.route("GET", "/api/reports", [&](const HttpRequest& req) {
        return handlers.handleGetReports(req);
    });
    server.route("POST", "/api/reports", [&](const HttpRequest& req) {
        return handlers.handleCreateReport(req);
    });
    server.route("DELETE", "/api/reports", [&](const HttpRequest& req) {
        return handlers.handleDeleteReport(req);
    });

    server.route("GET", "/api/audit-logs", [&](const HttpRequest& req) {
        return handlers.handleGetAuditLogs(req);
    });

    server.route("GET", "/api/users", [&](const HttpRequest& req) {
        return handlers.handleGetUsers(req);
    });
    server.route("DELETE", "/api/users", [&](const HttpRequest& req) {
        return handlers.handleDeleteUser(req);
    });

    server.route("GET", "/api/stats", [&](const HttpRequest& req) {
        return handlers.handleGetStats(req);
    });

    cout << "Server starting on port " << port << endl;
    server.start(port);

    return 0;
}
