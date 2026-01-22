#include "http_server.h"
#include "utils.h"
#include <thread>
#include <mutex>
#include <fstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <sstream>
using namespace std;
static mutex routesMutex;

string HttpRequest::getHeader(const string& name) const {
    auto it = headers.find(toLower(name));
    return it != headers.end() ? it->second : "";
}

JsonValue HttpRequest::json() const {
    return JsonParser::parse(body);
}

HttpResponse::HttpResponse() : statusCode(200) {
    headers["Content-Type"] = "text/html; charset=utf-8";
    headers["Access-Control-Allow-Origin"] = "*";
    headers["Access-Control-Allow-Methods"] = "GET, POST, PUT, DELETE, OPTIONS";
    headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";
}

void HttpResponse::setJson(const JsonValue& json) {
    headers["Content-Type"] = "application/json; charset=utf-8";
    body = json.serialize();
}

void HttpResponse::setHtml(const string& html) {
    headers["Content-Type"] = "text/html; charset=utf-8";
    body = html;
}

void HttpResponse::setFile(const string& content, const string& contentType) {
    headers["Content-Type"] = contentType;
    body = content;
}

string HttpResponse::toString() const {
    string statusText;
    switch (statusCode) {
        case 200: statusText = "OK"; break;
        case 201: statusText = "Created"; break;
        case 204: statusText = "No Content"; break;
        case 400: statusText = "Bad Request"; break;
        case 401: statusText = "Unauthorized"; break;
        case 403: statusText = "Forbidden"; break;
        case 404: statusText = "Not Found"; break;
        case 500: statusText = "Internal Server Error"; break;
        default: statusText = "Unknown";
    }
    ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    for (const auto& h : headers)
        oss << h.first << ": " << h.second << "\r\n";
    oss << "Content-Length: " << body.size() << "\r\n";
    oss << "\r\n" << body;
    return oss.str();
}

HttpServer::HttpServer() : serverFd(-1), port(8080), running(false) {}

void HttpServer::setStaticDir(const string& dir) { staticDir = dir; }

void HttpServer::route(const string& method, const string& pattern, RouteCallback callback) {
    Route r;
    r.method = method;
    r.pattern = pattern;
    r.callback = callback;
    lock_guard<mutex> lock(routesMutex);
    routes.push_back(r);
}

HttpRequest HttpServer::parseRequest(const string& raw, const string& clientIp) {
    HttpRequest req;
    req.clientIp = clientIp;
    istringstream stream(raw);
    string line;
    if (getline(stream, line)) {
        line = trim(line);
        istringstream lineStream(line);
        lineStream >> req.method >> req.path;
    }
    // Parse query string using stringstream
    istringstream pathStream(req.path);
    string pathPart;
    if (getline(pathStream, pathPart, '?')) {
        string queryPart;
        if (getline(pathStream, queryPart)) {
            req.queryString = queryPart;
            req.path = pathPart;
            req.queryParams = parseQueryString(req.queryString);
        }
    }
    while (getline(stream, line) && line != "\r" && !line.empty()) {
        line = trim(line);
        if (line.empty()) break;
        istringstream headerStream(line);
        string name, value;
        if (getline(headerStream, name, ':')) {
            getline(headerStream, value);
            req.headers[toLower(trim(name))] = trim(value);
        }
    }
    // Find body start
    istringstream bodyFinder(raw);
    string beforeBody;
    bool foundBody = false;
    while (getline(bodyFinder, line)) {
        if (line == "\r" || line.empty()) {
            foundBody = true;
            break;
        }
        beforeBody += line + "\n";
    }
    if (foundBody) {
        string bodyContent;
        getline(bodyFinder, bodyContent, '\0');
        req.body = bodyContent;
    }
    return req;
}

string HttpServer::getContentType(const string& path) {
    if (endsWith(path, ".html")) return "text/html; charset=utf-8";
    if (endsWith(path, ".css")) return "text/css; charset=utf-8";
    if (endsWith(path, ".js")) return "application/javascript; charset=utf-8";
    if (endsWith(path, ".json")) return "application/json; charset=utf-8";
    if (endsWith(path, ".png")) return "image/png";
    if (endsWith(path, ".jpg") || endsWith(path, ".jpeg")) return "image/jpeg";
    if (endsWith(path, ".svg")) return "image/svg+xml";
    if (endsWith(path, ".ico")) return "image/x-icon";
    return "application/octet-stream";
}

