#include "model/configuracion.hpp"

Configuracion::Configuracion() = default;
Configuracion::~Configuracion() = default;

std::vector<std::shared_ptr<MConfiguracion>> Configuracion::get_conf_data(int inicio, int fin)
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command(
        "SELECT * FROM configuracion WHERE id BETWEEN ? AND ? ORDER BY id ASC", inicio, fin);

    std::vector<std::shared_ptr<MConfiguracion>> m_list;
    const size_t n = contenedor_data->at("valor").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MConfiguracion::create(
            static_cast<uint32_t>(std::stoul(contenedor_data->at("id")[i])),
            contenedor_data->at("descripcion")[i],
            contenedor_data->at("valor")[i]));
    }

    return m_list;
}

void Configuracion::update_conf(const std::shared_ptr<MConfiguracion> &conf)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE configuracion SET descripcion = ?, valor = ? WHERE id = ?",
        conf->m_descripcion.c_str(),
        conf->m_valor.c_str(),
        conf->m_id);
}