#include "model/pago_pendiente.hpp"

PagoPendiente::PagoPendiente() = default;
PagoPendiente::~PagoPendiente() = default;

std::vector<std::shared_ptr<MPagoPendiente>> PagoPendiente::get_log_historial()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM pagoPendiente");

    std::vector<std::shared_ptr<MPagoPendiente>> m_list;
    const size_t n = contenedor_data->at("Id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MPagoPendiente::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("Id")[i])),
            std::stoi(contenedor_data->at("IdLog")[i]),
            std::stoi(contenedor_data->at("Remanente")[i]),
            contenedor_data->at("Estatus")[i]));
    }

    return m_list;
}

void PagoPendiente::update_log_historial(const std::shared_ptr<MPagoPendiente> &list)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE pagoPendiente SET IdLog = ?, Remanente = ?, Estatus = ? WHERE Id = ?",
        list->m_id_log,
        list->m_remanente,
        list->m_status.c_str(),
        list->m_id);
}