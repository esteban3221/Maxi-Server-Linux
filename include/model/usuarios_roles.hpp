#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "coneccion.hpp"
#include "model/roles.hpp"

class MUsuariosRoles
{
public:
    size_t m_id;
    size_t m_id_usuario;
    uint16_t m_id_rol;

    MUsuariosRoles(size_t id, size_t id_usuario, uint16_t id_rol)
        : m_id(id),
          m_id_usuario(id_usuario),
          m_id_rol(id_rol)
    {
    }

    static std::shared_ptr<MUsuariosRoles> create(size_t id, size_t id_usuario, uint16_t id_rol)
    {
        return std::make_shared<MUsuariosRoles>(id, id_usuario, id_rol);
    }
};

class UsuariosRoles
{
public:
    UsuariosRoles();
    ~UsuariosRoles();

    std::vector<std::shared_ptr<MUsuariosRoles>> get_usuario_roles_by_id(size_t id);
    void update_usuario_roles(size_t id, const std::vector<std::shared_ptr<MRoles>> &list_roles);
};