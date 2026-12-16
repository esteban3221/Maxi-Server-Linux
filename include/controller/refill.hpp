#pragma once

#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "controller/config/impresora.hpp"
#include "core/hub_cash.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/level_cash.hpp"
#include "model/log.hpp"
#include "shared/json.hpp"
#include "view/refill.hpp"

class Refill final : public VRefill
{
public:
    Refill(adw::Widget &parent, IHttpServer &server);
    ~Refill() override = default;

    void on_show();

private:
    void on_credit(const ffi::CashEvent &ev);
    void on_error(const std::string &device, const std::string &error);

    void deten();
    void reset_log(const Json &param);
    void on_cancela_retirada();
    void refresca_totales_ui();
    void actualizar_inhibiciones_billetes(const std::string &device_id);

    void on_wb_socket_open(IWebSocketConnection &conn);
    void on_wb_socket_close(IWebSocketConnection &conn, const std::string &reason, uint16_t code);
    void on_wb_socket_message(IWebSocketConnection &conn, const std::string &data, bool is_binary);
    void envia_mensaje_wb(const std::string &device, const std::shared_ptr<MLevelCash> &item);

    HttpResponse inicia(const HttpRequest &req);
    HttpResponse deten_remoto(const HttpRequest &req);
    HttpResponse update_imovilidad(const HttpRequest &req);
    HttpResponse transpaso(const HttpRequest &req);
    HttpResponse retirada(const HttpRequest &req);

    CashHub &hub_ = CashHub::instance();
    Log log_;
    std::shared_ptr<MLog> t_log_;
    bool cancelado_ = false;
    bool transaccion_terminada_ = false;
    size_t cashbox_level_ = 0;

    std::mutex mtx_data_;
    std::vector<std::shared_ptr<MLevelCash>> monedas_;
    std::vector<std::shared_ptr<MLevelCash>> billetes_;

    std::condition_variable cv_finalizado_;
    std::mutex mtx_espera_;
    IWebSocketConnection *conn_ = nullptr;

    std::vector<ffi::RouteRule> construir_rutas_operacion();
};