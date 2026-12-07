#include "model/terminales.hpp"

namespace
{
std::shared_ptr<MTerminales> map_first_terminal(const std::shared_ptr<ResultMap> &data)
{
    if (!data || !data->contains("id") || data->at("id").empty())
        return nullptr;

    return MTerminales::create(
        data->at("id")[0],
        data->at("tipo")[0],
        data->at("alias")[0],
        data->at("modo")[0],
        data->at("acces_token")[0],
        std::stoi(data->at("predeterminado")[0]) == 1,
        data->at("descripcion")[0],
        DateTime::from_string(data->at("fecha_creado")[0]));
}
} // namespace

OTerminales::OTerminales() = default;
OTerminales::~OTerminales() = default;

void OTerminales::inserta(const std::shared_ptr<MTerminales> &terminal)
{
    auto &database = Database::getInstance();
    const std::string fecha_iso = terminal->m_fecha_creado.format_iso8601();

    database.sqlite3->command(
        "INSERT INTO terminales_pago (id, tipo, alias, modo, acces_token, predeterminado, descripcion, fecha_creado) VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
        terminal->m_id.c_str(),
        terminal->m_tipo.c_str(),
        terminal->m_alias.c_str(),
        terminal->m_modo.c_str(),
        terminal->m_access_token.c_str(),
        terminal->m_predeterminado ? 1 : 0,
        terminal->m_descripcion.c_str(),
        fecha_iso.c_str());
}

void OTerminales::edita(const std::shared_ptr<MTerminales> &terminal)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE terminales_pago SET tipo = ?, alias = ?, modo = ?, predeterminado = ?, descripcion = ? WHERE Id = ?",
        terminal->m_tipo.c_str(),
        terminal->m_alias.c_str(),
        terminal->m_modo.c_str(),
        terminal->m_predeterminado ? 1 : 0,
        terminal->m_descripcion.c_str(),
        terminal->m_id.c_str());
}

void OTerminales::elimina(const std::string &id)
{
    auto &database = Database::getInstance();
    database.sqlite3->command("DELETE FROM terminales_pago WHERE Id = ?", id.c_str());
}

std::shared_ptr<MTerminales> OTerminales::get_by_id(const std::string &id)
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM terminales_pago WHERE Id = ?", id.c_str());
    return map_first_terminal(contenedor_data);
}

std::shared_ptr<ResultMap> OTerminales::get_all()
{
    auto &database = Database::getInstance();
    return database.sqlite3->command("SELECT * FROM terminales_pago");
}

void OTerminales::predetermina(const std::string &id)
{
    auto &database = Database::getInstance();
    database.sqlite3->command("UPDATE terminales_pago SET predeterminado = 0");
    database.sqlite3->command("UPDATE terminales_pago SET predeterminado = 1 WHERE id = ?", id.c_str());
}

std::shared_ptr<MTerminales> OTerminales::obtener_predeterminado()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM terminales_pago WHERE predeterminado = 1");
    return map_first_terminal(contenedor_data);
}