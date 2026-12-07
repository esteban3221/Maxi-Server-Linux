#include "controller/log.hpp"
#include "controller/cloud/worker.hpp"
#include "controller/session.hpp"
#include "model/level_cash.hpp"
#include "shared/json.hpp"

#include <memory>
#include <string>

LogData::LogData(IHttpServer &server)
{
    CloudWorker::getInstance().start();

    server.route(HttpMethod::POST, "/log/movimientos", [this](const HttpRequest &r) { return get_log(r); });
    server.route(HttpMethod::GET,  "/log/corte_caja",  [this](const HttpRequest &r) { return corte_caja(r); });
    server.route(HttpMethod::GET,  "/log/get_levels",  [this](const HttpRequest &r) { return get_levels(r); });
}

LogData::~LogData()
{
    CloudWorker::getInstance().stop();
}

HttpResponse LogData::corte_caja(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const std::string tipo = body.get_string("tipo");
    const std::string f_ini = body.get_string("f_ini");
    const std::string f_fin = body.get_string("f_fin");

    auto log = std::make_unique<Log>();
    auto contenedor = Sesion::valida_administrador(req)
                          ? log->get_corte(0, tipo, f_ini, f_fin)
                          : log->get_corte(Global::User::id, tipo, f_ini, f_fin);

    Json lista = Json::array();
    if (contenedor && contenedor->contains("Id"))
    {
        const size_t n = contenedor->at("Id").size();
        for (size_t i = 0; i < n; ++i)
        {
            Json item = Json::object();
            item.set("id", std::stoull(contenedor->at("Id")[i]))
                .set("id_user", std::stoull(contenedor->at("IdUser")[i]))
                .set("tipo", contenedor->at("Tipo")[i])
                .set("descripcion", contenedor->at("Descripcion")[i])
                .set("ingreso", std::stoi(contenedor->at("Ingreso")[i]))
                .set("cambio", std::stoi(contenedor->at("Cambio")[i]))
                .set("total", std::stoi(contenedor->at("Total")[i]))
                .set("estatus", contenedor->at("Estatus")[i])
                .set("fecha", contenedor->at("Fecha")[i]);
            lista.push_back(std::move(item));
        }
    }

    Json json = Json::object();
    json.set("log", std::move(lista));
    return HttpResponse::ok(json.dump());
}

HttpResponse LogData::get_log(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Consulta_Movimientos);

    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const std::string tipo = body.get_string("tipo");
    const std::string f_ini = body.get_string("f_ini");
    const std::string f_fin = body.get_string("f_fin");
    const int pag = static_cast<int>(body.get_int("pag"));

    auto log = std::make_unique<Log>();
    auto user = std::make_unique<Usuarios>();
    auto contenedor = log->get_log(tipo, f_ini, f_fin, pag);

    Json log_list = Json::array();
    size_t total_rows = 0;

    if (contenedor && contenedor->contains("Id"))
    {
        total_rows = contenedor->at("Id").size();
        for (size_t i = 0; i < total_rows; ++i)
        {
            const auto id_log = std::stoull(contenedor->at("Id")[i]);
            const auto id_usr = static_cast<int>(std::stoull(contenedor->at("IdUser")[i]));
            auto u_obj = user->get_usuarios(id_usr);

            Json log_entry = Json::object();
            log_entry.set("id", id_log)
                     .set("usuario", u_obj ? u_obj->m_usuario : "")
                     .set("tipo", contenedor->at("Tipo")[i])
                     .set("descripcion", contenedor->at("Descripcion")[i])
                     .set("metodo", contenedor->at("Metodo")[i])
                     .set("ingreso", std::stoi(contenedor->at("Ingreso")[i]))
                     .set("cambio", std::stoi(contenedor->at("Cambio")[i]))
                     .set("total", std::stoi(contenedor->at("Total")[i]))
                     .set("estatus", contenedor->at("Estatus")[i])
                     .set("fecha", contenedor->at("Fecha")[i]);

            auto bd_detalle = std::make_unique<DetalleMovimiento>();
            auto detalle = bd_detalle->get_detalle_movimiento(id_log);

            Json detalle_list = Json::array();
            if (detalle && detalle->contains("id"))
            {
                for (size_t j = 0; j < detalle->at("id").size(); ++j)
                {
                    Json det = Json::object();
                    det.set("id_log", std::stoull(detalle->at("id_log")[j]))
                       .set("tipo_movimiento", detalle->at("tipo_movimiento")[j])
                       .set("denominacion", std::stoi(detalle->at("denominacion")[j]))
                       .set("cantidad", std::stoi(detalle->at("cantidad")[j]))
                       .set("creado_en", detalle->at("creado_en")[j]);
                    detalle_list.push_back(std::move(det));
                }
            }

            log_entry.set("detalle_movimiento", std::move(detalle_list));
            log_list.push_back(std::move(log_entry));
        }
    }

    Json json = Json::object();
    json.set("total_rows", total_rows)
        .set("log", std::move(log_list));

    return HttpResponse::ok(json.dump());
}

