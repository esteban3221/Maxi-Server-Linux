#pragma once

#include "core/interfaces/http_server.hpp"
#include "model/terminales.hpp"
#include "shared/global.hpp"

#include <string>

class Terminal
{
public:
    explicit Terminal(IHttpServer &server);
    ~Terminal() = default;

private:
    HttpResponse get_all(const HttpRequest &req);
    HttpResponse get_by_id(const std::string &id);
    HttpResponse nueva(const HttpRequest &req);
    HttpResponse editar(const HttpRequest &req);
    HttpResponse eliminar(const HttpRequest &req);
    HttpResponse predeterminar(const HttpRequest &req);
};