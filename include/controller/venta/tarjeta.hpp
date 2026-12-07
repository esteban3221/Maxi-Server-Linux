#pragma once

#include "model/detalle_movimiento.hpp"
#include "model/log.hpp"
#include "model/pago_terminal.hpp"
#include "model/terminales.hpp"
#include "shared/global.hpp"

#include <cpr/cpr.h>
#include <memory>
#include <string>

class Tarjeta
{
public:
    Tarjeta();
    ~Tarjeta() = default;

    cpr::Response create_order();
    cpr::Response cancel_order(const std::string &order_id);
    cpr::Response refund_order(const std::string &order_id, double amount = 0.0);
    cpr::Response get_order_status(const std::string &order_id);

    void iniciar(std::shared_ptr<MLog> t_log);

private:
    static constexpr const char *MP_BASE_URL = "https://api.mercadopago.com/v1/orders";

    std::shared_ptr<MLog> t_log_;
    Log log_;
    OPagoTarjeta pago_terminal_;
    std::shared_ptr<MPagoTarjeta> pago_actual_;
};