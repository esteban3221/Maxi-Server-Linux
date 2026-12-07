#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <string>

#include "controller/config/impresora.hpp"
#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/detalle_movimiento.hpp"
#include "model/log.hpp"
#include "shared/global.hpp"
#include "shared/json.hpp"
#include "view/base.venta_pago.hpp"

class Pago final : public BVentaPago
{
public:
    Pago(adw::Widget &parent, IHttpServer &server);
    ~Pago() override;

private:
    void on_btn_retry_click() override;
    void on_btn_cancel_click() override;
    void on_error(const std::string &device, const std::string &error);
    void on_credit(const ffi::CashEvent &ev);

    HttpResponse inicia(const HttpRequest &req);
    HttpResponse inicia_manual(const HttpRequest &req);
    HttpResponse inicia_cambio(const HttpRequest &req);
    HttpResponse inicia_cambio_manual(const HttpRequest &req);
    HttpResponse termina_cambio_manual(const HttpRequest &req);
    HttpResponse cancelar_cambio_manual(const HttpRequest &req);

    void reset_log(const Json &param, const std::string &type);

    CashHub &hub_ = CashHub::instance();
    Log log_;
    std::shared_ptr<MLog> t_log_;
    std::condition_variable cv_finalizado_;
    std::mutex mtx_espera_;
    bool transaccion_terminada_ = false;
};