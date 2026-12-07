#include "controller/session.hpp"
#include "shared/json.hpp"

#include <iostream>
#include <memory>
#include <vector>

std::string Sesion::token;

Sesion::Sesion(IHttpServer &server)
{
    server.route(HttpMethod::POST, "/sesion/login",                  [this](const HttpRequest &r) { return login(r); });
    server.route(HttpMethod::POST, "/sesion/alta_usuario",           [this](const HttpRequest &r) { return alta_usuario(r); });
    server.route(HttpMethod::POST, "/sesion/baja_usuario",           [this](const HttpRequest &r) { return baja_usuario(r); });
    server.route(HttpMethod::POST, "/sesion/modifica_usuario",       [this](const HttpRequest &r) { return modifica_usuario(r); });
    server.route(HttpMethod::POST, "/sesion/modifica_usuario_roles", [this](const HttpRequest &r) { return modifica_usuario_roles(r); });
    server.route(HttpMethod::POST, "/sesion/logout",                 [this](const HttpRequest &r) { return logout(r); });

    server.route(HttpMethod::GET,  "/sesion/get_all_users",          [this](const HttpRequest &r) { return get_all_users(r); });
    server.route(HttpMethod::POST, "/sesion/get_all_roles_by_id",    [this](const HttpRequest &r) { return get_all_roles_by_id(r); });
    server.route(HttpMethod::POST, "/api/compatibilidad",            [this](const HttpRequest &r) { return maxicajero_version_check(r); });

    server.ws_route("/ws/heartbeat", {
        .on_open    = [this](IWebSocketConnection &c) { on_websocket_open(c); },
        .on_close   = [this](IWebSocketConnection &c, const std::string &reason, uint16_t code) { on_websocket_close(c, reason, code); },
        .on_message = [this](IWebSocketConnection &c, const std::string &data, bool is_bin) { on_websocket_message(c, data, is_bin); }
    });
}

HttpResponse Sesion::login(const HttpRequest &req)
{
    if (req.body.empty())
        return HttpResponse::error(400, "Body vacio");

    const std::string password = req.form_param("password");
    auto usuarios = std::make_unique<Usuarios>();

    if (auto username = usuarios->existe_usuario(password); !username.second.empty())
    {
        Global::User::id = username.first;
        Global::User::Current = username.second;
        token = CashHub::instance().autentica();

        Json json = Json::object();
        json.set("id", Global::User::id)
            .set("usuario", Global::User::Current)
            .set("token", token);

        return HttpResponse::ok(json.dump());
    }

    return HttpResponse::error(401, "Credenciales invalidas");
}

HttpResponse Sesion::logout(const HttpRequest &)
{
    token.clear();
    return HttpResponse::ok();
}

bool Sesion::valida_administrador(const HttpRequest &req)
{
    const std::string auth_header = req.header("Authorization");
    if (auth_header.size() < 7 || auth_header.substr(0, 7) != "Bearer ")
        throw BadRequestError("Error en la peticion, no se recibieron datos / token");

    if (auth_header.substr(7) != token)
        throw UnauthorizedError("token invalido");

    if (Global::User::id < 0)
        return false;

    UsuariosRoles u_roles;
    auto roles = u_roles.get_usuario_roles_by_id(static_cast<size_t>(Global::User::id));
    return roles.size() >= 19;
}

void Sesion::valida_autorizacion(const HttpRequest &req, Global::User::Rol rol)
{
    const std::string auth_header = req.header("Authorization");
    if (auth_header.size() < 7 || auth_header.substr(0, 7) != "Bearer ")
        throw BadRequestError("Error en la peticion, no se recibieron datos / token");

    if (auth_header.substr(7) != token)
        throw UnauthorizedError("token invalido");

    if (Global::User::id < 0)
        throw UnauthorizedError("No autorizado para realizar esta operacion");

    UsuariosRoles u_roles;
    auto roles = u_roles.get_usuario_roles_by_id(static_cast<size_t>(Global::User::id));

    for (const auto &item : roles)
    {
        if (item && item->m_id_rol == static_cast<uint16_t>(rol))
            return;
    }

    throw UnauthorizedError("No autorizado para realizar esta operacion");
}

bool Sesion::tiene_permiso(const HttpRequest &req, Global::User::Rol rol)
{
    try
    {
        valida_autorizacion(req, rol);
        return true;
    }
    catch (const UnauthorizedError &)
    {
        return false;
    }
}

void Sesion::on_websocket_open(IWebSocketConnection &)
{
    std::cout << "[WS] New WebSocket connection established\n";
}

void Sesion::on_websocket_close(IWebSocketConnection &, const std::string &reason, uint16_t)
{
    std::cout << "[WS] WebSocket connection closed: " << reason << '\n';
}

