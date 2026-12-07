#pragma once

#include <memory>
#include <string>
#include <utility>

#include "coneccion.hpp"
#include "shared/datetime.hpp"

class MTerminales
{
public:
    std::string m_id;
    std::string m_tipo;
    std::string m_alias;
    std::string m_modo;
    std::string m_access_token;
    bool m_predeterminado;
    std::string m_descripcion;
    DateTime m_fecha_creado;

    MTerminales(std::string id,
                std::string tipo,
                std::string alias,
                std::string modo,
                std::string access_token,
                bool predeterminado,
                std::string descripcion,
                DateTime fecha_creado)
        : m_id(std::move(id)),
          m_tipo(std::move(tipo)),
          m_alias(std::move(alias)),
          m_modo(std::move(modo)),
          m_access_token(std::move(access_token)),
          m_predeterminado(predeterminado),
          m_descripcion(std::move(descripcion)),
          m_fecha_creado(fecha_creado)
    {
    }

    static std::shared_ptr<MTerminales> create(std::string id,
                                               std::string tipo,
                                               std::string alias,
                                               std::string modo,
                                               std::string access_token,
                                               bool predeterminado,
                                               std::string descripcion,
                                               DateTime fecha_creado)
    {
        return std::make_shared<MTerminales>(
            std::move(id),
            std::move(tipo),
            std::move(alias),
            std::move(modo),
            std::move(access_token),
            predeterminado,
            std::move(descripcion),
            fecha_creado);
    }
};

class OTerminales
{
public:
    OTerminales();
    ~OTerminales();

    void inserta(const std::shared_ptr<MTerminales> &terminal);
    void edita(const std::shared_ptr<MTerminales> &terminal);
    void elimina(const std::string &id);
    void predetermina(const std::string &id);

    std::shared_ptr<MTerminales> get_by_id(const std::string &id);
    std::shared_ptr<ResultMap> get_all();
    std::shared_ptr<MTerminales> obtener_predeterminado();
};