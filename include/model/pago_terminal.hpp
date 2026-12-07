#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>

#include "coneccion.hpp"
#include "shared/datetime.hpp"

class MPagoTarjeta
{
public:
    size_t m_id;
    std::string m_id_terminal;
    std::string m_id_order;
    std::string m_mp_order_id;
    std::string m_mp_payment_id;
    size_t m_id_log;
    double m_monto;
    std::string m_tipo;
    std::string m_estado;
    std::string m_estado_detalle;
    std::string m_mp_reference_id;
    std::string m_mp_transaction_id;
    std::string m_last_four_digits;
    std::string m_issuer_name;
    DateTime m_fecha_creado;
    DateTime m_fecha_aprobacion;
    DateTime m_fecha_ult_actualizacion;
    std::string m_descripcion;
    std::string m_ultimo_error;
    std::string m_mp_json_response;

    MPagoTarjeta(size_t id,
                 std::string id_terminal,
                 std::string id_order,
                 std::string mp_order_id,
                 std::string mp_payment_id,
                 size_t id_log,
                 double monto,
                 std::string tipo,
                 std::string estado,
                 std::string estado_detalle,
                 std::string mp_reference_id,
                 std::string mp_transaction_id,
                 std::string last_four_digits,
                 std::string issuer_name,
                 DateTime fecha_creado,
                 DateTime fecha_aprobacion,
                 DateTime fecha_ult_actualizacion,
                 std::string descripcion,
                 std::string ultimo_error,
                 std::string mp_json_response)
        : m_id(id),
          m_id_terminal(std::move(id_terminal)),
          m_id_order(std::move(id_order)),
          m_mp_order_id(std::move(mp_order_id)),
          m_mp_payment_id(std::move(mp_payment_id)),
          m_id_log(id_log),
          m_monto(monto),
          m_tipo(std::move(tipo)),
          m_estado(std::move(estado)),
          m_estado_detalle(std::move(estado_detalle)),
          m_mp_reference_id(std::move(mp_reference_id)),
          m_mp_transaction_id(std::move(mp_transaction_id)),
          m_last_four_digits(std::move(last_four_digits)),
          m_issuer_name(std::move(issuer_name)),
          m_fecha_creado(fecha_creado),
          m_fecha_aprobacion(fecha_aprobacion),
          m_fecha_ult_actualizacion(fecha_ult_actualizacion),
          m_descripcion(std::move(descripcion)),
          m_ultimo_error(std::move(ultimo_error)),
          m_mp_json_response(std::move(mp_json_response))
    {
    }

    static std::shared_ptr<MPagoTarjeta> create(size_t id,
                                                std::string id_terminal,
                                                std::string id_order,
                                                std::string mp_order_id,
                                                std::string mp_payment_id,
                                                size_t id_log,
                                                double monto,
                                                std::string tipo,
                                                std::string estado,
                                                std::string estado_detalle,
                                                std::string mp_reference_id,
                                                std::string mp_transaction_id,
                                                std::string last_four_digits,
                                                std::string issuer_name,
                                                DateTime fecha_creado,
                                                DateTime fecha_aprobacion,
                                                DateTime fecha_ult_actualizacion,
                                                std::string descripcion,
                                                std::string ultimo_error,
                                                std::string mp_json_response)
    {
        return std::make_shared<MPagoTarjeta>(
            id,
            std::move(id_terminal),
            std::move(id_order),
            std::move(mp_order_id),
            std::move(mp_payment_id),
            id_log,
            monto,
            std::move(tipo),
            std::move(estado),
            std::move(estado_detalle),
            std::move(mp_reference_id),
            std::move(mp_transaction_id),
            std::move(last_four_digits),
            std::move(issuer_name),
            fecha_creado,
            fecha_aprobacion,
            fecha_ult_actualizacion,
            std::move(descripcion),
            std::move(ultimo_error),
            std::move(mp_json_response));
    }
};

class OPagoTarjeta
{
public:
    OPagoTarjeta();
    ~OPagoTarjeta();

    void insertar(const std::shared_ptr<MPagoTarjeta> &pago);
    void actualizar_estado(const std::string &id_order, const std::string &nuevo_estado, const std::string &detalle);
    void vincular_pago_mp(const std::string &id_order, const std::string &mp_payment_id);

    std::shared_ptr<MPagoTarjeta> get_by_id_order(const std::string &id_order);
    std::shared_ptr<MPagoTarjeta> get_by_mp_order_id(const std::string &mp_order_id);
};