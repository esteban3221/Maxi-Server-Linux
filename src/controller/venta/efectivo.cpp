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
        bool en_cambio = false;
        {
            std::lock_guard<std::mutex> lock(mtx_espera_);
            en_cambio = estado_cambio_;
        }

        if (!en_cambio)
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
        bool en_cambio = false;
        {
            std::lock_guard<std::mutex> lock(mtx_espera_);
            en_cambio = estado_cambio_;
            if (!en_cambio)
                cancelacion_total_ = true;
        }

        if (!en_cambio)
        {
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
    if (credito <= 0)
        return;

    int64_t total_ui = 0;
    int64_t rec_ui = 0;
    int64_t faltante = 0;
    int64_t cam_ui = 0;
    bool terminado = false;

    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        if (!t_log_)
            return;

        ingreso_parcial_ += credito;
        t_log_->m_ingreso += credito;
        t_log_->m_estatus = "Cobrando...";
        t_log_->m_fecha = DateTime::now_local();

        total_ui = t_log_->m_total;
        rec_ui = ingreso_parcial_;
        cam_ui = (ingreso_parcial_ > t_log_->m_total)
                     ? (ingreso_parcial_ - t_log_->m_total)
                     : 0;
        faltante = (ingreso_parcial_ > t_log_->m_total)
                       ? 0
                       : (t_log_->m_total - ingreso_parcial_);

        if (ingreso_parcial_ >= t_log_->m_total || cancelado_)
        {
            t_log_->m_estatus = "Finalizado";
            estado_cambio_ = transaccion_terminada_ = true;
            terminado = true;
        }
    }

    adw::UiDispatcher::post([this, total_ui, rec_ui, faltante, cam_ui]()
    {
        set_montos(total_ui, rec_ui, faltante, cam_ui);
    });

    log_.update_log(t_log_);

    if (connection_)
    {
        Json response = Json::object();
        response.set("ingreso", rec_ui)
                .set("cambio", cam_ui)
                .set("total", total_ui)
                .set("terminado", terminado)
                .set("status", !terminado ? "En proceso" : "Proceso terminado")
                .set("faltante", faltante);

        connection_->send_text(response.dump());
    }

    if (terminado)
        cv_finalizado_.notify_one();
}

HttpResponse Efectivo::inicia(std::shared_ptr<MLog> t_log, bool is_view_ingreso)
{
    auto db_conf = std::make_unique<Configuracion>();
    auto data = db_conf->get_conf_data(6, 6);
    const std::string logo_path = (!data.empty() && data[0]) ? data[0]->m_valor : "";

    int cambio_previo = 0;
    int64_t total_ini = 0;
    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        estado_cambio_ = transaccion_terminada_ = cancelado_ = cancelacion_total_ = false;
        ingreso_parcial_ = 0;
        t_log_ = std::move(t_log);
        cambio_previo = t_log_->m_cambio;
        total_ini = t_log_->m_total;
    }

    hub_.on_credito().connect([this](const ffi::CashEvent &ev) { on_event_credit(ev); });
    hub_.on_error().connect([this](const std::string &d, const std::string &e) { on_error(d, e); });

    Conf conf;
    conf.habilita_recolector = true;
    conf.auto_acepta_credito = true;
    conf.habilita_salida_credito = true;

    try
    {
        hub_.inicia_for_all(conf);
        hub_.inicia_poll_for_all();
    }
    catch (...)
    {
        hub_.on_credito().clear();
        hub_.on_error().clear();
        throw;
    }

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

    // Margen breve para que el poll activo reciba NoteStacked (0xEB) antes de detenerlo
    std::this_thread::sleep_for(std::chrono::milliseconds(400));

    // Detiene el polling y registra en BD todas las entradas acumuladas en CashHub
    hub_.detiene_poll_for_all(t_log_->m_id);

    if (cancelado_)
    {
        t_log_->m_estatus = "Operación cancelada";
        if (ingreso_parcial_ > 0)
        {
            {
                std::lock_guard<std::mutex> lock(mtx_espera_);
                estado_cambio_ = true;
            }
            hub_.inicia_pago(t_log_->m_id, ingreso_parcial_);
            t_log_->m_cambio = cambio_previo + ingreso_parcial_;
        }
    }
    else
    {
        t_log_->m_estatus = "Completado";
        const int cambio_ronda = (ingreso_parcial_ > t_log_->m_total)
                                     ? (ingreso_parcial_ - t_log_->m_total)
                                     : 0;
        t_log_->m_cambio = cambio_previo + cambio_ronda;

        if (cambio_ronda > 0)
        {
            {
                std::lock_guard<std::mutex> lock(mtx_espera_);
                estado_cambio_ = true;
            }
            hub_.inicia_pago(t_log_->m_id, cambio_ronda);
        }
    }

    log_.update_log(t_log_);
    hub_.detiene_for_all();
    hub_.on_credito().clear();
    hub_.on_error().clear();

    return HttpResponse::ok(Log::json_ticket(t_log_));
}