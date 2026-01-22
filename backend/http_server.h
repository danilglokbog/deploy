#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <string>
#include <map>
#include <vector>
#include <functional>
#include <atomic>
#include "json.h"

struct HttpRequest {
    std::string method;
    std::string path;
    std::string queryString;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> params;
    std::map<std::string, std::string> queryParams;
    std::string body;
    std::string clientIp;

    std::string getHeader(const std::string& name) const;
    JsonValue json() const;
};

struct HttpResponse {
    int statusCode;
    std::map<std::string, std::string> headers;
    std::string body;

    HttpResponse();
    void setJson(const JsonValue& json);
    void setHtml(const std::string& html);
    void setFile(const std::string& content, const std::string& contentType);
    std::string toString() const;
};

using RouteCallback = std::function<HttpResponse(const HttpRequest&)>;

struct Route {
    std::string method;
    std::string pattern;
    RouteCallback callback;
};

class HttpServer {
private:
    int serverFd;
    int port;
    std::atomic<bool> running;
    std::vector<Route> routes;
    std::string staticDir;

    HttpRequest parseRequest(const std::string& raw, const std::string& clientIp);
    std::string getContentType(const std::string& path);
    bool serveStatic(const std::string& path, HttpResponse& res);
    void handleClient(int clientFd, const std::string& clientIp);

public:
    HttpServer();
    void setStaticDir(const std::string& dir);
    void route(const std::string& method, const std::string& pattern, RouteCallback callback);
    void start(int p);
    void stop();
};

#endif
