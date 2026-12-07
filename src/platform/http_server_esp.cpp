#include "platform/http_server_esp.hpp"
#include "shared/global.hpp"

#include <esp_log.h>
#include <freertos/task.h>
#include <lwip/inet.h>
#include <lwip/sockets.h>

#include <cstring>
#include <exception>
#include <unistd.h>
#include <utility>

namespace
{
constexpr const char *kTag = "EspHttpServer";

struct WsSendJob
{
    httpd_handle_t hd = nullptr;
    int fd = -1;
    httpd_ws_type_t type = HTTPD_WS_TYPE_TEXT;
    std::string payload;
};

void ws_async_send_cb(void *arg)
{
    std::unique_ptr<WsSendJob> job(static_cast<WsSendJob *>(arg));
    if (!job || !job->hd || job->fd < 0)
        return;

    httpd_ws_frame_t frame{};
    frame.type = job->type;
    frame.payload = job->payload.empty()
                        ? nullptr
                        : reinterpret_cast<uint8_t *>(job->payload.data());
    frame.len = job->payload.size();

    esp_err_t err = httpd_ws_send_frame_async(job->hd, job->fd, &frame);
    if (err != ESP_OK)
        ESP_LOGW(kTag, "WS send fallo en fd=%d: %s", job->fd, esp_err_to_name(err));
}

std::string url_decode(const std::string &in)
{
    std::string out;
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (in[i] == '+')
        {
            out.push_back(' ');
        }
        else if (in[i] == '%' && i + 2 < in.size())
        {
            char hex[3] = {in[i + 1], in[i + 2], '\0'};
            out.push_back(static_cast<char>(std::strtol(hex, nullptr, 16)));
            i += 2;
        }
        else
        {
            out.push_back(in[i]);
        }
    }
    return out;
}
} // namespace

// ===================== Wrapper WebSocket thread-safe =====================
class EspHttpServer::WsConnection final : public IWebSocketConnection
{
public:
    WsConnection(httpd_handle_t hd, int fd)
        : hd_(hd), fd_(fd)
    {
    }

    void mark_closed() noexcept { open_.store(false); }

    void send_text(const std::string &msg) override
    {
        enqueue_frame(HTTPD_WS_TYPE_TEXT, msg);
    }

    void send_binary(const std::string &data) override
    {
        enqueue_frame(HTTPD_WS_TYPE_BINARY, data);
    }

    void close(const std::string &reason) override
    {
        if (!open_.exchange(false))
            return;
        enqueue_frame(HTTPD_WS_TYPE_CLOSE, reason);
    }

private:
    void enqueue_frame(httpd_ws_type_t type, const std::string &data)
    {
        if (!open_.load() && type != HTTPD_WS_TYPE_CLOSE)
            return;

        auto *job = new WsSendJob{hd_, fd_, type, data};
        if (httpd_queue_work(hd_, &ws_async_send_cb, job) != ESP_OK)
        {
            delete job;
            ESP_LOGW(kTag, "No se pudo encolar frame WS para fd=%d", fd_);
        }
    }

    httpd_handle_t hd_;
    int fd_;
    std::atomic<bool> open_{true};
};

// ===================== Ciclo de vida =====================
EspHttpServer::~EspHttpServer()
{
    stop();
}

void EspHttpServer::route(HttpMethod method, const std::string &pattern, HttpHandler handler)
{
    router_.add(method, pattern, std::move(handler));
}

void EspHttpServer::ws_route(const std::string &pattern, WebSocketCallbacks callbacks)
{
    auto entry = std::make_unique<WsRouteEntry>();
    entry->server = this;
    entry->pattern = pattern;
    entry->callbacks = std::move(callbacks);
    ws_routes_.push_back(std::move(entry));
}

