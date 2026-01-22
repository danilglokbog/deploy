#include "database.h"
#include <fstream>
#include <sstream>
using namespace std;
Database::Database() : conn(nullptr) {}

Database::~Database() { disconnect(); }

void Database::loadQueries(const string& filepath) {
    ifstream file(filepath);
    if (!file.is_open()) return;
    string line, currentName, currentQuery;
    while (getline(file, line)) {
        if (line.substr(0, 3) == "-- ") {
            if (!currentName.empty() && !currentQuery.empty()) {
                while (!currentQuery.empty() && (currentQuery.back() == ' ' || currentQuery.back() == '\n'))
                    currentQuery.pop_back();
                queries[currentName] = currentQuery;
            }
            currentName = line.substr(3);
            currentQuery.clear();
        } else if (!currentName.empty()) {
            currentQuery += line + " ";
        }
    }
    if (!currentName.empty() && !currentQuery.empty()) {
        while (!currentQuery.empty() && (currentQuery.back() == ' ' || currentQuery.back() == '\n'))
            currentQuery.pop_back();
        queries[currentName] = currentQuery;
    }
}

bool Database::connect(const string& host, const string& port, const string& dbname,
             const string& user, const string& password, const string& queriesPath) {
    string conninfo = "host=" + host + " port=" + port + " dbname=" + dbname +
                          " user=" + user + " password=" + password;
    conn = PQconnectdb(conninfo.c_str());
    if (PQstatus(conn) != CONNECTION_OK) {
        PQfinish(conn);
        conn = nullptr;
        return false;
    }
    PQsetClientEncoding(conn, "UTF8");
    loadQueries(queriesPath);
    return true;
}

void Database::disconnect() {
    if (conn) { PQfinish(conn); conn = nullptr; }
}

bool Database::isConnected() { return conn && PQstatus(conn) == CONNECTION_OK; }

string Database::getQuery(const string& name) {
    auto it = queries.find(name);
    return it != queries.end() ? it->second : "";
}

JsonValue Database::execute(const string& queryName, const vector<string>& params) {
    string query = getQuery(queryName);
    if (query.empty()) {
        JsonObject err;
        err["error"] = "Query not found: " + queryName;
        return JsonValue(err);
    }

    vector<const char*> paramValues;
    for (const auto& p : params) paramValues.push_back(p.c_str());

    PGresult* res = PQexecParams(conn, query.c_str(),
                                 static_cast<int>(params.size()),
                                 nullptr, paramValues.data(),
                                 nullptr, nullptr, 0);

    ExecStatusType status = PQresultStatus(res);
    if (status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK) {
        string error = PQerrorMessage(conn);
        PQclear(res);
        JsonObject err;
        err["error"] = error;
        return JsonValue(err);
    }

    JsonArray rows;
    int nrows = PQntuples(res);
    int ncols = PQnfields(res);

    for (int i = 0; i < nrows; i++) {
        JsonObject row;
        for (int j = 0; j < ncols; j++) {
            string colName = PQfname(res, j);
            if (PQgetisnull(res, i, j)) {
                row[colName] = JsonValue();
            } else {
                string val = PQgetvalue(res, i, j);
                Oid type = PQftype(res, j);
                if (type == 23 || type == 20 || type == 21) {
                    row[colName] = stoll(val);
                } else if (type == 16) {
                    row[colName] = (val == "t" || val == "true");
                } else if (type == 700 || type == 701 || type == 1700) {
                    row[colName] = stod(val);
                } else {
                    row[colName] = val;
                }
            }
        }
        rows.push_back(JsonValue(row));
    }

    PQclear(res);
    return JsonValue(rows);
}

bool Database::executeFile(const string& filepath) {
    ifstream file(filepath);
    if (!file.is_open()) return false;
    stringstream buffer;
    buffer << file.rdbuf();
    string sql = buffer.str();
    PGresult* res = PQexec(conn, sql.c_str());
    ExecStatusType status = PQresultStatus(res);
    PQclear(res);
    return status == PGRES_COMMAND_OK || status == PGRES_TUPLES_OK;
}
