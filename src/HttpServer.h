// HttpServer.h - a very small local web server used by the graphical interface.
//
// The browser page sends requests such as  POST /api/students  to this server.
// Every request is passed to ONE handler function (the router in WebApi.cpp),
// which runs the real C++ classes and answers with JSON.
//
// The networking itself is done by cpp-httplib (httplib.h, MIT licence), which is
// only included in HttpServer.cpp so the rest of the program stays simple.
#pragma once

#include <functional>
#include <string>

struct HttpRequest {
    std::string method;   // GET, POST, PUT, DELETE
    std::string path;     // e.g. /api/students/S101
    std::string body;     // JSON text sent by the page (may be empty)
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "application/json";
    std::string body;
};

class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    HttpServer();
    ~HttpServer();

    // Tries ports firstPort, firstPort+1, ... and returns the port used, or -1.
    int bind(int firstPort, int attempts = 10);

    // Blocks until stop() is called. 'handler' is called for every request
    // (one request at a time, so the data never changes under our feet).
    void run(Handler handler);

    // Can be called from inside a request (e.g. the "Stop server" button).
    void stopSoon();

private:
    struct Impl;          // hides httplib from the other files
    Impl* impl_;
};
