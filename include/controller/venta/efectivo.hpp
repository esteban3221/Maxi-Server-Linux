#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>

#include "controller/config/impresora.hpp"
#include "controller/pago.hpp"
#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/detalle_movimiento.hpp"
#include "model/log.hpp"
#include "shared/global.hpp"
#include "view/base.venta_pago.hpp"

class Efectivo final : public BVentaPago
{
public:
    Efectivo(adw::Widget &parent, IHttpServer &server);
    ~Efectivo() override;

    HttpResponse inicia(std::shared_ptr<MLog> t_log, bool is_view_ingreso);
    HttpResponse deten(const HttpRequest &req);

    bool is_cancelacion_total() const noexcept { return cancelacion_total_; }

private:
    void on_btn_retry_click() override;
    void on_btn_cancel_click() override;

    void on_event_credit(const ffi::CashEvent &ev);
    void on_error(const std::string &device, const std::string &error);

    void on_wb_socket_open(IWebSocketConnection &conn);
    void on_wb_socket_close(IWebSocketConnection &conn, const std::string &reason, uint16_t code);
    void on_wb_socket_message(IWebSocketConnection &conn, const std::string &data, bool is_binary);

    CashHub &hub_ = CashHub::instance();
    Log log_;
    std::shared_ptr<MLog> t_log_;

    bool cancelado_ = false;
    bool cancelacion_total_ = false;
    bool estado_cambio_ = false;
    bool transaccion_terminada_ = false;
    int ingreso_parcial_ = 0;

    std::condition_variable cv_finalizado_;
    std::mutex mtx_espera_;

    IWebSocketConnection *connection_ = nullptr;
};