void Sesion::on_websocket_message(IWebSocketConnection &, const std::string &, bool)
{
    std::cout << "[WS] Received WebSocket message\n";
}

HttpResponse Sesion::get_all_users(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    auto usuarios = std::make_unique<Usuarios>();
    auto m_list = usuarios->get_usuarios();

    Json lista = Json::array();
    for (const auto &usuario : m_list)
    {
        if (!usuario)
            continue;
        Json u = Json::object();
        u.set("id", usuario->m_id)
         .set("username", usuario->m_usuario)
         .set("password", "********");
        lista.push_back(std::move(u));
    }

    Json json = Json::object();
    json.set("usuarios", std::move(lista));
    return HttpResponse::ok(json.dump());
}

HttpResponse Sesion::get_all_roles_by_id(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto id_usuario = static_cast<size_t>(body.get_int("id_usuario"));

    UsuariosRoles u_roles;
    auto roles = u_roles.get_usuario_roles_by_id(id_usuario);
    if (roles.empty())
        return HttpResponse::error(404, "Sin roles asignados");

    Json lista = Json::array();
    for (const auto &item : roles)
    {
        if (!item)
            continue;
        Json r = Json::object();
        r.set("id", item->m_id)
         .set("id_usuario", item->m_id_usuario)
         .set("id_rol", item->m_id_rol);
        lista.push_back(std::move(r));
    }

    Json json = Json::object();
    json.set("roles", std::move(lista));
    return HttpResponse::ok(json.dump());
}

HttpResponse Sesion::alta_usuario(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    auto nuevo_usuario = MUsuarios::create(
        1,
        body.get_string("username"),
        body.get_string("password"));

    auto usuarios = std::make_unique<Usuarios>();
    nuevo_usuario->m_id = usuarios->insert_usuario(nuevo_usuario);

    return HttpResponse::ok();
}

HttpResponse Sesion::baja_usuario(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto id_usuario = static_cast<int>(body.get_int("id"));
    auto usuarios = std::make_unique<Usuarios>();
    auto usuario = usuarios->get_usuarios(id_usuario);

    if (usuario && usuario->m_id != 0)
    {
        usuarios->delete_usuario(usuario);
        return HttpResponse::ok();
    }

    return HttpResponse::error(404, "Usuario no encontrado");
}

HttpResponse Sesion::modifica_usuario(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    auto usuario = MUsuarios::create(
        static_cast<size_t>(body.get_int("id")),
        body.get_string("username"),
        body.get_string("password"));

    if ((Global::User::id >= 0 && usuario->m_id == static_cast<size_t>(Global::User::id)) || valida_administrador(req))
    {
        auto usuarios = std::make_unique<Usuarios>();
        usuarios->update_usuario(usuario);
        return HttpResponse::ok();
    }

    return HttpResponse::error(401, "No autorizado para modificar este usuario");
}

HttpResponse Sesion::modifica_usuario_roles(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto id_usuario = static_cast<size_t>(body.get_int("id_usuario"));
    if (id_usuario == 1)
        return HttpResponse::error(409, "No se puede modificar los roles del usuario administrador");

    auto roles = std::make_unique<UsuariosRoles>();
    std::vector<std::shared_ptr<MRoles>> list_roles;

    Json roles_arr = body["roles"];
    if (roles_arr.is_array())
    {
        list_roles.reserve(roles_arr.size());
        for (size_t i = 0; i < roles_arr.size(); ++i)
            list_roles.push_back(MRoles::create(static_cast<size_t>(roles_arr[i].as_int()), ""));
    }

    roles->update_usuario_roles(id_usuario, list_roles);
    return HttpResponse::ok();
}

HttpResponse Sesion::maxicajero_version_check(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const std::string client_version = body.get_string("version");
    const std::string plataform = body.get_string("plataform");

    std::cout << "[INFO] Client version: " << client_version
              << " | platform: " << plataform
              << " | IP: " << req.remote_ip << '\n';

    Maxicajero::VersionUtils::CompatibilityChecker checker;
    auto clientVer = Maxicajero::VersionUtils::Version::fromString(client_version);
    auto serverVer = Maxicajero::VersionUtils::Version::fromString(Maxicajero::Version::getVersion());

    Json response = Json::object();
    int status_code = 200;

    if (!checker.isCompatible(clientVer, serverVer, Maxicajero::VersionUtils::CompatibilityChecker::Policy::FORWARD))
    {
        response.set("status", "incompatible")
                .set("message", checker.getCompatibilityMessage(
                    clientVer, serverVer, Maxicajero::VersionUtils::CompatibilityChecker::Policy::FORWARD));
        status_code = 406;
    }
    else
    {
        response.set("status", "compatible")
                .set("local_server_version", Maxicajero::Version::getVersion());
        status_code = 200;
    }

    return {status_code, response.dump(), "application/json", {}};
}