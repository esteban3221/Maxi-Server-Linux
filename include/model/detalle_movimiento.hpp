#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <crow.h>

#include "coneccion.hpp"
#include "shared/datetime.hpp"
#include "model/level_cash.hpp"
#include "essp_driver/src/lib.rs.h"

class MDetalleMovimiento
{
public:
    uint32_t m_id;
    uint32_t m_id_log;
    std::string m_tipo_movimiento;
    uint32_t m_denominacion;
    uint32_t m_cantidad;
    DateTime m_creado_en;

    MDetalleMovimiento(
        uint32_t id,
        uint32_t id_log,
        std::string tipo_movimiento,
        uint32_t denominacion,
        uint32_t cantidad,
        DateTime creado_en = DateTime::now_local())
        : m_id(id),
          m_id_log(id_log),
          m_tipo_movimiento(std::move(tipo_movimiento)),
          m_denominacion(denominacion),
          m_cantidad(cantidad),
          m_creado_en(creado_en)
    {
    }

    static std::shared_ptr<MDetalleMovimiento> create(
        uint32_t id,
        uint32_t id_log,
        std::string tipo_movimiento,
        uint32_t denominacion,
        uint32_t cantidad,
        DateTime creado_en = DateTime::now_local())
    {
        return std::make_shared<MDetalleMovimiento>(
            id, id_log, std::move(tipo_movimiento), denominacion, cantidad, creado_en);
    }
};

class DetalleMovimiento
{
public:
    DetalleMovimiento() = default;
    ~DetalleMovimiento() = default;

    void insertar_detalle_movimiento(uint32_t id_log, const std::shared_ptr<MDetalleMovimiento> &detalle);
    const std::shared_ptr<ResultMap> get_detalle_movimiento(uint32_t id_log);

    void registrar_entradas(
        uint32_t id_log,
        const std::map<uint32_t, uint32_t> &entradas_por_denom);

    void registrar_diferencias(
        size_t t_id,
        const std::vector<ffi::DenomLevel> &inicial,
        const std::vector<ffi::DenomLevel> &final_,
        bool solo_salidas = false);
};