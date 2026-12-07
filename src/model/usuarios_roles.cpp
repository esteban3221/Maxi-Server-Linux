#include "model/usuarios_roles.hpp"

UsuariosRoles::UsuariosRoles() = default;
UsuariosRoles::~UsuariosRoles() = default;

std::vector<std::shared_ptr<MUsuariosRoles>> UsuariosRoles::get_usuario_roles_by_id(size_t id)
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuario_roles WHERE id_usuario = ?", id);

    std::vector<std::shared_ptr<MUsuariosRoles>> m_list;
    if (!contenedor_data || contenedor_data->empty() || !contenedor_data->contains("id"))
        return m_list;

    const size_t n = contenedor_data->at("id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MUsuariosRoles::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[i])),
            static_cast<size_t>(std::stoull(contenedor_data->at("id_usuario")[i])),
            static_cast<uint16_t>(std::stoul(contenedor_data->at("id_rol")[i]))));
    }

    return m_list;
}

void UsuariosRoles::update_usuario_roles(size_t id, const std::vector<std::shared_ptr<MRoles>> &list_roles)
{
    auto &database = Database::getInstance();
    database.sqlite3->command("DELETE FROM usuario_roles WHERE id_usuario = ?", id);

    for (const auto &item : list_roles)
    {
        if (!item) continue;
        database.sqlite3->command(
            "INSERT INTO usuario_roles VALUES(null,?,?)",
            id,
            item->m_id);
    }
}