HttpResponse LogData::get_levels(const HttpRequest &req)
{
    const bool tiene_pago = Sesion::tiene_permiso(req, Global::User::Rol::Pago);
    const bool tiene_consulta = Sesion::tiene_permiso(req, Global::User::Rol::Consulta_Efectivo);
    const bool tiene_carga = Sesion::tiene_permiso(req, Global::User::Rol::Carga);
    const bool tiene_fianza = Sesion::tiene_permiso(req, Global::User::Rol::Fianza);
    const bool tiene_retirada_cassette = Sesion::tiene_permiso(req, Global::User::Rol::Retirar_Casette);

    if (!tiene_pago && !tiene_consulta && !tiene_carga && !tiene_retirada_cassette)
        return HttpResponse::error(401, "Denegado");

    Json json_final = Json::object();
    auto &hub = CashHub::instance();
    auto map = hub.obten_ultimo_snapshot_level();

    for (const auto &[device_id, valor] : map)
    {
        const auto &niveles_hw = valor.levels;
        const std::string tipo_dispositivo = (valor.type == ffi::DeviceType::Coin) ? "COIN" : "BILL";
        const std::string tipo_db = (valor.type == ffi::DeviceType::Coin) ? "Level_Coin" : "Level_Bill";
        auto config_db = std::make_unique<LevelCash>(tipo_db)->get_level_cash();

        Json levels_ofuscados = Json::array();

        for (size_t i = 0; i < niveles_hw.size(); ++i)
        {
            const auto &item_hw = niveles_hw[i];
            Json level_item = Json::object();
            level_item.set("value", item_hw.value_cents);

            if (tiene_pago || tiene_consulta || tiene_carga)
                level_item.set("storedInPayout", item_hw.stored_in_payout);
            else
                level_item.set_null("storedInPayout");

            if (tiene_retirada_cassette)
                level_item.set("storedInCashbox", item_hw.stored_in_cashbox);
            else
                level_item.set_null("storedInCashbox");

            if (i < config_db.size() && config_db[i] && (tiene_fianza || tiene_carga))
            {
                const auto &db_item = config_db[i];
                if (tiene_fianza)
                    level_item.set("Inmovilidad_Min", db_item->m_nivel_inmo_min);
                else
                    level_item.set_null("Inmovilidad_Min");

                level_item.set("Inmovilidad", db_item->m_nivel_inmo);

                if (tiene_fianza)
                    level_item.set("Inmovilidad_Max", db_item->m_nivel_inmo_max);
                else
                    level_item.set_null("Inmovilidad_Max");
            }

            levels_ofuscados.push_back(std::move(level_item));
        }

        Json dev_obj = Json::object();
        dev_obj.set("levels", std::move(levels_ofuscados))
               .set("type", tipo_dispositivo);
        json_final.set(device_id.c_str(), std::move(dev_obj));
    }

    return HttpResponse::ok(json_final.dump());
}