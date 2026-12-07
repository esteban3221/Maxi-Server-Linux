#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"
#include "shared/datetime.hpp"

class MUsuarioHistorial
{
public:
    size_t m_id;
    size_t m_original_id;
    std::string m_old_username;
    std::string m_old_password;
    std::string m_new_username;
    std::string m_new_password;
    DateTime m_fecha_modificacion;
    std::string m_usuario_operacion;
    std::string m_tipo_cambio;

    MUsuarioHistorial(size_t id,
                      size_t original_id,
                      std::string old_username,
                      std::string old_password,
                      std::string new_username,
                      std::string new_password,
                      DateTime fecha_modificacion,
                      std::string usuario_operacion,
                      std::string tipo_cambio)
        : m_id(id),
          m_original_id(original_id),
          m_old_username(std::move(old_username)),
          m_old_password(std::move(old_password)),
          m_new_username(std::move(new_username)),
          m_new_password(std::move(new_password)),
          m_fecha_modificacion(fecha_modificacion),
          m_usuario_operacion(std::move(usuario_operacion)),
          m_tipo_cambio(std::move(tipo_cambio))
    {
    }

    static std::shared_ptr<MUsuarioHistorial> create(
        size_t id,
        size_t original_id,
        std::string old_username,
        std::string old_password,
        std::string new_username,
        std::string new_password,
        DateTime fecha_modificacion,
        std::string usuario_operacion,
        std::string tipo_cambio)
    {
        return std::make_shared<MUsuarioHistorial>(
            id,
            original_id,
            std::move(old_username),
            std::move(old_password),
            std::move(new_username),
            std::move(new_password),
            fecha_modificacion,
            std::move(usuario_operacion),
            std::move(tipo_cambio));
    }
};

class UsuarioHistorial
{
public:
    UsuarioHistorial();
    ~UsuarioHistorial();

    std::vector<std::shared_ptr<MUsuarioHistorial>> get_usuario_historial();
};