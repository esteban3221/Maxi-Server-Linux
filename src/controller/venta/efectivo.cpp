#include "controller/venta/efectivo.hpp"
#include "model/configuracion.hpp"
#include "shared/json.hpp"
#include "ui/view_stack.hpp"

#include <chrono>
#include <iostream>
#include <thread>

Efectivo::Efectivo(adw::Widget &parent, IHttpServer &server)
    : BVentaPago(parent)
{
    set_titulo("Venta");
    set_retry_visible(false);

    server.ws_route("/ws/venta", {
        .on_open    = [this](IWebSocketConnection &c) { on_wb_socket_open(c); },
        .on_close   = [this](IWebSocketConnection &c, const std::string &r, uint16_t code) { on_wb_socket_close(c, r, code); },
        .on_message = [this](IWebSocketConnection &c, const std::string &d, bool b) { on_wb_socket_message(c, d, b); }
    });
}

Efectivo::~Efectivo() = default;

void Efectivo::on_wb_socket_open(IWebSocketConnection &conn)
{
    std::cout << "[WS Venta] Conectado\n";
    connection_ = &conn;
}

void Efectivo::on_wb_socket_close(IWebSocketConnection &conn, const std::string &reason, uint16_t code)
{
    std::cout << "[WS Venta] Desconectado (" << code << "): " << reason << '\n';
    if (connection_ == &conn)
        connection_ = nullptr;
}

void Efectivo::on_wb_socket_message(IWebSocketConnection &conn, const std::string &data, bool)
{
    Json json_data = Json::parse(data);
    if (!json_data.is_object())
        return;

    const std::string action = json_data.get_string("action");
    if (action == "detener")
    {
        if (!estado_cambio_)
        {
            on_btn_cancel_click();
            conn.send_text(R"({"status":"detenido"})");
        }
        else
        {
            conn.send_text(R"({"status":"no se puede detener, proceso en cambio"})");
        }
    }
    else if (action == "cancelar")
    {
        if (!estado_cambio_)
        {
            cancelacion_total_ = true;
            on_btn_cancel_click();
            conn.send_text(R"({"status":"cancelado"})");
        }
        else
        {
            conn.send_text(R"({"status":"no se puede cancelar, proceso en cambio"})");
        }
    }
}

void Efectivo::on_btn_retry_click()
{
    std::cout << "[INFO] Click reintentar desde Venta\n";
}

void Efectivo::on_btn_cancel_click()
{
    std::lock_guard<std::mutex> lock(mtx_espera_);
    if (transaccion_terminada_)
        return;

    transaccion_terminada_ = cancelado_ = true;
    cv_finalizado_.notify_one();
}

void Efectivo::on_error(const std::string &, const std::string &error)
{
    if (!t_log_)
        return;
    t_log_->m_estatus = error;
    log_.update_log(t_log_);
}

void Efectivo::on_event_credit(const ffi::CashEvent &ev)
{
    const int credito = static_cast<int>(ev.value_pesos);

    ingreso_parcial_ += credito;
    t_log_->m_ingreso += credito;
    t_log_->m_cambio = (ingreso_parcial_ > t_log_->m_total) ? (ingreso_parcial_ - t_log_->m_total) : 0;
    t_log_->m_estatus = "Cobrando...";
    t_log_->m_fecha = DateTime::now_local();

    const int64_t faltante = (ingreso_parcial_ > t_log_->m_total) ? 0 : (t_log_->m_total - ingreso_parcial_);
    const int64_t total_ui = t_log_->m_total;
    const int64_t rec_ui = ingreso_parcial_;
    const int64_t cam_ui = t_log_->m_cambio;

    adw::UiDispatcher::post([this, total_ui, rec_ui, faltante, cam_ui]()
    {
        set_montos(total_ui, rec_ui, faltante, cam_ui);
    });

    log_.update_log(t_log_);

    if (connection_)
    {
        Json response = Json::object();
        response.set("ingreso", ingreso_parcial_)
                .set("cambio", t_log_->m_cambio)
                .set("total", t_log_->m_total)
                .set("terminado", transaccion_terminada_)
                .set("status", !transaccion_terminada_ ? "En proceso" : "Proceso terminado")
                .set("faltante", faltante);

        connection_->send_text(response.dump());
    }

    if (ingreso_parcial_ >= t_log_->m_total || cancelado_)
    {
        t_log_->m_estatus = "Finalizado";
        log_.update_log(t_log_);

        std::this_thread::sleep_for(std::chrono::seconds(1));
        hub_.detiene_poll_for_all(t_log_->m_id);
        {
            std::lock_guard<std::mutex> lock(mtx_espera_);
            estado_cambio_ = transaccion_terminada_ = true;
        }
        cv_finalizado_.notify_one();
    }
}

HttpResponse Efectivo::inicia(std::shared_ptr<MLog> t_log, bool is_view_ingreso)
{
    auto db_conf = std::make_unique<Configuracion>();
    auto data = db_conf->get_conf_data(6, 6);
    const std::string logo_path = (!data.empty() && data[0]) ? data[0]->m_valor : "";

    estado_cambio_ = transaccion_terminada_ = cancelado_ = cancelacion_total_ = false;
    ingreso_parcial_ = 0;
    t_log_ = std::move(t_log);

    hub_.on_credito().connect([this](const ffi::CashEvent &ev) { on_event_credit(ev); });
    hub_.on_error().connect([this](const std::string &d, const std::string &e) { on_error(d, e); });

    Conf conf;
    conf.habilita_recolector = true;
    conf.auto_acepta_credito = true;
    conf.habilita_salida_credito = true;

    hub_.inicia_for_all(conf);
    hub_.inicia_poll_for_all();

    const int64_t total_ini = t_log_->m_total;
    adw::UiDispatcher::post([this, logo_path, is_view_ingreso, total_ini]()
    {
        set_logo_from_file(logo_path);
        set_titulo(is_view_ingreso ? "Ingreso" : "Venta");
        set_montos(total_ini, 0, total_ini, 0);
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("8");
    });

    {
        std::unique_lock<std::mutex> lock(mtx_espera_);
        cv_finalizado_.wait(lock, [this] { return transaccion_terminada_; });
    }

    if (cancelado_)
    {
        t_log_->m_estatus = "Operación cancelada";
        if (ingreso_parcial_ > 0)
            hub_.inicia_pago(t_log_->m_id, ingreso_parcial_);
        t_log_->m_cambio = ingreso_parcial_;
    }
    else
    {
        t_log_->m_estatus = "Completado";
    }

    if ((estado_cambio_ = (t_log_->m_cambio > 0 && !cancelado_)))
        hub_.inicia_pago(t_log_->m_id, t_log_->m_cambio);

    log_.update_log(t_log_);
    hub_.detiene_for_all();
    hub_.on_credito().clear();
    hub_.on_error().clear();

    return HttpResponse::ok(Log::json_ticket(t_log_));
}