#include "controller/config/terminal.hpp"
#include "shared/json.hpp"

#include <memory>
#include <string>

Terminal::Terminal(IHttpServer &server)
{
    server.route(HttpMethod::GET,     "/terminales",          [this](const HttpRequest &r) { return get_all(r); });
    server.route(HttpMethod::GET,     "/terminales/:id",      [this](const HttpRequest &r) { return get_by_id(r.param("id")); });
    server.route(HttpMethod::POST,    "/terminales/nueva",    [this](const HttpRequest &r) { return nueva(r); });
    server.route(HttpMethod::POST,    "/terminales/editar",   [this](const HttpRequest &r) { return editar(r); });
    server.route(HttpMethod::DELETE_, "/terminales/eliminar", [this](const HttpRequest &r) { return eliminar(r); });
}

HttpResponse Terminal::get_all(const HttpRequest &)
{
    auto terminales = std::make_unique<OTerminales>();
    auto contenedor_terminales = terminales->get_all();

    Json lista = Json::array();
    if (contenedor_terminales && contenedor_terminales->contains("id"))
    {
        const size_t n = contenedor_terminales->at("id").size();
        for (size_t i = 0; i < n; ++i)
        {
            Json item = Json::object();
            item.set("id", contenedor_terminales->at("id")[i])
                .set("tipo", contenedor_terminales->at("tipo")[i])
                .set("alias", contenedor_terminales->at("alias")[i])
                .set("modo", contenedor_terminales->at("modo")[i])
                .set("predeterminado", std::stoi(contenedor_terminales->at("predeterminado")[i]) == 1)
                .set("descripcion", contenedor_terminales->at("descripcion")[i])
                .set("fecha_creado", contenedor_terminales->at("fecha_creado")[i]);
            lista.push_back(std::move(item));
        }
    }

    Json json = Json::object();
    json.set("terminales", std::move(lista));
    return HttpResponse::ok(json.dump());
}

HttpResponse Terminal::get_by_id(const std::string &id)
{
    auto terminales = std::make_unique<OTerminales>();
    auto terminal = terminales->get_by_id(id);

    if (!terminal)
        return HttpResponse::error(404, "Terminal no encontrada");

    Json json = Json::object();
    json.set("id", terminal->m_id)
        .set("tipo", terminal->m_tipo)
        .set("alias", terminal->m_alias)
        .set("modo", terminal->m_modo)
        .set("predeterminado", terminal->m_predeterminado)
        .set("descripcion", terminal->m_descripcion)
        .set("fecha_creado", terminal->m_fecha_creado.format_iso8601());

    return HttpResponse::ok(json.dump());
}

HttpResponse Terminal::nueva(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    auto terminal = MTerminales::create(
        body.get_string("id"),
        body.get_string("tipo"),
        body.get_string("alias"),
        body.get_string("modo"),
        body.get_string("access_token"),
        false,
        body.get_string("descripcion"),
        DateTime::now_local());

    auto terminales = std::make_unique<OTerminales>();
    terminales->inserta(terminal);

    return HttpResponse::created();
}

HttpResponse Terminal::editar(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    auto terminales = std::make_unique<OTerminales>();
    auto terminal = terminales->get_by_id(body.get_string("id"));
    if (!terminal)
        return HttpResponse::error(409, "Terminal no encontrada");

    if (body.has("tipo"))           terminal->m_tipo = body.get_string("tipo");
    if (body.has("alias"))          terminal->m_alias = body.get_string("alias");
    if (body.has("modo"))           terminal->m_modo = body.get_string("modo");
    if (body.has("predeterminado")) terminal->m_predeterminado = body.get_bool("predeterminado");
    if (body.has("descripcion"))    terminal->m_descripcion = body.get_string("descripcion");

    terminales->edita(terminal);
    if (terminal->m_predeterminado)
        terminales->predetermina(terminal->m_id);

    return HttpResponse::ok();
}

HttpResponse Terminal::eliminar(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    auto terminales = std::make_unique<OTerminales>();
    terminales->elimina(body.get_string("id"));

    return HttpResponse::ok();
}