void EspHttpServer::start(uint16_t port)
{
    if (running_.exchange(true))
        return;

    job_queue_ = xQueueCreate(16, sizeof(httpd_req_t *));
    for (int i = 0; i < kWorkerCount; ++i)
    {
        char name[20];
        std::snprintf(name, sizeof(name), "http_wrk_%d", i);
        if (xTaskCreate(&EspHttpServer::worker_task, name, kWorkerStackBytes, this, 5, nullptr) == pdPASS)
            active_workers_.fetch_add(1);
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = port;
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.max_uri_handlers = 16;
    config.max_open_sockets = 10; // Requiere CONFIG_LWIP_MAX_SOCKETS >= 16
    config.lru_purge_enable = true;
    config.stack_size = 8192;
    config.close_fn = &EspHttpServer::on_session_close;
    config.global_user_ctx = this;
    config.global_user_ctx_free_fn = [](void *) {}; // Evita free(this) al hacer httpd_stop()

    esp_err_t err = httpd_start(&server_, &config);
    if (err != ESP_OK)
    {
        ESP_LOGE(kTag, "Error iniciando httpd en puerto %u: %s", port, esp_err_to_name(err));
        stop();
        return;
    }

    // 1) Registrar rutas WebSocket PRIMERO (tienen prioridad sobre el wildcard /*)
    for (auto &ws : ws_routes_)
    {
        httpd_uri_t uri{};
        uri.uri = ws->pattern.c_str();
        uri.method = HTTP_GET;
        uri.handler = &EspHttpServer::ws_trampoline;
        uri.user_ctx = ws.get();
        uri.is_websocket = true;
        uri.handle_ws_control_frames = true;

        err = httpd_register_uri_handler(server_, &uri);
        if (err != ESP_OK)
            ESP_LOGE(kTag, "Error registrando WS %s: %s", ws->pattern.c_str(), esp_err_to_name(err));
    }

    // 2) Registrar wildcard /* para todos los métodos REST
    static constexpr httpd_method_t kMethods[] = {
        HTTP_GET, HTTP_POST, HTTP_PUT, HTTP_DELETE, HTTP_PATCH, HTTP_OPTIONS
    };

    for (httpd_method_t m : kMethods)
    {
        httpd_uri_t uri{};
        uri.uri = "/*";
        uri.method = m;
        uri.handler = &EspHttpServer::http_trampoline;
        uri.user_ctx = this;
        uri.is_websocket = false;

        err = httpd_register_uri_handler(server_, &uri);
        if (err != ESP_OK)
            ESP_LOGE(kTag, "Error registrando wildcard metodo %d: %s", static_cast<int>(m), esp_err_to_name(err));
    }

    ESP_LOGI(kTag, "Servidor HTTP/WS ESP-IDF escuchando en puerto %u", port);
}

void EspHttpServer::stop()
{
    if (!running_.exchange(false))
        return;

    if (server_)
    {
        httpd_stop(server_);
        server_ = nullptr;
    }

    if (job_queue_)
    {
        const int workers = active_workers_.load();
        httpd_req_t *sentinel = nullptr;
        for (int i = 0; i < workers; ++i)
            xQueueSend(job_queue_, &sentinel, pdMS_TO_TICKS(500));

        // Espera breve a que terminen los workers
        for (int tries = 0; tries < 50 && active_workers_.load() > 0; ++tries)
            vTaskDelay(pdMS_TO_TICKS(20));

        vQueueDelete(job_queue_);
        job_queue_ = nullptr;
    }

    std::lock_guard<std::mutex> lock(ws_mtx_);
    for (auto &[fd, sess] : ws_sessions_)
    {
        if (sess.conn)
            sess.conn->mark_closed();
    }
    ws_sessions_.clear();
}

// ===================== Despacho HTTP Asíncrono =====================
esp_err_t EspHttpServer::http_trampoline(httpd_req_t *req)
{
    auto *self = static_cast<EspHttpServer *>(req->user_ctx);
    if (!self || !self->job_queue_)
        return ESP_FAIL;

    httpd_req_t *async_req = nullptr;
    esp_err_t err = httpd_req_async_handler_begin(req, &async_req);
    if (err != ESP_OK)
    {
        ESP_LOGE(kTag, "httpd_req_async_handler_begin fallo: %s", esp_err_to_name(err));
        return err;
    }

    if (xQueueSend(self->job_queue_, &async_req, pdMS_TO_TICKS(2000)) != pdTRUE)
    {
        httpd_resp_set_status(async_req, "503 Service Unavailable");
        httpd_resp_set_type(async_req, "application/json");
        httpd_resp_sendstr(async_req, R"({"error":"Servidor ocupado"})");
        httpd_req_async_handler_complete(async_req);
    }

    return ESP_OK;
}

void EspHttpServer::worker_task(void *arg)
{
    auto *self = static_cast<EspHttpServer *>(arg);
    httpd_req_t *async_req = nullptr;

    while (xQueueReceive(self->job_queue_, &async_req, portMAX_DELAY) == pdTRUE)
    {
        if (!async_req)
            break;

        self->handle_async_http(async_req);
        httpd_req_async_handler_complete(async_req);
    }

    self->active_workers_.fetch_sub(1);
    vTaskDelete(nullptr);
}

void EspHttpServer::handle_async_http(httpd_req_t *raw_req)
{
    HttpRequest req;
    req.method = map_method(static_cast<httpd_method_t>(raw_req->method));
    req.remote_ip = extract_remote_ip(raw_req);
    parse_uri(raw_req->uri, req);
    copy_known_headers(raw_req, req);

    // Lectura del body
    if (raw_req->content_len > 0)
    {
        if (raw_req->content_len > kMaxBodyBytes)
        {
            httpd_resp_set_status(raw_req, "413 Payload Too Large");
            httpd_resp_set_type(raw_req, "application/json");
            httpd_resp_sendstr(raw_req, R"({"error":"Payload demasiado grande"})");
            return;
        }

        req.body.resize(raw_req->content_len);
        size_t total_read = 0;
        while (total_read < raw_req->content_len)
        {
            int ret = httpd_req_recv(raw_req, req.body.data() + total_read, raw_req->content_len - total_read);
            if (ret > 0)
            {
                total_read += static_cast<size_t>(ret);
            }
            else if (ret == HTTPD_SOCK_ERR_TIMEOUT)
            {
                continue;
            }
            else
            {
                ESP_LOGW(kTag, "Error leyendo body HTTP (%d)", ret);
                httpd_resp_send_err(raw_req, HTTPD_400_BAD_REQUEST, "Body incompleto");
                return;
            }
        }
    }

    HttpResponse res;
    try
    {
        res = router_.dispatch(req);
    }
    catch (const BadRequestError &e)
    {
        res = HttpResponse::error(400, e.what());
    }
    catch (const UnauthorizedError &e)
    {
        res = HttpResponse::error(401, e.what());
    }
    catch (const std::exception &e)
    {
        res = HttpResponse::error(500, e.what());
    }

    httpd_resp_set_status(raw_req, status_text(res.status));
    httpd_resp_set_type(raw_req, res.content_type.c_str());

    for (const auto &[k, v] : res.headers)
        httpd_resp_set_hdr(raw_req, k.c_str(), v.c_str());

    httpd_resp_send(raw_req, res.body.data(), static_cast<ssize_t>(res.body.size()));
}

// ===================== Manejo de WebSockets =====================
esp_err_t EspHttpServer::ws_trampoline(httpd_req_t *req)
{
    auto *entry = static_cast<WsRouteEntry *>(req->user_ctx);
    if (!entry || !entry->server)
        return ESP_FAIL;

    EspHttpServer *self = entry->server;
    const int fd = httpd_req_to_sockfd(req);

    // Handshake inicial (HTTP GET Upgrade)
    if (req->method == HTTP_GET)
    {
        auto conn = std::make_shared<WsConnection>(req->handle, fd);
        {
            std::lock_guard<std::mutex> lock(self->ws_mtx_);
            self->ws_sessions_[fd] = {conn, entry};
        }
        if (entry->callbacks.on_open)
            entry->callbacks.on_open(*conn);
        return ESP_OK;
    }

    // Frame entrante: primero consultamos longitud y tipo
    httpd_ws_frame_t ws_pkt{};
    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK)
        return ret;

    std::string payload;
    if (ws_pkt.len > 0)
    {
        payload.resize(ws_pkt.len);
        ws_pkt.payload = reinterpret_cast<uint8_t *>(payload.data());
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret != ESP_OK)
            return ret;
    }

    std::shared_ptr<WsConnection> conn;
    {
        std::lock_guard<std::mutex> lock(self->ws_mtx_);
        auto it = self->ws_sessions_.find(fd);
        if (it != self->ws_sessions_.end())
            conn = it->second.conn;
    }

    if (ws_pkt.type == HTTPD_WS_TYPE_PING)
    {
        ws_pkt.type = HTTPD_WS_TYPE_PONG;
        return httpd_ws_send_frame(req, &ws_pkt);
    }

    if (ws_pkt.type == HTTPD_WS_TYPE_CLOSE)
    {
        uint16_t code = 1000;
        std::string reason;
        if (payload.size() >= 2)
        {
            code = static_cast<uint16_t>(
                (static_cast<uint8_t>(payload[0]) << 8) | static_cast<uint8_t>(payload[1]));
            reason = payload.substr(2);
        }

        {
            std::lock_guard<std::mutex> lock(self->ws_mtx_);
            self->ws_sessions_.erase(fd);
        }

        if (conn)
        {
            conn->mark_closed();
            if (entry->callbacks.on_close)
                entry->callbacks.on_close(*conn, reason, code);
        }

        httpd_ws_frame_t close_reply{};
        close_reply.type = HTTPD_WS_TYPE_CLOSE;
        httpd_ws_send_frame(req, &close_reply);
        return ESP_OK;
    }

    if (conn && entry->callbacks.on_message &&
        (ws_pkt.type == HTTPD_WS_TYPE_TEXT || ws_pkt.type == HTTPD_WS_TYPE_BINARY))
    {
        entry->callbacks.on_message(*conn, payload, ws_pkt.type == HTTPD_WS_TYPE_BINARY);
    }

    return ESP_OK;
}

