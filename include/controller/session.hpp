#pragma once

#include <cstdint>
#include <string>

#include "config/version.hpp"
#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/usuarios.hpp"
#include "model/usuarios_roles.hpp"
#include "shared/global.hpp"
#include "shared/version_comparator.hpp"

class Sesion
{
public:
    explicit Sesion(IHttpServer &server);
    ~Sesion() = default;

    static void valida_autorizacion(const HttpRequest &req, Global::User::Rol rol);
    static bool valida_administrador(const HttpRequest &req);
    static bool tiene_permiso(const HttpRequest &req, Global::User::Rol rol);

private:
    HttpResponse login(const HttpRequest &req);
    HttpResponse alta_usuario(const HttpRequest &req);
    HttpResponse baja_usuario(const HttpRequest &req);
    HttpResponse modifica_usuario(const HttpRequest &req);
    HttpResponse modifica_usuario_roles(const HttpRequest &req);
    HttpResponse logout(const HttpRequest &req);

    HttpResponse get_all_users(const HttpRequest &req);
    HttpResponse get_all_roles_by_id(const HttpRequest &req);
    HttpResponse maxicajero_version_check(const HttpRequest &req);

    void on_websocket_open(IWebSocketConnection &conn);
    void on_websocket_close(IWebSocketConnection &conn, const std::string &reason, uint16_t code);
    void on_websocket_message(IWebSocketConnection &conn, const std::string &data, bool is_binary);

    friend class CashHub;
    static std::string token;
};