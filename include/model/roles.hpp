#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"

class MRoles
{
public:
    size_t m_id;
    std::string m_rol;

    MRoles(size_t id, std::string rol)
        : m_id(id),
          m_rol(std::move(rol))
    {
    }

    static std::shared_ptr<MRoles> create(size_t id, std::string rol)
    {
        return std::make_shared<MRoles>(id, std::move(rol));
    }
};

class Rol
{
public:
    Rol();
    ~Rol();

    std::vector<std::shared_ptr<MRoles>> get_roles();
};