void EspHttpServer::on_session_close(httpd_handle_t hd, int sockfd)
{
    auto *self = static_cast<EspHttpServer *>(httpd_get_global_user_ctx(hd));
    if (self)
    {
        WsSession sess;
        bool found = false;
        {
            std::lock_guard<std::mutex> lock(self->ws_mtx_);
            auto it = self->ws_sessions_.find(sockfd);
            if (it != self->ws_sessions_.end())
            {
                sess = std::move(it->second);
                self->ws_sessions_.erase(it);
                found = true;
            }
        }

        if (found && sess.conn)
        {
            sess.conn->mark_closed();
            if (sess.route && sess.route->callbacks.on_close)
                sess.route->callbacks.on_close(*sess.conn, "Socket closed", 1006);
        }
    }

    // Requerido por esp_http_server cuando se define close_fn personalizado
    ::close(sockfd);
}

// ===================== Helpers =====================
HttpMethod EspHttpServer::map_method(httpd_method_t m)
{
    switch (m)
    {
    case HTTP_POST:    return HttpMethod::POST;
    case HTTP_PUT:     return HttpMethod::PUT;
    case HTTP_DELETE:  return HttpMethod::DELETE_;
    case HTTP_PATCH:   return HttpMethod::PATCH;
    case HTTP_OPTIONS: return HttpMethod::OPTIONS;
    case HTTP_GET:
    default:           return HttpMethod::GET;
    }
}

