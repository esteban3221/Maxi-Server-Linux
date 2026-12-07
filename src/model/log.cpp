#include "model/log.hpp"
#include "controller/cloud/cloud.h"

#include <cstdio>
#include <cstdint>
#include <random>
#include <stdexcept>

namespace
{
std::string generar_uuid_v4()
{
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    uint64_t a = rng();
    uint64_t b = rng();

    // RFC 4122 versión 4 y variante 1
    a = (a & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
    b = (b & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;

    char buf[37];
    std::snprintf(
        buf, sizeof(buf),
        "%08x-%04x-%04x-%04x-%012llx",
        static_cast<uint32_t>(a >> 32),
        static_cast<uint16_t>((a >> 16) & 0xFFFF),
        static_cast<uint16_t>(a & 0xFFFF),
        static_cast<uint16_t>(b >> 48),
        static_cast<unsigned long long>(b & 0x0000FFFFFFFFFFFFULL));
    return std::string(buf);
}
} // namespace

Log::Log() = default;
Log::~Log() = default;

const std::shared_ptr<ResultMap> Log::get_corte(int id_user, const std::string &tipo, const std::string &f_ini, const std::string &f_fin)
{
    auto &database = Database::getInstance();
    std::string query = "SELECT * FROM log WHERE ";

    if (tipo == "Todo" || tipo.empty())
        query += "1=1";
    else
        query += "Tipo = '" + tipo + "'";

    if (f_ini.empty() || f_fin.empty())
        query += " AND Fecha >= date('now','localtime')";
    else
        query += " AND Fecha BETWEEN '" + f_ini + "' AND '" + f_fin + "'";

    if (id_user != 0)
        query += " AND IdUser = ?";

    query += " ORDER BY id DESC";

    return (id_user != 0)
               ? database.sqlite3->command(query, id_user)
               : database.sqlite3->command(query);
}

const std::shared_ptr<ResultMap> Log::get_log(const std::string &tipo, const std::string &f_ini, const std::string &f_fin, int paginacion)
{
    auto &database = Database::getInstance();

    std::string query = "SELECT * FROM log WHERE " +
                        (tipo == "Todo" ? std::string("1=1") : "Tipo = '" + tipo + "'") +
                        (f_ini.empty() || f_fin.empty() ? std::string("") : " AND Fecha BETWEEN '" + f_ini + "' AND '" + f_fin + "'") +
                        " ORDER BY id DESC LIMIT 100 OFFSET ?";
    return database.sqlite3->command(query, paginacion);
}

size_t Log::insert_log(const std::shared_ptr<MLog> &list)
{
    const auto &vista_actual = Global::Widget::vista_actual;
    if (CashHub::instance().is_in_process.load() || vista_actual == "3" || vista_actual == "12")
        throw std::runtime_error("POS está en proceso. No se pueden realizar movimientos hasta que se termine la transacción actual.");

    auto &database = Database::getInstance();

    if (list->m_uuid_cloud.empty())
        list->m_uuid_cloud = generar_uuid_v4();

    const std::string fecha_iso = list->m_fecha.format_iso8601();

    database.sqlite3->command(
        "INSERT INTO log (IdUser, Tipo, Descripcion, Metodo, Ingreso, Cambio, Total, Estatus, Fecha, uuid_cloud, sync_status) "
        "VALUES(?,?,?,?,?,?,?,?,?,?,0)",
        list->m_id_user,
        list->m_tipo.c_str(),
        list->m_descripcion.c_str(),
        list->m_metodo.c_str(),
        list->m_ingreso,
        list->m_cambio,
        list->m_total,
        list->m_estatus.c_str(),
        fecha_iso.c_str(),
        list->m_uuid_cloud.c_str());

    auto contenedor_data = database.sqlite3->command("SELECT Id FROM log ORDER BY Id DESC LIMIT 1");
    list->m_id = static_cast<size_t>(std::stoull(contenedor_data->at("Id")[0]));

    Cloud::sincronizar_con_nube_async(list);

    return list->m_id;
}

void Log::update_log(const std::shared_ptr<MLog> &list)
{
    auto &database = Database::getInstance();
    const std::string fecha_iso = list->m_fecha.format_iso8601();

    database.sqlite3->command(
        "UPDATE log SET idUser = ?, Tipo = ?, Ingreso = ?, Metodo = ?, Cambio = ?, Total = ?, Estatus = ?, Fecha = ? WHERE Id = ?",
        list->m_id_user,
        list->m_tipo.c_str(),
        list->m_ingreso,
        list->m_metodo.c_str(),
        list->m_cambio,
        list->m_total,
        list->m_estatus.c_str(),
        fecha_iso.c_str(),
        list->m_id);

    Cloud::sincronizar_con_nube_async(list);
}

std::string Log::json_ticket(const std::shared_ptr<MLog> &t_log)
{
    if (!t_log)
        return R"({"ticket":[]})";

    auto user = std::make_unique<Usuarios>();
    auto u = user->get_usuarios(static_cast<int>(t_log->m_id_user));

    Json item = Json::object();
    item.set("id", t_log->m_id)
        .set("usuario", u ? u->m_usuario : "")
        .set("fecha", t_log->m_fecha.format_iso8601())
        .set("tipo", t_log->m_tipo)
        .set("descripcion", t_log->m_descripcion)
        .set("metodo", t_log->m_metodo)
        .set("total", t_log->m_total)
        .set("cambio", t_log->m_cambio)
        .set("ingreso", t_log->m_ingreso)
        .set("estatus", t_log->m_estatus);

    Json ticket = Json::array();
    ticket.push_back(std::move(item));

    Json data = Json::object();
    data.set("ticket", std::move(ticket));
    return data.dump();
}