#include "model/usuario_historial.hpp"

UsuarioHistorial::UsuarioHistorial() = default;
UsuarioHistorial::~UsuarioHistorial() = default;

std::vector<std::shared_ptr<MUsuarioHistorial>> UsuarioHistorial::get_usuario_historial()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuarios_historial");

    std::vector<std::shared_ptr<MUsuarioHistorial>> m_list;
    if (!contenedor_data || !contenedor_data->contains("id"))
        return m_list;

    const size_t n = contenedor_data->at("id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MUsuarioHistorial::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[i])),
            static_cast<size_t>(std::stoull(contenedor_data->at("original_id")[i])),
            contenedor_data->at("old_username")[i],
            contenedor_data->at("old_password")[i],
            contenedor_data->at("new_username")[i],
            contenedor_data->at("new_password")[i],
            DateTime::from_string(contenedor_data->at("fecha_modificacion")[i]),
            contenedor_data->at("usuario_operacion")[i],
            contenedor_data->at("tipo_cambio")[i]));
    }

    return m_list;
}