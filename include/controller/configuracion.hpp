#pragma once

#include "controller/config/impresora.hpp"
#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/configuracion.hpp"
#include "model/log.hpp"
#include "shared/global.hpp"
#include "view/carrousel.hpp"

#include <string>

class CConfiguracion
{
public:
    explicit CConfiguracion(IHttpServer &server);
    ~CConfiguracion() = default;

private:
    HttpResponse actualiza_impresion(const HttpRequest &req);
    HttpResponse actualiza_informacion_empresa(const HttpRequest &req);
    HttpResponse actualiza_pos(const HttpRequest &req);
    HttpResponse actualiza_operaciones(const HttpRequest &req);

    HttpResponse get_informacion_empresa(const HttpRequest &req);
    HttpResponse get_informacion_impresora(const HttpRequest &req);
    HttpResponse get_informacion_operaciones(const HttpRequest &req);
    HttpResponse get_informacion_sistema(const HttpRequest &req);
    HttpResponse get_volcado_servicio(const HttpRequest &req);

    HttpResponse test_impresion(const HttpRequest &req);
    HttpResponse reiniciar(const HttpRequest &req);
    HttpResponse apagar(const HttpRequest &req);

    HttpResponse desactiva_carrousel(const HttpRequest &req);
    HttpResponse sube_carpeta_pos(const HttpRequest &req);
    HttpResponse sube_imagen_pos(const HttpRequest &req);

    HttpResponse custom_command(const HttpRequest &req);
    HttpResponse reinicia_validadores(const HttpRequest &req);

    void descomprime_zip(const std::string &filename);
    void limpiar_archivos(const std::string &filename, const std::string &path = "");
};