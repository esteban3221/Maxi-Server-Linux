#include "platform/http_server_crow.hpp"
#include "global.hpp"

#include <atomic>
#include <utility>

class CrowHttpServer::WsConnection final : public IWebSocketConnection
{
public:
    explicit WsConnection(crow::websocket::connection &conn)
        : conn_(conn)
    {
    }

    void mark_closed() noexcept { open_.store(false); }

    void send_text(const std::string &msg) override
    {
        if (open_.load())
            conn_.send_text(msg);
    }

    void send_binary(const std::string &data) override
    {
        if (open_.load())
            conn_.send_binary(data);
    }

    void close(const std::string &reason) override
    {
        if (open_.exchange(false))
            conn_.close(reason);
    }

private:
    crow::websocket::connection &conn_;
    std::atomic<bool> open_{true};
};

CrowHttpServer::CrowHttpServer()
{
    CROW_CATCHALL_ROUTE(app_)([this](const crow::request &creq) -> crow::response
    {
        HttpRequest req;
        req.method = map_method(creq.method);
        req.path = creq.url;
        req.body = creq.body;
        req.remote_ip = creq.remote_ip_address;

        for (const auto &[k, v] : creq.headers)
            req.headers[k] = v;

        for (const auto &k : creq.url_params.keys())
        {
            if (const char *val = creq.url_params.get(k))
                req.query_params[k] = val;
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

        crow::response cres(res.status, res.body);
        cres.set_header("Content-Type", res.content_type);
        for (const auto &[k, v] : res.headers)
            cres.set_header(k, v);
        return cres;
    });
}

CrowHttpServer::~CrowHttpServer()
{
    stop();
}

void CrowHttpServer::route(HttpMethod method, const std::string &pattern, HttpHandler handler)
{
    router_.add(method, pattern, std::move(handler));
}

void CrowHttpServer::ws_route(const std::string &pattern, WebSocketCallbacks callbacks)
{
    auto cb = std::make_shared<WebSocketCallbacks>(std::move(callbacks));

    app_.route_dynamic(pattern)
        .websocket(&app_)
        .onopen([this, cb](crow::websocket::connection &conn)
        {
            auto wrapper = std::make_shared<WsConnection>(conn);
            {
                std::lock_guard<std::mutex> lock(ws_mtx_);
                ws_conns_[&conn] = wrapper;
            }
            if (cb->on_open)
                cb->on_open(*wrapper);
        })
        .onclose([this, cb](crow::websocket::connection &conn, const std::string &reason, uint16_t code)
        {
            std::shared_ptr<WsConnection> wrapper;
            {
                std::lock_guard<std::mutex> lock(ws_mtx_);
                auto it = ws_conns_.find(&conn);
                if (it != ws_conns_.end())
                {
                    wrapper = std::move(it->second);
                    ws_conns_.erase(it);
                }
            }
            if (wrapper)
            {
                wrapper->mark_closed();
                if (cb->on_close)
                    cb->on_close(*wrapper, reason, code);
            }
        })
        .onmessage([this, cb](crow::websocket::connection &conn, const std::string &data, bool is_binary)
        {
            std::shared_ptr<WsConnection> wrapper;
            {
                std::lock_guard<std::mutex> lock(ws_mtx_);
                auto it = ws_conns_.find(&conn);
                if (it != ws_conns_.end())
                    wrapper = it->second;
            }
            if (wrapper && cb->on_message)
                cb->on_message(*wrapper, data, is_binary);
        });
}

void CrowHttpServer::start(uint16_t port)
{
    if (running_)
        return;

    running_ = true;
    server_future_ = app_.port(port).multithreaded().run_async();
}

void CrowHttpServer::stop()
{
    if (!running_)
        return;

    running_ = false;
    app_.stop();
    if (server_future_.valid())
        server_future_.get();
}

HttpMethod CrowHttpServer::map_method(crow::HTTPMethod m)
{
    switch (m)
    {
    case crow::HTTPMethod::POST:    return HttpMethod::POST;
    case crow::HTTPMethod::PUT:     return HttpMethod::PUT;
    case crow::HTTPMethod::DELETE:  return HttpMethod::DELETE_;
    case crow::HTTPMethod::PATCH:   return HttpMethod::PATCH;
    case crow::HTTPMethod::OPTIONS: return HttpMethod::OPTIONS;
    case crow::HTTPMethod::GET:
    default:                        return HttpMethod::GET;
    }
}