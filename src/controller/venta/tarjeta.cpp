#include "controller/venta/tarjeta.hpp"
#include "shared/json.hpp"

#include <chrono>
#include <iostream>
#include <thread>

Tarjeta::Tarjeta() = default;

cpr::Response Tarjeta::create_order()
{
    auto terminal = OTerminales().obtener_predeterminado();
    if (!terminal)
    {
        Global::System::showNotify(
            "Tarjeta",
            "No se encontró un terminal de pago predeterminado. Por favor, configure un terminal y vuelva a intentar.",
            "dialog-error");
        return {};
    }

    const std::string idempotency_base =
        "ext_ref_" + std::to_string(t_log_->m_id) + "_" + std::to_string(t_log_->m_total);

    Json payment = Json::object();
    payment.set("amount", std::to_string(t_log_->m_total));

    Json payments = Json::array();
    payments.push_back(std::move(payment));

    Json transactions = Json::object();
    transactions.set("payments", std::move(payments));

    Json point = Json::object();
    point.set("terminal_id", terminal->m_id)
         .set("print_on_terminal", "seller_ticket");

    Json payment_method = Json::object();
    payment_method.set("default_type", "credit_card");

    Json config = Json::object();
    config.set("point", std::move(point))
          .set("payment_method", std::move(payment_method));

    Json json_params = Json::object();
    json_params.set("type", "point")
               .set("external_reference", "ext_ref_" + std::to_string(t_log_->m_id))
               .set("expiration_time", "PT10M")
               .set("description", std::to_string(t_log_->m_id) + "_" + std::to_string(t_log_->m_total))
               .set("transactions", std::move(transactions))
               .set("config", std::move(config));

    std::cout << "[INFO] Mercado Pago: Creando orden...\n";
    return cpr::Post(
        cpr::Url{MP_BASE_URL},
        cpr::Header{
            {"Authorization", "Bearer " + terminal->m_access_token},
            {"X-Idempotency-Key", idempotency_base},
            {"Content-Type", "application/json"}},
        cpr::Body{json_params.dump()});
}

cpr::Response Tarjeta::cancel_order(const std::string &order_id)
{
    auto terminal = OTerminales().obtener_predeterminado();
    if (!terminal)
        return {};

    std::cout << "[INFO] Mercado Pago: Cancelando orden " << order_id << "...\n";
    return cpr::Post(
        cpr::Url{std::string(MP_BASE_URL) + "/" + order_id + "/cancel"},
        cpr::Header{
            {"Authorization", "Bearer " + terminal->m_access_token},
            {"Content-Type", "application/json"}});
}

cpr::Response Tarjeta::refund_order(const std::string &order_id, double amount)
{
    std::cout << "[INFO] Mercado Pago: Reembolsando orden " << order_id << " por monto " << amount << "...\n";
    return {};
}

cpr::Response Tarjeta::get_order_status(const std::string &order_id)
{
    auto terminal = OTerminales().obtener_predeterminado();
    if (!terminal)
        return {};

    bool termino = false;
    cpr::Response response;

    while (!termino)
    {
        response = cpr::Get(
            cpr::Url{std::string(MP_BASE_URL) + "/" + order_id},
            cpr::Header{
                {"Authorization", "Bearer " + terminal->m_access_token},
                {"Content-Type", "application/json"}});

        if (response.status_code == 200)
        {
            Json json_response = Json::parse(response.text);
            if (!json_response.is_object())
            {
                std::cerr << "[ERROR] Mercado Pago: Respuesta JSON invalida al consultar orden " << order_id << '\n';
                break;
            }

            pago_actual_->m_estado = json_response.get_string("status");
            pago_actual_->m_estado_detalle = json_response.get_string("status_detail");
            pago_actual_->m_fecha_ult_actualizacion = DateTime::from_string(json_response.get_string("last_updated_date"));
            pago_terminal_.actualizar_estado(order_id, pago_actual_->m_estado, pago_actual_->m_estado_detalle);

            const std::string &st = pago_actual_->m_estado;
            if (st == "processed" || st == "expired" || st == "canceled" ||
                st == "failed" || st == "refunded" || st == "action_required")
            {
                Json payment = json_response["transactions"]["payments"][0];
                if (payment.is_object())
                {
                    pago_actual_->m_tipo = payment["payment_method"].get_string("id");
                    pago_actual_->m_last_four_digits = payment["card"].get_string("last_digits");
                }
                termino = true;
            }
        }
        else
        {
            std::cerr << "[ERROR] Mercado Pago: Error al obtener el estado de la orden " << order_id
                      << "\nCodigo de estado: " << response.status_code
                      << "\nRespuesta: " << response.text << '\n';
            termino = true;
        }

        if (!termino)
            std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return response;
}

void Tarjeta::iniciar(std::shared_ptr<MLog> t_log)
{
    t_log_ = std::move(t_log);
    if (!t_log_)
        return;

    if (t_log_->m_total <= 5)
    {
        Global::System::showNotify(
            "Tarjeta",
            "El monto mínimo para procesar un pago con tarjeta es de $5. Por favor, ajuste el monto e intente nuevamente.",
            "dialog-warning");
        return;
    }

    auto response = create_order();

    if (response.status_code != 201)
    {
        std::cerr << "[ERROR] Mercado Pago: Error al crear la orden para el log " << t_log_->m_id
                  << "\nCodigo de estado: " << response.status_code
                  << "\nRespuesta: " << response.text << '\n';

        Global::System::showNotify(
            "Tarjeta",
            "Error en el pago con tarjeta, no se pudo crear la orden de pago. Por favor, intente nuevamente o contacte al soporte.",
            "dialog-error");
        return;
    }

    Json json_response = Json::parse(response.text);
    if (!json_response.is_object())
        return;

    pago_actual_ = MPagoTarjeta::create(
        0,
        json_response["config"]["point"].get_string("terminal_id"),
        json_response.get_string("id"),
        json_response["transactions"]["payments"][0].get_string("id"),
        "",
        t_log_->m_id,
        t_log_->m_total,
        "card",
        json_response.get_string("status"),
        json_response.get_string("status_detail"),
        "",
        "ext_ref_" + std::to_string(t_log_->m_id) + "_" + std::to_string(t_log_->m_total),
        "",
        "",
        DateTime::from_string(json_response.get_string("created_date")),
        DateTime::now_local(),
        DateTime::from_string(json_response.get_string("last_updated_date")),
        t_log_->m_descripcion,
        "",
        response.text);

    get_order_status(pago_actual_->m_id_order);

    if (pago_actual_->m_estado == "processed")
    {
        t_log_->m_ingreso += t_log_->m_total;
        t_log_->m_estatus = "Completado";
        log_.update_log(t_log_);
        Global::System::showNotify("Tarjeta", "Pago con tarjeta aprobado exitosamente.", "dialog-information");
    }
    else
    {
        t_log_->m_estatus += '\n' + pago_actual_->m_id_order + " - " + pago_actual_->m_estado_detalle;
        Global::System::showNotify(
            "Tarjeta",
            "El pago con tarjeta no se pudo procesar. Por favor, intente nuevamente o contacte al soporte.",
            "dialog-error");
    }

    pago_terminal_.insertar(pago_actual_);

    DetalleMovimiento detalle;
    detalle.insertar_detalle_movimiento(
        t_log_->m_id,
        MDetalleMovimiento::create(
            0,
            t_log_->m_id,
            pago_actual_->m_estado + "|" + pago_actual_->m_tipo + "|**** " + pago_actual_->m_last_four_digits,
            pago_actual_->m_monto,
            1,
            DateTime::now_local()));
}