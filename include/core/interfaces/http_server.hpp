#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

enum class HttpMethod
{
    GET,
    POST,
    PUT,
    DELETE_,
    PATCH,
    OPTIONS
};

struct MultipartFile
{
    std::string filename;
    std::string data;

    bool valid() const noexcept { return !filename.empty() || !data.empty(); }
};

struct HttpRequest
{
    HttpMethod method = HttpMethod::GET;
    std::string path;
    std::string body;
    std::string remote_ip;
    std::unordered_map<std::string, std::string> headers;
    std::unordered_map<std::string, std::string> query_params;
    std::unordered_map<std::string, std::string> path_params;

    std::string param(const std::string &key, const std::string &fallback = "") const
    {
        auto it = path_params.find(key);
        return (it != path_params.end()) ? it->second : fallback;
    }

    std::string query(const std::string &key, const std::string &fallback = "") const
    {
        auto it = query_params.find(key);
        return (it != query_params.end()) ? it->second : fallback;
    }

    // Búsqueda insensible a mayúsculas (Authorization / authorization)
    std::string header(const std::string &key, const std::string &fallback = "") const
    {
        auto lower = [](std::string s) {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        };
        const std::string target = lower(key);
        for (const auto &[k, v] : headers)
        {
            if (lower(k) == target)
                return v;
        }
        return fallback;
    }

    std::string form_param(const std::string &key, const std::string &fallback = "") const
    {
        auto url_decode = [](const std::string &in) {
            std::string out;
            out.reserve(in.size());
            for (size_t i = 0; i < in.size(); ++i)
            {
                if (in[i] == '+')
                    out.push_back(' ');
                else if (in[i] == '%' && i + 2 < in.size())
                {
                    int val = std::stoi(in.substr(i + 1, 2), nullptr, 16);
                    out.push_back(static_cast<char>(val));
                    i += 2;
                }
                else
                    out.push_back(in[i]);
            }
            return out;
        };

        size_t start = 0;
        while (start < body.size())
        {
            size_t amp = body.find('&', start);
            std::string pair = (amp == std::string::npos) ? body.substr(start)
                                                          : body.substr(start, amp - start);
            size_t eq = pair.find('=');
            if (eq != std::string::npos && url_decode(pair.substr(0, eq)) == key)
                return url_decode(pair.substr(eq + 1));

            if (amp == std::string::npos)
                break;
            start = amp + 1;
        }
        return fallback;
    }

    MultipartFile multipart_file(const std::string &field_name) const
    {
        const std::string ct = header("Content-Type");
        const size_t bpos = ct.find("boundary=");
        if (bpos == std::string::npos)
            return {};

        std::string boundary = ct.substr(bpos + 9);
        if (const size_t semi = boundary.find(';'); semi != std::string::npos)
            boundary.resize(semi);
        while (!boundary.empty() && (boundary.front() == ' ' || boundary.front() == '"'))
            boundary.erase(boundary.begin());
        while (!boundary.empty() && (boundary.back() == ' ' || boundary.back() == '"' || boundary.back() == '\r'))
            boundary.pop_back();

        if (boundary.empty())
            return {};

        const std::string delim = "--" + boundary;
        const std::string target_name = "name=\"" + field_name + "\"";

        size_t pos = body.find(delim);
        while (pos != std::string::npos)
        {
            pos += delim.size();
            if (pos + 2 <= body.size() && body.compare(pos, 2, "--") == 0)
                break;

            if (pos + 2 <= body.size() && body.compare(pos, 2, "\r\n") == 0)
                pos += 2;
            else if (pos < body.size() && body[pos] == '\n')
                pos += 1;

            size_t sep_len = 4;
            size_t hdr_end = body.find("\r\n\r\n", pos);
            if (hdr_end == std::string::npos)
            {
                sep_len = 2;
                hdr_end = body.find("\n\n", pos);
                if (hdr_end == std::string::npos)
                    break;
            }

            const std::string headers_block = body.substr(pos, hdr_end - pos);
            const size_t data_start = hdr_end + sep_len;
            const size_t next_delim = body.find(delim, data_start);
            if (next_delim == std::string::npos)
                break;

            if (headers_block.find(target_name) != std::string::npos)
            {
                size_t data_end = next_delim;
                if (data_end >= 2 && body[data_end - 2] == '\r' && body[data_end - 1] == '\n')
                    data_end -= 2;
                else if (data_end >= 1 && body[data_end - 1] == '\n')
                    data_end -= 1;

                std::string fname = "archivo_sin_nombre";
                const size_t fpos = headers_block.find("filename=\"");
                if (fpos != std::string::npos)
                {
                    const size_t fend = headers_block.find('"', fpos + 10);
                    if (fend != std::string::npos && fend > fpos + 10)
                        fname = headers_block.substr(fpos + 10, fend - (fpos + 10));
                }

                return {std::move(fname), body.substr(data_start, data_end - data_start)};
            }

            pos = next_delim;
        }

        return {};
    }
};

struct HttpResponse
{
    int status = 200;
    std::string body;
    std::string content_type = "application/json";
    std::unordered_map<std::string, std::string> headers;

    static HttpResponse ok(std::string json_body = "{}")
    {
        return {200, std::move(json_body), "application/json", {}};
    }

    static HttpResponse created(std::string json_body = "{}")
    {
        return {201, std::move(json_body), "application/json", {}};
    }

    static HttpResponse error(int code, const std::string &msg = "")
    {
        std::string payload = msg.empty() ? "{}" : ("{\"error\":\"" + msg + "\"}");
        return {code, std::move(payload), "application/json", {}};
    }
};

class IWebSocketConnection
{
public:
    virtual ~IWebSocketConnection() = default;

    virtual void send_text(const std::string &msg) = 0;
    virtual void send_binary(const std::string &data) = 0;
    virtual void close(const std::string &reason = "") = 0;
};

struct WebSocketCallbacks
{
    std::function<void(IWebSocketConnection &)> on_open;
    std::function<void(IWebSocketConnection &, const std::string &reason, uint16_t code)> on_close;
    std::function<void(IWebSocketConnection &, const std::string &data, bool is_binary)> on_message;
};

using HttpHandler = std::function<HttpResponse(const HttpRequest &)>;

class IHttpServer
{
public:
    virtual ~IHttpServer() = default;

    virtual void route(HttpMethod method, const std::string &pattern, HttpHandler handler) = 0;
    virtual void ws_route(const std::string &pattern, WebSocketCallbacks callbacks) = 0;
    virtual void start(uint16_t port) = 0;
    virtual void stop() = 0;
};