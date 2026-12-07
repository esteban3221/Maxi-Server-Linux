#pragma once

#include "core/interfaces/http_router.hpp"
#include "core/interfaces/http_server.hpp"

#include <crow.h>
#include <future>
#include <memory>
#include <mutex>
#include <unordered_map>

class CrowHttpServer : public IHttpServer
{
public:
    CrowHttpServer();
    ~CrowHttpServer() override;

    void route(HttpMethod method, const std::string &pattern, HttpHandler handler) override;
    void ws_route(const std::string &pattern, WebSocketCallbacks callbacks) override;
    void start(uint16_t port) override;
    void stop() override;

private:
    class WsConnection;
    static HttpMethod map_method(crow::HTTPMethod m);

    crow::SimpleApp app_;
    HttpRouter router_;
    std::future<void> server_future_;
    bool running_ = false;

    std::mutex ws_mtx_;
    std::unordered_map<crow::websocket::connection *, std::shared_ptr<WsConnection>> ws_conns_;
};