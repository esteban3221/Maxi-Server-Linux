#pragma once

#include "core/interfaces/http_server.hpp"

#include <sstream>
#include <utility>
#include <vector>

class HttpRouter
{
public:
    void add(HttpMethod method, const std::string &pattern, HttpHandler handler)
    {
        Entry e;
        e.method = method;
        e.segments = split_path(pattern);
        e.handler = std::move(handler);
        routes_.push_back(std::move(e));
    }

    HttpResponse dispatch(HttpRequest &req) const
    {
        const auto incoming = split_path(req.path);
        bool path_matched = false;

        for (const auto &r : routes_)
        {
            if (r.segments.size() != incoming.size())
                continue;

            std::unordered_map<std::string, std::string> params;
            bool match = true;

            for (size_t i = 0; i < r.segments.size(); ++i)
            {
                if (!r.segments[i].empty() && r.segments[i][0] == ':')
                {
                    params[r.segments[i].substr(1)] = incoming[i];
                }
                else if (r.segments[i] != incoming[i])
                {
                    match = false;
                    break;
                }
            }

            if (!match)
                continue;

            path_matched = true;
            if (r.method == req.method)
            {
                req.path_params = std::move(params);
                return r.handler(req);
            }
        }

        return path_matched ? HttpResponse::error(405, "Method Not Allowed")
                            : HttpResponse::error(404, "Not Found");
    }

private:
    struct Entry
    {
        HttpMethod method;
        std::vector<std::string> segments;
        HttpHandler handler;
    };

    static std::vector<std::string> split_path(const std::string &path)
    {
        std::vector<std::string> out;
        std::istringstream ss(path);
        std::string seg;
        while (std::getline(ss, seg, '/'))
        {
            if (!seg.empty())
                out.push_back(seg);
        }
        return out;
    }

    std::vector<Entry> routes_;
};