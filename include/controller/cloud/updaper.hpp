#pragma once

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <tuple>

#ifndef ESP_PLATFORM
#include <limits.h>
#include <unistd.h>
#endif

#include <cpr/cpr.h>
#include <crow.h>

#include "coneccion.hpp"
#include "config/version.hpp"
#include "shared/global.hpp"

inline void checkAndApplyUpdate()
{
#ifdef ESP_PLATFORM
    // En ESP32-P4 las actualizaciones se gestionan vía ESP-IDF OTA
    return;
#else
    auto &database = Database::getInstance();
    auto result = database.sqlite3->command("SELECT valor FROM configuracion WHERE id = 101 OR id = 105 ORDER BY id ASC");
    if (!result || !result->contains("valor") || result->at("valor").size() < 2)
    {
        CROW_LOG_WARNING << "Configuracion de actualizaciones incompleta (ids 101/105).";
        return;
    }

    const std::string URL = result->at("valor")[0];
    const std::string CHANNEL = result->at("valor")[1];
    if (URL.empty() || CHANNEL.empty())
        return;

    std::string url_manifest = URL + "/updates/" + CHANNEL + "/linux-arm/latest.json";

    auto response = cpr::Get(cpr::Url{url_manifest});
    if (response.status_code != 200)
    {
        CROW_LOG_WARNING << "No se pudo contactar al servidor de actualizaciones. (HTTP "
                         << response.status_code << ").";
        return;
    }

    auto json_data = crow::json::load(response.text);
    if (!json_data)
    {
        CROW_LOG_WARNING << "Manifiesto de actualizacion JSON invalido.";
        return;
    }

    int remote_major = static_cast<int>(json_data["major"].i());
    int remote_minor = static_cast<int>(json_data["minor"].i());
    int remote_patch = static_cast<int>(json_data["patch"].i());
    int remote_build = static_cast<int>(json_data["build"].i());
    std::string download_url = json_data["url"].s();

    auto remote = std::make_tuple(remote_major, remote_minor, remote_patch, remote_build);
    auto local = std::make_tuple(Maxicajero::Version::MAJOR,
                                 Maxicajero::Version::MINOR,
                                 Maxicajero::Version::PATCH,
                                 Maxicajero::Version::BUILD);

    if (!(remote > local))
    {
        CROW_LOG_INFO << "El sistema esta actualizado.";
        return;
    }

    char result_[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", result_, PATH_MAX - 1);
    if (count == -1)
    {
        CROW_LOG_ERROR << "readlink fallo: " << std::strerror(errno);
        return;
    }
    result_[count] = '\0';
    std::string current_executable_path(result_, static_cast<size_t>(count));

    std::string temp_path = current_executable_path + ".new";
    std::string backup_path = current_executable_path + ".bak";
    std::string flag_path = current_executable_path + ".update_in_progress";

    CROW_LOG_INFO << "Nueva version encontrada v"
                  << remote_major << "." << remote_minor << "." << remote_patch << "+" << remote_build
                  << " (Actual: v"
                  << Maxicajero::Version::MAJOR << "."
                  << Maxicajero::Version::MINOR << "."
                  << Maxicajero::Version::PATCH << "+"
                  << Maxicajero::Version::BUILD << "). Descargando...";

    cpr::Session session;
    session.SetUrl(cpr::Url{download_url});
    std::ofstream file(temp_path, std::ios::binary);
    session.SetWriteCallback(cpr::WriteCallback{[&file](std::string_view data, intptr_t) -> bool
                                                {
                                                    file.write(data.data(), static_cast<std::streamsize>(data.size()));
                                                    return file.good();
                                                }});
    auto download_response = session.Get();

    if (download_response.status_code != 200)
    {
        CROW_LOG_WARNING << "Error al descargar la actualizacion.";
        return;
    }

    file.close();
    std::error_code ec;

    std::filesystem::permissions(
        temp_path,
        std::filesystem::perms::owner_all |
            std::filesystem::perms::group_read | std::filesystem::perms::group_exec |
            std::filesystem::perms::others_read | std::filesystem::perms::others_exec,
        std::filesystem::perm_options::add, ec);

    std::filesystem::copy_file(current_executable_path, backup_path,
                               std::filesystem::copy_options::overwrite_existing, ec);
    std::ofstream flag_file(flag_path);
    flag_file << "updating";
    flag_file.close();

    std::filesystem::rename(temp_path, current_executable_path, ec);

    if (!ec)
    {
        CROW_LOG_INFO << "Actualizacion aplicada con exito.";
        Global::System::showNotify("Maxicajero",
                                   "Actualización aplicada con éxito. Aplicando en el próximo reinicio.",
                                   "dialog-information");
    }
    else
    {
        CROW_LOG_ERROR << "Error al reemplazar el binario actual: " << ec.message();
        std::filesystem::remove(temp_path, ec);
        std::filesystem::remove(flag_path, ec);
    }
#endif
}