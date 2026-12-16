#include "controller/refill.hpp"
#include "controller/session.hpp"
#include "shared/global.hpp"
#include "ui/view_stack.hpp"
#include "view/cortinilla_carga.hpp"
#include "view/carrousel.hpp"

#include <iostream>

Refill::Refill(adw::Widget &parent, IHttpServer &server)
    : VRefill(parent)
{
    set_on_detener([this]() { deten(); });

    server.route(HttpMethod::POST, "/accion/inicia_refill",         [this](const HttpRequest &r) { return inicia(r); });
    server.route(HttpMethod::GET,  "/accion/deten_refill",          [this](const HttpRequest &r) { return deten_remoto(r); });
    server.route(HttpMethod::POST, "/validadores/update_imovilidad",[this](const HttpRequest &r) { return update_imovilidad(r); });
    server.route(HttpMethod::POST, "/validador/transpaso",          [this](const HttpRequest &r) { return transpaso(r); });
    server.route(HttpMethod::POST, "/validador/retirada",           [this](const HttpRequest &r) { return retirada(r); });

    server.ws_route("/ws/refill", {
        .on_open    = [this](IWebSocketConnection &c) { on_wb_socket_open(c); },
        .on_close   = [this](IWebSocketConnection &c, const std::string &r, uint16_t code) { on_wb_socket_close(c, r, code); },
        .on_message = [this](IWebSocketConnection &c, const std::string &d, bool b) { on_wb_socket_message(c, d, b); }
    });
}

void Refill::on_show()
{
    auto map = hub_.obten_niveles_actuales_for_all();
    {
        std::lock_guard<std::mutex> lock(mtx_data_);
        monedas_.clear();
        billetes_.clear();

        for (const auto &[device_id, snapshot] : map)
        {
            const bool es_moneda = (snapshot.type == ffi::DeviceType::Coin);
            auto level_db = std::make_unique<LevelCash>(es_moneda ? "Level_Coin" : "Level_Bill")->get_level_cash();
            auto &dest = es_moneda ? monedas_ : billetes_;

            for (size_t i = 0; i < snapshot.levels.size() && i < level_db.size(); ++i)
            {
                const auto &lvl = snapshot.levels[i];
                dest.push_back(MLevelCash::create(
                    lvl.value_pesos,
                    lvl.stored_in_cashbox,
                    lvl.stored_in_payout,
                    level_db[i]->m_nivel_inmo_min,
                    level_db[i]->m_nivel_inmo,
                    level_db[i]->m_nivel_inmo_max,
                    0));
            }
        }
    }

    adw::UiDispatcher::post([this]()
    {
        std::vector<std::shared_ptr<MLevelCash>> mon_copy, bil_copy;
        {
            std::lock_guard<std::mutex> lock(mtx_data_);
            mon_copy = monedas_;
            bil_copy = billetes_;
        }
        set_estado_activo(true);
        render_monedas(mon_copy);
        render_billetes(bil_copy);
        refresca_totales_ui();
    });
}

void Refill::refresca_totales_ui()
{
    double total_mon = 0.0, parcial_mon = 0.0;
    double total_bil = 0.0, parcial_bil = 0.0;

    std::lock_guard<std::mutex> lock(mtx_data_);
    for (const auto &m : monedas_)
    {
        if (!m) continue;
        total_mon += static_cast<double>(m->m_cant_recy) * m->m_denominacion;
        parcial_mon += static_cast<double>(m->m_ingreso) * m->m_denominacion;
    }
    for (const auto &b : billetes_)
    {
        if (!b) continue;
        total_bil += static_cast<double>(b->m_cant_alm + b->m_cant_recy) * b->m_denominacion;
        parcial_bil += static_cast<double>(b->m_ingreso) * b->m_denominacion;
    }

    set_totales(total_mon + total_bil, total_mon, parcial_mon, total_bil, parcial_bil);
}

void Refill::on_cancela_retirada()
{
    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        transaccion_terminada_ = true;
    }
    cv_finalizado_.notify_one();
}

void Refill::actualizar_inhibiciones_billetes(const std::string &device_id)
{
    std::vector<int32_t> habilitados_centavos;
    {
        std::lock_guard<std::mutex> lock(mtx_data_);
        for (const auto &b : billetes_)
        {
            if (b && b->m_cant_recy < b->m_nivel_inmo)
            {
                habilitados_centavos.push_back(static_cast<int32_t>(b->m_denominacion) * 100);
            }
        }
    }

    if (!hub_.habilitar_denominaciones(device_id, habilitados_centavos))
    {
        std::cerr << "[ERROR] No se pudieron actualizar inhibiciones en " << device_id << '\n';
    }
}

