#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <map>
#include <libpq-fe.h>
#include "json.h"

class Database {
private:
    PGconn* conn;
    std::map<std::string, std::string> queries;

    void loadQueries(const std::string& filepath);

public:
    Database();
    ~Database();

    bool connect(const std::string& host, const std::string& port, const std::string& dbname,
                 const std::string& user, const std::string& password, const std::string& queriesPath);
    void disconnect();
    bool isConnected();
    std::string getQuery(const std::string& name);
    JsonValue execute(const std::string& queryName, const std::vector<std::string>& params = {});
    bool executeFile(const std::string& filepath);
};

#endif
