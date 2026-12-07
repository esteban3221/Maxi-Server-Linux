#include "controller/pago.hpp"
#include "controller/session.hpp"
#include "ui/view_stack.hpp"
#include "view/cortinilla_carga.hpp"
#include "view/carrousel.hpp"

#include <iostream>
#include <map>
#include <vector>

Pago::Pago(adw::Widget &parent, IHttpServer &server)
    : BVentaPago(parent)
{
    set_titulo("Pago");
    set_cambio_visible(false);
    set_retry_visible(false);

    server.route(HttpMethod::POST, "/accion/inicia_pago",            [this](const HttpRequest &r) { return inicia(r); });
    server.route(HttpMethod::POST, "/accion/inicia_pago_manual",     [this](const HttpRequest &r) { return inicia_manual(r); });
    server.route(HttpMethod::POST, "/accion/inicia_cambio",          [this](const HttpRequest &r) { return inicia_cambio(r); });
    server.route(HttpMethod::POST, "/accion/inicia_cambio_manual",   [this](const HttpRequest &r) { return inicia_cambio_manual(r); });
    server.route(HttpMethod::POST, "/accion/termina_cambio_manual",  [this](const HttpRequest &r) { return termina_cambio_manual(r); });
    server.route(HttpMethod::POST, "/accion/cancelar_cambio_manual", [this](const HttpRequest &r) { return cancelar_cambio_manual(r); });
}

Pago::~Pago() = default;

void Pago::on_btn_retry_click() {}

void Pago::on_btn_cancel_click()
{
    std::lock_guard<std::mutex> lock(mtx_espera_);
    transaccion_terminada_ = true;
    cv_finalizado_.notify_one();
}

HttpResponse Pago::inicia(const HttpRequest &req)
{
    try
    {
        Sesion::valida_autorizacion(req, Global::User::Rol::Pago);
        reset_log(Json::parse(req.body), "Pago");

        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child("12");
            if (Global::Widget::v_view_carga)
                Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
        });

        t_log_->m_estatus = "Exito.";

        Conf conf;
        conf.habilita_recolector = false;
        conf.auto_acepta_credito = false;
        conf.habilita_salida_credito = true;

        hub_.inicia_for_all(conf);
        hub_.inicia_pago(t_log_->m_id, t_log_->m_cambio, false);

        log_.update_log(t_log_);
        hub_.on_credito().clear();
        hub_.on_error().clear();

        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
        });

        hub_.detiene_for_all();
        return HttpResponse::ok(Log::json_ticket(t_log_));
    }
    catch (const std::exception &e)
    {
        std::cerr << "[ERROR] Pago::inicia: " << e.what() << '\n';
        return HttpResponse::error(500, e.what());
    }
}

HttpResponse Pago::inicia_manual(const HttpRequest &req)
{
    try
    {
        Sesion::valida_autorizacion(req, Global::User::Rol::Pago);
        Json json = Json::parse(req.body);
        if (!json.is_object())
            return HttpResponse::error(400, "JSON invalido");

        reset_log(json, "Pago Manual");

        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child("12");
            if (Global::Widget::v_view_carga)
                Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
        });

        t_log_->m_estatus = "Exito.";

        std::map<std::string, std::vector<int32_t>> map_val;
        Json pm = json["pago_manual"];
        for (const auto &k : pm.keys())
        {
            Json arr = pm[k];
            std::vector<int32_t> cantidades;
            cantidades.reserve(arr.size());
            for (size_t i = 0; i < arr.size(); ++i)
                cantidades.push_back(static_cast<int32_t>(arr[i].as_int()));
            map_val[k] = std::move(cantidades);
        }

        Conf conf;
        conf.habilita_recolector = false;
        conf.auto_acepta_credito = false;
        conf.habilita_salida_credito = true;

        hub_.inicia_for_all(conf);
        hub_.inicia_pago_por_canales(t_log_->m_id, map_val);

        log_.update_log(t_log_);
        hub_.on_credito().clear();
        hub_.on_error().clear();

        adw::UiDispatcher::post([]()
        {
            if (Global::Widget::v_main_stack)
                Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
        });

        hub_.detiene_for_all();
        return HttpResponse::ok(Log::json_ticket(t_log_));
    }
    catch (const std::exception &e)
    {
        std::cerr << "[ERROR] Pago::inicia_manual: " << e.what() << '\n';
        return HttpResponse::error(500, e.what());
    }
}

