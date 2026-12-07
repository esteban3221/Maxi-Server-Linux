#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"
#include "shared/datetime.hpp"
#include "controller/session.hpp"

class MLog
{
public:
    size_t m_id;
    size_t m_id_user;
    std::string m_tipo;
    std::string m_descripcion;
    std::string m_metodo;
    int m_ingreso;
    int m_cambio;
    int m_total;
    std::string m_estatus;
    DateTime m_fecha;

    std::string m_uuid_cloud;
    int m_sync_status;

    MLog(size_t id,
         size_t id_user,
         std::string tipo,
         std::string descripcion,
         std::string metodo,
         int ingreso,
         int cambio,
         int total,
         std::string estatus,
         DateTime fecha,
         std::string uuid_cloud = "",
         int sync_status = 0)
        : m_id(id),
          m_id_user(id_user),
          m_tipo(std::move(tipo)),
          m_descripcion(std::move(descripcion)),
          m_metodo(std::move(metodo)),
          m_ingreso(ingreso),
          m_cambio(cambio),
          m_total(total),
          m_estatus(std::move(estatus)),
          m_fecha(fecha),
          m_uuid_cloud(std::move(uuid_cloud)),
          m_sync_status(sync_status)
    {
    }

    static std::shared_ptr<MLog> create(size_t id,
                                        size_t id_user,
                                        std::string tipo,
                                        std::string descripcion,
                                        std::string metodo,
                                        int ingreso,
                                        int cambio,
                                        int total,
                                        std::string estatus,
                                        DateTime fecha,
                                        std::string uuid_cloud = "",
                                        int sync_status = 0)
    {
        return std::make_shared<MLog>(
            id,
            id_user,
            std::move(tipo),
            std::move(descripcion),
            std::move(metodo),
            ingreso,
            cambio,
            total,
            std::move(estatus),
            fecha,
            std::move(uuid_cloud),
            sync_status);
    }
};

class Log
{
public:
    Log();
    ~Log();

    const std::shared_ptr<ResultMap> get_log(const std::string &tipo = "",
                                             const std::string &f_ini = "",
                                             const std::string &f_fin = "",
                                             int paginacion = 0);
    const std::shared_ptr<ResultMap> get_corte(int id_user = 0,
                                               const std::string &tipo = "",
                                               const std::string &f_ini = "",
                                               const std::string &f_fin = "");

    size_t insert_log(const std::shared_ptr<MLog> &list);
    void update_log(const std::shared_ptr<MLog> &list);
    static std::string json_ticket(const std::shared_ptr<MLog> &t_log);
};