bool HttpServer::serveStatic(const string& path, HttpResponse& res) {
    if (staticDir.empty()) return false;
    string filePath = staticDir + path;
    if (path == "/") filePath = staticDir + "/index.html";
    // Check for path traversal using stringstream
    istringstream pathCheck(filePath);
    string segment;
    while (getline(pathCheck, segment, '/')) {
        if (segment == "..") return false;
    }
    ifstream file(filePath, ios::binary);
    if (!file.is_open()) return false;
    ostringstream content;
    content << file.rdbuf();
    res.setFile(content.str(), getContentType(filePath));
    return true;
}

void HttpServer::handleClient(int clientFd, const string& clientIp) {
    char buffer[65536];
    string requestData;
    ssize_t bytes;
    while ((bytes = recv(clientFd, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        requestData += buffer;

        istringstream headerCheck(requestData);
        string line;
        bool headersComplete = false;
        while (getline(headerCheck, line)) {
            if (line == "\r" || line.empty()) {
                headersComplete = true;
                break;
            }
        }
        if (headersComplete) {

            istringstream headerSearch(requestData);
            int contentLen = 0;
            while (getline(headerSearch, line)) {
                if (line == "\r" || line.empty()) break;
                istringstream headerLine(line);
                string headerName;
                if (getline(headerLine, headerName, ':')) {
                    if (toLower(trim(headerName)) == "content-length") {
                        string lenValue;
                        getline(headerLine, lenValue);
                        contentLen = stoi(trim(lenValue));
                    }
                }
            }
            if (contentLen > 0) {

                size_t bodyStart = 0;
                for (size_t i = 0; i + 3 < requestData.size(); ++i) {
                    if (requestData[i] == '\r' && requestData[i+1] == '\n' && 
                        requestData[i+2] == '\r' && requestData[i+3] == '\n') {
                        bodyStart = i + 4;
                        break;
                    }
                }
                if (requestData.size() - bodyStart >= static_cast<size_t>(contentLen)) break;
            } else {
                break;
            }
        }
    }
    if (requestData.empty()) { close(clientFd); return; }
    HttpRequest req = parseRequest(requestData, clientIp);
    HttpResponse res;
    
    if (req.method == "OPTIONS") {
        res.statusCode = 204;
        string response = res.toString();
        send(clientFd, response.c_str(), response.size(), 0);
        close(clientFd);
        return;
    }
    
    bool handled = false;
    {
        lock_guard<mutex> lock(routesMutex);
        for (const auto& r : routes) {
            if (r.method == req.method && r.pattern == req.path) {
                try {
                    res = r.callback(req);
                } catch (const exception& e) {
                    res.statusCode = 500;
                    JsonObject err; err["error"] = string(e.what());
                    res.setJson(JsonValue(err));
                }
                handled = true;
                break;
            }
        }
    }
    
    if (!handled && req.method == "GET") {
        handled = serveStatic(req.path, res);
    }
    
    if (!handled) {
        res.statusCode = 404;
        JsonObject err; err["error"] = "Not Found";
        res.setJson(JsonValue(err));
    }
    
    string response = res.toString();
    send(clientFd, response.c_str(), response.size(), 0);
    close(clientFd);
}

void HttpServer::start(int p) {
    port = p;
    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) return;
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(serverFd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        close(serverFd);
        return;
    }
    if (listen(serverFd, 128) < 0) {
        close(serverFd);
        return;
    }
    running = true;
    while (running) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientFd = accept(serverFd, (sockaddr*)&clientAddr, &clientLen);
        if (clientFd < 0) continue;
        string clientIp = inet_ntoa(clientAddr.sin_addr);
        thread(&HttpServer::handleClient, this, clientFd, clientIp).detach();
    }
}

void HttpServer::stop() {
    running = false;
    if (serverFd >= 0) { close(serverFd); serverFd = -1; }
}
