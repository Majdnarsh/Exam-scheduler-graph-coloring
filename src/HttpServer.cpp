// HttpServer.cpp - wraps cpp-httplib.
#define _CRT_SECURE_NO_WARNINGS
#include "HttpServer.h"

#include <chrono>
#include <mutex>
#include <thread>

#include "httplib.h"

struct HttpServer::Impl {
    httplib::Server server;
    std::mutex lock;        // one request at a time
};

HttpServer::HttpServer() : impl_(new Impl) {}
HttpServer::~HttpServer() { delete impl_; }

int HttpServer::bind(int firstPort, int attempts) {
    for (int p = firstPort; p < firstPort + attempts; ++p)
        if (impl_->server.bind_to_port("127.0.0.1", p)) return p;   // localhost only
    return -1;
}

void HttpServer::run(Handler handler) {
    auto forward = [this, handler](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(impl_->lock);
        HttpRequest r{req.method, req.path, req.body};
        HttpResponse out;
        try {
            out = handler(r);
        } catch (const std::exception& e) {
            out.status = 500;
            out.body = std::string("{\"ok\":false,\"error\":\"Server error: ") + e.what() + "\"}";
        }
        res.status = out.status;
        res.set_header("Cache-Control", "no-store");
        res.set_content(out.body, out.contentType);
    };
    impl_->server.Get(R"(/.*)", forward);
    impl_->server.Post(R"(/.*)", forward);
    impl_->server.Put(R"(/.*)", forward);
    impl_->server.Delete(R"(/.*)", forward);
    impl_->server.listen_after_bind();
}

void HttpServer::stopSoon() {
    // Stop from another thread so the current response can still be sent.
    Impl* impl = impl_;
    std::thread([impl] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        impl->server.stop();
    }).detach();
}