void Refill::on_credit(const ffi::CashEvent &ev)
{
    const std::string device_id(ev.device_id);
    const bool es_moneda = (ev.device_type == ffi::DeviceType::Coin);
    const std::string type = es_moneda ? "COIN" : "BILL";
    const auto credito = ev.value_pesos;

    std::shared_ptr<MLevelCash> item_encontrado;
    size_t idx_encontrado = 0;

    {
        std::lock_guard<std::mutex> lock(mtx_data_);
        auto &lista = es_moneda ? monedas_ : billetes_;
        for (size_t i = 0; i < lista.size(); ++i)
        {
            if (lista[i] && lista[i]->m_denominacion == credito)
            {
                item_encontrado = lista[i];
                idx_encontrado = i;
                break;
            }
        }
    }

    if (item_encontrado)
    {
        bool alcanzo_inmovilidad = false;

        {
            std::lock_guard<std::mutex> lock(mtx_data_);
            item_encontrado->m_cant_recy++;
            item_encontrado->m_ingreso++;
            alcanzo_inmovilidad = (!es_moneda && item_encontrado->m_cant_recy >= item_encontrado->m_nivel_inmo);
        }

        t_log_->m_ingreso += credito;
        log_.update_log(t_log_);
        envia_mensaje_wb(type, item_encontrado);

        // Si el billete acaba de llegar a su nivel de inmovilidad, inhibir su canal en hardware
        if (alcanzo_inmovilidad)
        {
            actualizar_inhibiciones_billetes(device_id);
            adw::UiDispatcher::post([credito]()
            {
                Global::System::showNotify(
                    "Refill",
                    ("Nivel de inmovilidad alcanzado para $" + std::to_string(credito) +
                     ". Canal inhibido durante el relleno.").c_str(),
                    "dialog-information");
            });
        }

        adw::UiDispatcher::post([this, es_moneda, idx_encontrado, item_encontrado]()
        {
            if (es_moneda)
                update_moneda_row(idx_encontrado, item_encontrado, true);
            else
                update_billete_row(idx_encontrado, item_encontrado, true);
            refresca_totales_ui();
        });
    }
    else if (es_moneda)
    {
        t_log_->m_ingreso += credito;
        log_.update_log(t_log_);
        adw::UiDispatcher::post([credito]()
        {
            Global::System::showNotify(
                "Denominación apilada",
                ("La denominación " + std::to_string(credito) + " no es posible contabilizar.").c_str(),
                "dialog-warning");
        });
    }
}

void Refill::envia_mensaje_wb(const std::string &device, const std::shared_ptr<MLevelCash> &item)
{
    if (!conn_ || !item)
        return;

    Json obj = Json::object();
    obj.set("Denominacion", item->m_denominacion)
       .set("Almacenado", item->m_cant_alm)
       .set("Recyclador", item->m_cant_recy)
       .set("Inmovilidad_Min", item->m_nivel_inmo_min)
       .set("Inmovilidad", item->m_nivel_inmo)
       .set("Inmovilidad_Max", item->m_nivel_inmo_max)
       .set("Ingreso", item->m_ingreso);

    Json arr = Json::array();
    arr.push_back(std::move(obj));

    Json json_ws = Json::object();
    json_ws.set(device.c_str(), std::move(arr));

    conn_->send_text(json_ws.dump());
}

void Refill::on_error(const std::string &device, const std::string &error)
{
    if (error == "CASHBOX_REMOVED")
    {
        Global::System::showNotify("Retirada", ("Cassette retirado en el dispositivo: " + device).c_str(), "dialog-information");
    }
    else if (error == "CASHBOX_REPLACED")
    {
        cashbox_level_ = 0;
        hub_.detiene_poll_for_all(-1);
        auto niveles = hub_.get_nivel_actual_by_id(device);

        for (const auto &lvl : niveles)
            cashbox_level_ += lvl.value_pesos * lvl.stored_in_cashbox;

        hub_.limpiar_cashbox(device);
        hub_.get_nivel_actual_by_id(device);

        {
            std::lock_guard<std::mutex> lock(mtx_espera_);
            transaccion_terminada_ = true;
        }
        cv_finalizado_.notify_one();
    }
    else if (t_log_)
    {
        t_log_->m_estatus = error;
        log_.update_log(t_log_);
    }
}

HttpResponse Refill::deten_remoto(const HttpRequest &)
{
    deten();
    return HttpResponse::ok();
}

HttpResponse Refill::inicia(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Carga);
    reset_log(Json::parse(req.body));

    Conf conf;
    conf.habilita_recolector = true;
    conf.auto_acepta_credito = false;
    conf.habilita_salida_credito = true;

    const bool puede_cassette = Sesion::tiene_permiso(req, Global::User::Rol::Retirar_Casette);
    adw::UiDispatcher::post([this, puede_cassette]()
    {
        set_mostrar_cassette(puede_cassette);
    });

    hub_.inicia_for_all(conf);
    hub_.inicia_poll_for_all();

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("4");
    });

    {
        std::unique_lock<std::mutex> lock(mtx_espera_);
        cv_finalizado_.wait(lock, [this] { return transaccion_terminada_; });
    }

    hub_.detiene_for_all();
    hub_.on_credito().clear();
    hub_.on_error().clear();

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
    });

    return HttpResponse::ok(Log::json_ticket(t_log_));
}

