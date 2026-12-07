#pragma once

#include "core/interfaces/http_router.hpp"
#include "core/interfaces/http_server.hpp"

#include <esp_http_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class EspHttpServer final : public IHttpServer
{
public:
    EspHttpServer() = default;
    ~EspHttpServer() override;

    void route(HttpMethod method, const std::string &pattern, HttpHandler handler) override;
    void ws_route(const std::string &pattern, WebSocketCallbacks callbacks) override;
    void start(uint16_t port) override;
    void stop() override;

private:
    class WsConnection;

    struct WsRouteEntry
    {
        EspHttpServer *server = nullptr;
        std::string pattern;
        WebSocketCallbacks callbacks;
    };

    struct WsSession
    {
        std::shared_ptr<WsConnection> conn;
        WsRouteEntry *route = nullptr;
    };

    static esp_err_t http_trampoline(httpd_req_t *req);
    static esp_err_t ws_trampoline(httpd_req_t *req);
    static void on_session_close(httpd_handle_t hd, int sockfd);
    static void worker_task(void *arg);

    void handle_async_http(httpd_req_t *raw_req);
    static HttpMethod map_method(httpd_method_t m);
    static const char *status_text(int code);
    static std::string extract_remote_ip(httpd_req_t *req);
    static void parse_uri(const char *uri, HttpRequest &out);
    static void copy_known_headers(httpd_req_t *raw_req, HttpRequest &out);

    static constexpr int kWorkerCount = 4;
    static constexpr uint32_t kWorkerStackBytes = 12288;
    static constexpr size_t kMaxBodyBytes = 4 * 1024 * 1024; // 4 MB (imágenes / multipart en PSRAM)

    httpd_handle_t server_ = nullptr;
    HttpRouter router_;
    std::vector<std::unique_ptr<WsRouteEntry>> ws_routes_;

    QueueHandle_t job_queue_ = nullptr;
    std::atomic<int> active_workers_{0};
    std::atomic<bool> running_{false};

    std::mutex ws_mtx_;
    std::unordered_map<int, WsSession> ws_sessions_;
};