#include "model/log_historial.hpp"

LogHistorial::LogHistorial() = default;
LogHistorial::~LogHistorial() = default;

std::vector<std::shared_ptr<MLogHistorial>> LogHistorial::get_log_historial()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM log_historial");

    std::vector<std::shared_ptr<MLogHistorial>> m_list;
    const size_t n = contenedor_data->at("id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MLogHistorial::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[i])),
            std::stoi(contenedor_data->at("original_id")[i]),
            std::stoi(contenedor_data->at("old_id_user")[i]),
            contenedor_data->at("old_tipo")[i],
            std::stoi(contenedor_data->at("old_ingreso")[i]),
            std::stoi(contenedor_data->at("old_cambio")[i]),
            std::stoi(contenedor_data->at("old_total")[i]),
            contenedor_data->at("old_status")[i],
            DateTime::from_string(contenedor_data->at("old_fecha")[i]),

            static_cast<size_t>(std::stoull(contenedor_data->at("new_id_user")[i])),
            contenedor_data->at("new_tipo")[i],
            std::stoi(contenedor_data->at("new_ingreso")[i]),
            std::stoi(contenedor_data->at("new_cambio")[i]),
            std::stoi(contenedor_data->at("new_total")[i]),
            contenedor_data->at("new_status")[i],
            DateTime::from_string(contenedor_data->at("new_fecha")[i]),

            DateTime::from_string(contenedor_data->at("fecha_modificacion")[i]),
            contenedor_data->at("usuario_operacion")[i],
            contenedor_data->at("tipo_cambio")[i]));
    }

    return m_list;
}

void LogHistorial::insert_log_historial(const std::shared_ptr<MLogHistorial> &list)
{
    auto &database = Database::getInstance();
    const std::string old_fecha = list->m_old_fecha.format_iso8601();
    const std::string new_fecha = list->m_new_fecha.format_iso8601();
    const std::string fecha_mod = list->m_fecha_modificacion.format_iso8601();

    database.sqlite3->command(
        "INSERT INTO log_historial VALUES(null, ?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
        list->m_original_id,

        list->m_old_id_user,
        list->m_old_tipo.c_str(),
        list->m_old_ingreso,
        list->m_old_cambio,
        list->m_old_total,
        list->m_old_estatus.c_str(),
        old_fecha.c_str(),

        list->m_new_id_user,
        list->m_new_tipo.c_str(),
        list->m_new_ingreso,
        list->m_new_cambio,
        list->m_new_total,
        list->m_new_estatus.c_str(),
        new_fecha.c_str(),

        fecha_mod.c_str(),
        list->m_usuario_operacion.c_str(),
        list->m_tipo_cambio.c_str());
}