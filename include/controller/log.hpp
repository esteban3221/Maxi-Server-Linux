#pragma once

#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/detalle_movimiento.hpp"
#include "model/log.hpp"
#include "model/usuarios.hpp"
#include "shared/global.hpp"

class LogData
{
public:
    explicit LogData(IHttpServer &server);
    ~LogData();;

private:
    HttpResponse get_log(const HttpRequest &req);
    HttpResponse corte_caja(const HttpRequest &req);
    HttpResponse get_levels(const HttpRequest &req);
};