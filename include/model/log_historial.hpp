#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"
#include "shared/datetime.hpp"

class MLogHistorial
{
public:
    size_t m_id;
    int m_original_id;
    int m_old_id_user;
    std::string m_old_tipo;
    int m_old_ingreso;
    int m_old_cambio;
    int m_old_total;
    std::string m_old_estatus;
    DateTime m_old_fecha;
    size_t m_new_id_user;
    std::string m_new_tipo;
    int m_new_ingreso;
    int m_new_cambio;
    int m_new_total;
    std::string m_new_estatus;
    DateTime m_new_fecha;
    DateTime m_fecha_modificacion;
    std::string m_usuario_operacion;
    std::string m_tipo_cambio;

    MLogHistorial(size_t id,
                  int original_id,
                  int old_id_user,
                  std::string old_tipo,
                  int old_ingreso,
                  int old_cambio,
                  int old_total,
                  std::string old_estatus,
                  DateTime old_fecha,
                  size_t new_id_user,
                  std::string new_tipo,
                  int new_ingreso,
                  int new_cambio,
                  int new_total,
                  std::string new_estatus,
                  DateTime new_fecha,
                  DateTime fecha_modificacion,
                  std::string usuario_operacion,
                  std::string tipo_cambio)
        : m_id(id),
          m_original_id(original_id),
          m_old_id_user(old_id_user),
          m_old_tipo(std::move(old_tipo)),
          m_old_ingreso(old_ingreso),
          m_old_cambio(old_cambio),
          m_old_total(old_total),
          m_old_estatus(std::move(old_estatus)),
          m_old_fecha(old_fecha),
          m_new_id_user(new_id_user),
          m_new_tipo(std::move(new_tipo)),
          m_new_ingreso(new_ingreso),
          m_new_cambio(new_cambio),
          m_new_total(new_total),
          m_new_estatus(std::move(new_estatus)),
          m_new_fecha(new_fecha),
          m_fecha_modificacion(fecha_modificacion),
          m_usuario_operacion(std::move(usuario_operacion)),
          m_tipo_cambio(std::move(tipo_cambio))
    {
    }

    static std::shared_ptr<MLogHistorial> create(size_t id,
                                                 int original_id,
                                                 int old_id_user,
                                                 std::string old_tipo,
                                                 int old_ingreso,
                                                 int old_cambio,
                                                 int old_total,
                                                 std::string old_estatus,
                                                 DateTime old_fecha,
                                                 size_t new_id_user,
                                                 std::string new_tipo,
                                                 int new_ingreso,
                                                 int new_cambio,
                                                 int new_total,
                                                 std::string new_estatus,
                                                 DateTime new_fecha,
                                                 DateTime fecha_modificacion,
                                                 std::string usuario_operacion,
                                                 std::string tipo_cambio)
    {
        return std::make_shared<MLogHistorial>(
            id,
            original_id,
            old_id_user,
            std::move(old_tipo),
            old_ingreso,
            old_cambio,
            old_total,
            std::move(old_estatus),
            old_fecha,
            new_id_user,
            std::move(new_tipo),
            new_ingreso,
            new_cambio,
            new_total,
            std::move(new_estatus),
            new_fecha,
            fecha_modificacion,
            std::move(usuario_operacion),
            std::move(tipo_cambio));
    }
};

class LogHistorial
{
public:
    LogHistorial();
    ~LogHistorial();

    std::vector<std::shared_ptr<MLogHistorial>> get_log_historial();
    void insert_log_historial(const std::shared_ptr<MLogHistorial> &log_historial);
};