HttpResponse Refill::update_imovilidad(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Fianza);
    Json data = Json::parse(req.body);
    if (!data.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto denominacion = static_cast<int>(data.get_int("denominacion"));
    const auto nivel_inmo_min = static_cast<int>(data.get_int("nivel_inmo_min"));
    const auto nivel_inmo = static_cast<int>(data.get_int("nivel_inmo"));
    const auto nivel_inmo_max = static_cast<int>(data.get_int("nivel_inmo_max"));

    auto bd = (denominacion > 10)
                  ? std::make_unique<LevelCash>("Level_Bill")
                  : std::make_unique<LevelCash>("Level_Coin");
    bd->update_nivel_inmo(denominacion, nivel_inmo_min, nivel_inmo, nivel_inmo_max);
    return HttpResponse::ok();
}

HttpResponse Refill::transpaso(const HttpRequest &)
{
    return HttpResponse::ok();
}

HttpResponse Refill::retirada(const HttpRequest &req)
{
    try
    {
        Sesion::valida_autorizacion(req, Global::User::Rol::Retirar_Casette);
        hub_.on_error().connect([this](const std::string &d, const std::string &e) { on_error(d, e); });
        transaccion_terminada_ = false;
        cashbox_level_ = 0;

        t_log_ = MLog::create(
            0, Global::User::id, "Retirada de Casette", "", "EFECTIVO",
            0, 0, cashbox_level_, "Creacion de evento", DateTime::now_local());
        t_log_->m_id = log_.insert_log(t_log_);

        adw::UiDispatcher::post([this]()
        {
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child("12");
            if (Global::Widget::v_view_carga)
            {
                Global::Widget::v_view_carga->modo(ViewCarga::Modo::Retirada);
                Global::Widget::v_view_carga->set_on_cancel([this]() { on_cancela_retirada(); });
            }
        });

        hub_.inicia_for_all();
        hub_.inicia_poll_for_all();

        {
            std::unique_lock<std::mutex> lock(mtx_espera_);
            cv_finalizado_.wait(lock, [this] { return transaccion_terminada_; });
        }

        t_log_->m_estatus = "Completado";
        t_log_->m_fecha = DateTime::now_local();
        t_log_->m_total = cashbox_level_;
        log_.update_log(t_log_);

        hub_.detiene_for_all();
        hub_.on_error().clear();

        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_view_carga)
                Global::Widget::v_view_carga->set_on_cancel(nullptr);
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
        });

        return HttpResponse::ok(Log::json_ticket(t_log_));
    }
    catch (const std::exception &e)
    {
        hub_.detiene_for_all();
        hub_.on_error().clear();
        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_view_carga)
                Global::Widget::v_view_carga->set_on_cancel(nullptr);
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
        });
        std::cerr << "[ERROR] Retirada: " << e.what() << '\n';
        return HttpResponse::error(500, e.what());
    }
}

void Refill::deten()
{
    if (t_log_)
        hub_.detiene_poll_for_all(t_log_->m_id);

    adw::UiDispatcher::post([this]() { set_estado_activo(false); });

    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        transaccion_terminada_ = true;
    }
    cv_finalizado_.notify_one();
}

void Refill::reset_log(const Json &)
{
    transaccion_terminada_ = cancelado_ = false;
    hub_.on_credito().connect([this](const ffi::CashEvent &ev) { on_credit(ev); });
    hub_.on_error().connect([this](const std::string &d, const std::string &e) { on_error(d, e); });

    t_log_ = MLog::create(
        0, Global::User::id, "Refill", "", "EFECTIVO",
        0, 0, 0, "Exito.", DateTime::now_local());
    t_log_->m_id = log_.insert_log(t_log_);
}

void Refill::on_wb_socket_open(IWebSocketConnection &conn)
{
    std::cout << "[WS Refill] Conectado\n";
    conn_ = &conn;
}

void Refill::on_wb_socket_close(IWebSocketConnection &conn, const std::string &reason, uint16_t code)
{
    std::cout << "[WS Refill] Cerrado (" << code << "): " << reason << '\n';
    if (conn_ == &conn)
        conn_ = nullptr;
}

void Refill::on_wb_socket_message(IWebSocketConnection &conn, const std::string &data, bool)
{
    Json json_data = Json::parse(data);
    if (json_data.is_object() && json_data.get_string("action") == "detener")
    {
        deten();
        conn.send_text(R"({"status":"detenido"})");
    }
}

std::vector<ffi::RouteRule> Refill::construir_rutas_operacion()
{
    std::vector<ffi::RouteRule> rutas;
    std::lock_guard<std::mutex> lock(mtx_data_);

    for (const auto &b : billetes_)
    {
        if (!b)
            continue;

        ffi::RouteRule regla{};
        regla.value_cents = static_cast<int32_t>(b->m_denominacion) * 100;
        // true = Reciclador si falta stock; false = Casete si ya alcanzó inmovilidad
        regla.to_payout = (b->m_cant_recy < b->m_nivel_inmo);
        rutas.push_back(regla);
    }
    return rutas;
}