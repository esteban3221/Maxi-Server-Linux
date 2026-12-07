#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"

class MConfiguracion
{
public:
    uint32_t m_id;
    std::string m_descripcion;
    std::string m_valor;

    MConfiguracion(uint32_t id, std::string descripcion, std::string valor)
        : m_id(id),
          m_descripcion(std::move(descripcion)),
          m_valor(std::move(valor))
    {
    }

    static std::shared_ptr<MConfiguracion> create(uint32_t id, std::string descripcion, std::string valor)
    {
        return std::make_shared<MConfiguracion>(id, std::move(descripcion), std::move(valor));
    }
};

class Configuracion
{
public:
    Configuracion();
    ~Configuracion();

    std::vector<std::shared_ptr<MConfiguracion>> get_conf_data(int inicio, int fin);
    void update_conf(const std::shared_ptr<MConfiguracion> &conf);
};