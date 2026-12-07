#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"

class MUsuarios
{
public:
    size_t m_id;
    std::string m_usuario;
    std::string m_passsword;

    MUsuarios(size_t id, std::string usuario, std::string password)
        : m_id(id),
          m_usuario(std::move(usuario)),
          m_passsword(std::move(password))
    {
    }

    static std::shared_ptr<MUsuarios> create(size_t id, std::string usuario, std::string password)
    {
        return std::make_shared<MUsuarios>(id, std::move(usuario), std::move(password));
    }
};

class Usuarios
{
public:
    Usuarios();
    ~Usuarios();

    std::vector<std::shared_ptr<MUsuarios>> get_usuarios();
    std::shared_ptr<MUsuarios> get_usuarios(int id);

    /// @brief Verifica si existe un usuario a través de su contraseña
    /// @param passw
    /// @return Par (id, nombre de usuario) si existe, o vacío si no
    std::pair<int, std::string> existe_usuario(const std::string &passw) const;

    size_t insert_usuario(const std::shared_ptr<MUsuarios> &usuario);
    void update_usuario(const std::shared_ptr<MUsuarios> &usuario);
    void delete_usuario(const std::shared_ptr<MUsuarios> &usuario);
};