const char *EspHttpServer::status_text(int code)
{
    switch (code)
    {
    case 200: return "200 OK";
    case 201: return "201 Created";
    case 204: return "204 No Content";
    case 400: return "400 Bad Request";
    case 401: return "401 Unauthorized";
    case 403: return "403 Forbidden";
    case 404: return "404 Not Found";
    case 405: return "405 Method Not Allowed";
    case 406: return "406 Not Acceptable";
    case 409: return "409 Conflict";
    case 413: return "413 Payload Too Large";
    case 501: return "501 Not Implemented";
    case 503: return "503 Service Unavailable";
    case 500:
    default:  return "500 Internal Server Error";
    }
}

std::string EspHttpServer::extract_remote_ip(httpd_req_t *req)
{
    int sockfd = httpd_req_to_sockfd(req);
    struct sockaddr_storage addr{};
    socklen_t addr_len = sizeof(addr);
    if (getpeername(sockfd, reinterpret_cast<struct sockaddr *>(&addr), &addr_len) != 0)
        return "";

    char ip_str[INET6_ADDRSTRLEN] = {};
    if (addr.ss_family == AF_INET)
    {
        auto *s = reinterpret_cast<struct sockaddr_in *>(&addr);
        inet_ntop(AF_INET, &s->sin_addr, ip_str, sizeof(ip_str));
    }
    else if (addr.ss_family == AF_INET6)
    {
        auto *s = reinterpret_cast<struct sockaddr_in6 *>(&addr);
        if (IN6_IS_ADDR_V4MAPPED(&s->sin6_addr))
        {
            struct in_addr v4{};
            std::memcpy(&v4, &s->sin6_addr.s6_addr[12], sizeof(v4));
            inet_ntop(AF_INET, &v4, ip_str, sizeof(ip_str));
        }
        else
        {
            inet_ntop(AF_INET6, &s->sin6_addr, ip_str, sizeof(ip_str));
        }
    }
    return std::string(ip_str);
}

void EspHttpServer::parse_uri(const char *uri, HttpRequest &out)
{
    if (!uri)
        return;

    std::string full(uri);
    const size_t qpos = full.find('?');
    if (qpos == std::string::npos)
    {
        out.path = std::move(full);
        return;
    }

    out.path = full.substr(0, qpos);
    const std::string query = full.substr(qpos + 1);

    size_t start = 0;
    while (start < query.size())
    {
        size_t amp = query.find('&', start);
        std::string pair = (amp == std::string::npos) ? query.substr(start)
                                                      : query.substr(start, amp - start);
        size_t eq = pair.find('=');
        if (eq != std::string::npos)
            out.query_params[url_decode(pair.substr(0, eq))] = url_decode(pair.substr(eq + 1));

        if (amp == std::string::npos)
            break;
        start = amp + 1;
    }
}

void EspHttpServer::copy_known_headers(httpd_req_t *raw_req, HttpRequest &out)
{
    static constexpr const char *kHeaders[] = {
        "Authorization", "Content-Type", "Accept", "User-Agent", "X-Idempotency-Key"
    };

    for (const char *name : kHeaders)
    {
        const size_t len = httpd_req_get_hdr_value_len(raw_req, name);
        if (len == 0)
            continue;

        std::string val(len + 1, '\0');
        if (httpd_req_get_hdr_value_str(raw_req, name, val.data(), val.size()) == ESP_OK)
        {
            val.resize(len);
            out.headers[name] = std::move(val);
        }
    }
}