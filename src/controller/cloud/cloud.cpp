#include "controller/cloud/cloud.h"
#include "shared/json.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <random>
#include <thread>

namespace
{
std::string generar_uuid_v4()
{
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    uint64_t a = rng();
    uint64_t b = rng();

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

Cloud::Cloud()
{
    poll_status_pair.store(false);
}

Cloud::~Cloud() = default;

Json Cloud::json_cloud(const std::shared_ptr<MLog> &t_log, const std::string &device_uuid)
{
    (void)device_uuid;
    Json data = Json::object();

    if (!t_log)
        return data;

    Json log_data = Json::object();
    log_data.set("uuidCloud", t_log->m_uuid_cloud)
            .set("localId", t_log->m_id)
            .set("idUserLocal", t_log->m_id_user)
            .set("tipo", t_log->m_tipo)
            .set("descripcion", t_log->m_descripcion)
            .set("ingreso", t_log->m_ingreso)
            .set("cambio", t_log->m_cambio)
            .set("total", t_log->m_total)
            .set("estatus", t_log->m_estatus)
            .set("fecha", t_log->m_fecha.format_iso8601());

    data.set("logData", std::move(log_data));
    return data;
}

const std::shared_ptr<ResultMap> Cloud::get_logs_pendientes_sincronizar(int limite)
{
    auto &database = Database::getInstance();
    std::string query = "SELECT * FROM log WHERE sync_status = 0 ORDER BY Id ASC LIMIT ?";
    return database.sqlite3->command(query, limite);
}

void Cloud::marcar_como_sincronizado(size_t id_log, const std::string &uuid_cloud)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE log SET sync_status = 1, uuid_cloud = ? WHERE Id = ?",
        uuid_cloud.c_str(),
        id_log);
}

void Cloud::sincronizar_con_nube_async(const std::shared_ptr<MLog> &t_log)
{
    if (!t_log)
        return;

    auto &database = Database::getInstance();

    auto config_url = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 101");
    auto config_key = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 102");
    auto config_uuid = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 103");

    if (!config_url || !config_url->contains("valor") || config_url->at("valor").empty() ||
        !config_key || !config_key->contains("valor") || config_key->at("valor").empty() ||
        !config_uuid || !config_uuid->contains("valor") || config_uuid->at("valor").empty())
    {
        return;
    }

    std::string server_url = config_url->at("valor")[0];
    std::string api_key = config_key->at("valor")[0];
    std::string device_uuid = config_uuid->at("valor")[0];

    if (server_url.empty() || api_key.empty())
        return;

    Json payload = json_cloud(t_log, device_uuid);

    auto request_async = cpr::PostAsync(
        cpr::Url{server_url + "/api/logs"},
        cpr::Header{
            {"Content-Type", "application/json"},
            {"x-api-key", api_key}},
        cpr::Body{payload.dump()},
        cpr::Timeout{3000});

    std::thread([async = std::move(request_async), id = t_log->m_id, uuid = t_log->m_uuid_cloud]() mutable
    {
        auto r = async.get();
        if (r.status_code == 200 || r.status_code == 201)
            Cloud::marcar_como_sincronizado(id, uuid);
    }).detach();
}

bool iniciar_vinculacion_qr(const std::string &server_url, std::function<void(std::string, std::string)> on_qr_ready)
{
    auto &database = Database::getInstance();

    auto config_key = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 102");
    if (config_key && config_key->contains("valor") && !config_key->at("valor").empty() && !config_key->at("valor")[0].empty())
    {
        std::cout << "[INFO] El cajero ya se encuentra vinculado.\n";
        return true;
    }

    auto config_uuid = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 103");
    std::string device_uuid;

    if (config_uuid && config_uuid->contains("valor") && !config_uuid->at("valor").empty() && !config_uuid->at("valor")[0].empty())
    {
        device_uuid = config_uuid->at("valor")[0];
    }
    else
    {
        device_uuid = "CAJERO-" + generar_uuid_v4();
        database.sqlite3->command("UPDATE configuracion SET valor = ? WHERE id = 103", device_uuid.c_str());
    }

    Json payload = Json::object();
    payload.set("uuid", device_uuid);

    auto response = cpr::Post(
        cpr::Url{server_url + "/api/devices/init-pair"},
        cpr::Header{{"Content-Type", "application/json"}},
        cpr::Body{payload.dump()},
        cpr::Timeout{5000});

    if (response.status_code != 200 && response.status_code != 201)
    {
        std::cerr << "[WARN] Error al iniciar vinculacion (" << response.status_code << "): " << response.text << '\n';
        return false;
    }

    Json json_res = Json::parse(response.text);
    if (!json_res.is_object())
    {
        std::cerr << "[WARN] Respuesta JSON invalida en init-pair.\n";
        return false;
    }

    std::string local_pairing_code = json_res.get_string("pairingCode");
    std::string local_qr_url = json_res.get_string("qrUrl");

    {
        std::lock_guard<std::mutex> lock(Cloud::cloud_mutex);
        Cloud::pairing_code = local_pairing_code;
        Cloud::qr_url = local_qr_url;
    }

    std::cout << "\n=======================================================\n"
              << " CODIGO DE VINCULACION: " << local_pairing_code << "\n"
              << " Escanea o ingresa este enlace en el Dashboard Web:\n"
              << " " << local_qr_url << "\n"
              << "=======================================================\n"
              << std::endl;

    if (on_qr_ready)
        on_qr_ready(local_qr_url, local_pairing_code);

    std::cout << "[INFO] Esperando confirmacion desde la Web...\n";
    while (Cloud::poll_status_pair.load())
    {
        for (int i = 0; i < 30; ++i)
        {
            if (!Cloud::poll_status_pair.load())
                return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        if (!Cloud::poll_status_pair.load())
            return false;

        auto poll_res = cpr::Get(
            cpr::Url{server_url + "/api/devices/pair-status/" + local_pairing_code},
            cpr::Timeout{3000});

        if (poll_res.status_code == 200)
        {
            Json poll_json = Json::parse(poll_res.text);
            if (!poll_json.is_object())
                continue;

            std::string status = poll_json.get_string("status");

            if (status == "CLAIMED")
            {
                std::string api_key = poll_json.get_string("apiKey");

                database.sqlite3->command("UPDATE configuracion SET valor = ? WHERE id = 101", server_url.c_str());
                database.sqlite3->command("UPDATE configuracion SET valor = ? WHERE id = 102", api_key.c_str());

                std::cout << "[INFO] Dispositivo vinculado con exito desde la Web.\n";
                return true;
            }
            else if (status == "EXPIRED")
            {
                std::cerr << "[WARN] El codigo expiro. Reiniciando vinculacion...\n";
                return iniciar_vinculacion_qr(server_url, on_qr_ready);
            }
        }
    }

    return false;
}