HttpResponse Pago::inicia_cambio(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_A);
    reset_log(Json::parse(req.body), "Cambio");

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("12");
        if (Global::Widget::v_view_carga)
            Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
    });

    t_log_->m_estatus = "Exito.";

    Conf conf;
    conf.habilita_recolector = true;
    conf.auto_acepta_credito = true;
    conf.habilita_salida_credito = true;

    hub_.inicia_for_all(conf);
    hub_.inicia_poll_for_all();

    const int64_t total_ini = t_log_->m_total;
    adw::UiDispatcher::post([this, total_ini]()
    {
        set_titulo("Cambio");
        set_montos(total_ini, 0, total_ini, 0);
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("3");
    });

    {
        std::unique_lock<std::mutex> lock(mtx_espera_);
        cv_finalizado_.wait(lock, [this] { return transaccion_terminada_; });
    }

    hub_.inicia_pago(t_log_->m_id, t_log_->m_ingreso, true);
    log_.update_log(t_log_);
    hub_.on_credito().clear();
    hub_.on_error().clear();

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
    });

    hub_.detiene_for_all();
    return HttpResponse::ok(Log::json_ticket(t_log_));
}

HttpResponse Pago::inicia_cambio_manual(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    reset_log(Json::parse(req.body), "Cambio Manual");

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("12");
        if (Global::Widget::v_view_carga)
            Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
    });

    t_log_->m_estatus = "Exito.";

    Conf conf;
    conf.habilita_recolector = true;
    conf.auto_acepta_credito = true;
    conf.habilita_salida_credito = true;

    hub_.inicia_for_all(conf);
    hub_.inicia_poll_for_all();

    const int64_t total_ini = t_log_->m_total;
    adw::UiDispatcher::post([this, total_ini]()
    {
        set_titulo("Cambio Manual");
        set_montos(total_ini, 0, total_ini, 0);
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("3");
    });

    {
        std::unique_lock<std::mutex> lock(mtx_espera_);
        cv_finalizado_.wait(lock, [this] { return transaccion_terminada_; });
    }

    return HttpResponse::ok();
}

HttpResponse Pago::termina_cambio_manual(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("12");
        if (Global::Widget::v_view_carga)
            Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
    });

    Json json = Json::parse(req.body);
    std::map<std::string, std::vector<int32_t>> map_val;
    Json pm = json["pago_manual"];

    for (const auto &k : pm.keys())
    {
        Json arr = pm[k];
        std::vector<int32_t> cantidades;
        cantidades.reserve(arr.size());
        for (size_t i = 0; i < arr.size(); ++i)
            cantidades.push_back(static_cast<int32_t>(arr[i].as_int()));
        map_val[k] = std::move(cantidades);
    }

    hub_.inicia_pago_por_canales(t_log_->m_id, map_val);
    log_.update_log(t_log_);

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
    });

    hub_.on_credito().clear();
    hub_.on_error().clear();
    hub_.detiene_for_all();

    return HttpResponse::ok(Log::json_ticket(t_log_));
}

HttpResponse Pago::cancelar_cambio_manual(const HttpRequest &)
{
    hub_.inicia_pago(t_log_->m_id, t_log_->m_ingreso, false);
    log_.update_log(t_log_);
    hub_.detiene_for_all();

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
    });

    hub_.on_credito().clear();
    hub_.on_error().clear();
    return HttpResponse::ok(Log::json_ticket(t_log_));
}

void Pago::on_error(const std::string &, const std::string &error)
{
    if (!t_log_)
        return;
    t_log_->m_estatus = error;
    log_.update_log(t_log_);
}

void Pago::on_credit(const ffi::CashEvent &ev)
{
    t_log_->m_total = t_log_->m_ingreso += ev.value_pesos;
    log_.update_log(t_log_);

    hub_.detiene_poll_for_all(t_log_->m_id);

    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        transaccion_terminada_ = true;
    }
    cv_finalizado_.notify_one();
}

void Pago::reset_log(const Json &param, const std::string &type)
{
    transaccion_terminada_ = false;
    hub_.on_credito().connect([this](const ffi::CashEvent &ev) { on_credit(ev); });
    hub_.on_error().connect([this](const std::string &d, const std::string &e) { on_error(d, e); });

    const int monto = static_cast<int>(param.has("value") ? param.get_int("value") : param.get_int("total"));

    t_log_ = MLog::create(
        0,
        Global::User::id,
        type,
        param.get_string("concepto"),
        "EFECTIVO",
        0,
        monto,
        0,
        "Creacion de evento",
        DateTime::now_local());

    t_log_->m_id = log_.insert_log(t_log_);
}