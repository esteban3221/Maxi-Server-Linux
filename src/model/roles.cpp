#include "model/roles.hpp"

Rol::Rol() = default;
Rol::~Rol() = default;

std::vector<std::shared_ptr<MRoles>> Rol::get_roles()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM roles");

    std::vector<std::shared_ptr<MRoles>> m_list;
    const size_t n = contenedor_data->at("id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MRoles::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[i])),
            contenedor_data->at("roles")[i]));
    }

    return m_list;
}