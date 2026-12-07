#include "controller/configuracion.hpp"
#include "adw_lvgl.h"
#include "controller/session.hpp"
#include "shared/json.hpp"
#include "shared/media_paths.hpp"
#include "ui/view_stack.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
std::string trim_copy(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t'))
        s.pop_back();
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t'))
        ++start;
    return s.substr(start);
}

std::string get_conf_val(const std::vector<std::shared_ptr<MConfiguracion>> &list, size_t idx)
{
    return (idx < list.size() && list[idx]) ? list[idx]->m_valor : "";
}
} // namespace

CConfiguracion::CConfiguracion(IHttpServer &server)
{
    server.route(HttpMethod::POST, "/configuracion/actualiza_impresion",           [this](const HttpRequest &r) { return actualiza_impresion(r); });
    server.route(HttpMethod::POST, "/configuracion/actualiza_informacion_empresa", [this](const HttpRequest &r) { return actualiza_informacion_empresa(r); });
    server.route(HttpMethod::POST, "/configuracion/actualiza_operaciones",         [this](const HttpRequest &r) { return actualiza_operaciones(r); });

    server.route(HttpMethod::GET,  "/configuracion/get_informacion_empresa",       [this](const HttpRequest &r) { return get_informacion_empresa(r); });
    server.route(HttpMethod::GET,  "/configuracion/get_informacion_sistema",       [this](const HttpRequest &r) { return get_informacion_sistema(r); });
    server.route(HttpMethod::GET,  "/configuracion/get_informacion_impresora",     [this](const HttpRequest &r) { return get_informacion_impresora(r); });
    server.route(HttpMethod::GET,  "/configuracion/get_informacion_operaciones",   [this](const HttpRequest &r) { return get_informacion_operaciones(r); });

    server.route(HttpMethod::GET,  "/configuracion/test_impresion",                [this](const HttpRequest &r) { return test_impresion(r); });
    server.route(HttpMethod::GET,  "/configuracion/reiniciar",                     [this](const HttpRequest &r) { return reiniciar(r); });
    server.route(HttpMethod::GET,  "/configuracion/apagar",                        [this](const HttpRequest &r) { return apagar(r); });
    server.route(HttpMethod::GET,  "/configuracion/desactiva_carrousel",           [this](const HttpRequest &r) { return desactiva_carrousel(r); });

    server.route(HttpMethod::POST, "/configuracion/custom_command",                [this](const HttpRequest &r) { return custom_command(r); });
    server.route(HttpMethod::POST, "/configuracion/actualiza_pos",                 [this](const HttpRequest &r) { return actualiza_pos(r); });
    server.route(HttpMethod::POST, "/configuracion/sube_imagen_pos",               [this](const HttpRequest &r) { return sube_imagen_pos(r); });
    server.route(HttpMethod::POST, "/configuracion/sube_carpeta_pos",              [this](const HttpRequest &r) { return sube_carpeta_pos(r); });

    server.route(HttpMethod::GET,  "/configuracion/get_volcado_servicio",          [this](const HttpRequest &r) { return get_volcado_servicio(r); });
    server.route(HttpMethod::POST, "/configuracion/reiniciar_validadores",         [this](const HttpRequest &r) { return reinicia_validadores(r); });
}

HttpResponse CConfiguracion::reinicia_validadores(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto rol = static_cast<Global::User::Rol>(body.get_int("rol"));
    Sesion::valida_autorizacion(req, rol);

    auto &hub = CashHub::instance();
    hub.inicia_for_all({});
    hub.reiniciar_for_all();
    hub.detiene_for_all();

    return HttpResponse::ok();
}

HttpResponse CConfiguracion::get_volcado_servicio(const HttpRequest &)
{
#ifndef ESP_PLATFORM
    std::string log_out = Global::System::exec("journalctl --user-unit=maxicajero.service -n 100 --no-pager 2>&1");
    return {200, std::move(log_out), "text/plain", {}};
#else
    return {200, "Volcado journalctl no disponible en ESP32", "text/plain", {}};
#endif
}

HttpResponse CConfiguracion::actualiza_impresion(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    try
    {
        Json body = Json::parse(req.body);
        if (!body.is_object())
            return HttpResponse::error(400, "JSON invalido");

        auto db = std::make_unique<Configuracion>();
        const bool activa = body.get_bool("activa");
        const bool vis[6] = {
            body.get_bool("agradecimiento"),
            body.get_bool("fecha"),
            body.get_bool("direccion"),
            body.get_bool("rfc"),
            body.get_bool("vendedor"),
            body.get_bool("contacto"),
        };

        Global::Widget::Impresora::impresion_activa = activa;
        for (size_t i = 0; i < 6; ++i)
            Global::Widget::Impresora::state_visualizacion[i] = vis[i];

        db->update_conf(MConfiguracion::create(15, "Activa", activa ? "1" : "0"));
        db->update_conf(MConfiguracion::create(16, "agradecimiento", vis[0] ? "1" : "0"));
        db->update_conf(MConfiguracion::create(17, "fecha", vis[1] ? "1" : "0"));
        db->update_conf(MConfiguracion::create(18, "direccion", vis[2] ? "1" : "0"));
        db->update_conf(MConfiguracion::create(19, "rfc", vis[3] ? "1" : "0"));
        db->update_conf(MConfiguracion::create(20, "vendedor", vis[4] ? "1" : "0"));
        db->update_conf(MConfiguracion::create(21, "contacto", vis[5] ? "1" : "0"));

        return HttpResponse::ok();
    }
    catch (const std::exception &e)
    {
        return HttpResponse::error(409, e.what());
    }
}

HttpResponse CConfiguracion::actualiza_operaciones(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    try
    {
        Json body = Json::parse(req.body);
        if (!body.is_object())
            return HttpResponse::error(400, "JSON invalido");

        auto db = std::make_unique<Configuracion>();
        db->update_conf(MConfiguracion::create(22, "Redondea cambio", body.get_bool("redondea_cambio") ? "1" : "0"));
        db->update_conf(MConfiguracion::create(23, "Terminar Operaciones", body.get_bool("terminar_operaciones") ? "1" : "0"));
        db->update_conf(MConfiguracion::create(24, "Iniciar Proceso en", std::to_string(body.get_int("iniciar_proceso_en"))));
        db->update_conf(MConfiguracion::create(25, "Permite diferir", body.get_bool("permite_diferir") ? "1" : "0"));

        return HttpResponse::ok();
    }
    catch (const std::exception &e)
    {
        return HttpResponse::error(409, e.what());
    }
}

HttpResponse CConfiguracion::get_informacion_operaciones(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    auto db = std::make_unique<Configuracion>();
    auto list = db->get_conf_data(22, 25);

    int iniciar_en = 0;
    try
    {
        iniciar_en = std::stoi(get_conf_val(list, 2));
    }
    catch (...)
    {
        iniciar_en = 0;
    }

    Json res = Json::object();
    res.set("redondea_cambio", get_conf_val(list, 0) == "1")
       .set("terminar_operaciones", get_conf_val(list, 1) == "1")
       .set("iniciar_proceso_en", iniciar_en)
       .set("permite_diferir", get_conf_val(list, 3) == "1");

    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::actualiza_informacion_empresa(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    try
    {
        Json body = Json::parse(req.body);
        if (!body.is_object())
            return HttpResponse::error(400, "JSON invalido");

        auto db = std::make_unique<Configuracion>();
        const std::string valores[5] = {
            body.get_string("razon_social"),
            body.get_string("direccion"),
            body.get_string("rfc"),
            body.get_string("contacto"),
            body.get_string("agradecimiento"),
        };

        for (int i = 0; i < 5; ++i)
            db->update_conf(MConfiguracion::create(i + 10, "Datos Empresa", valores[i]));

        Global::System::showNotify("Información", "Se actualizaron datos de la empresa.", "dialog-information");
        return HttpResponse::ok();
    }
    catch (const std::exception &e)
    {
        return HttpResponse::error(409, e.what());
    }
}

HttpResponse CConfiguracion::get_informacion_empresa(const HttpRequest &)
{
    auto db = std::make_unique<Configuracion>();
    auto list = db->get_conf_data(10, 14);

    Json res = Json::object();
    res.set("razon_social", get_conf_val(list, 0))
       .set("direccion", get_conf_val(list, 1))
       .set("rfc", get_conf_val(list, 2))
       .set("contacto", get_conf_val(list, 3))
       .set("agradecimiento", get_conf_val(list, 4));

    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::get_informacion_impresora(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    auto db = std::make_unique<Configuracion>();
    auto list = db->get_conf_data(15, 21);

    Json res = Json::object();
    res.set("activa", get_conf_val(list, 0) == "1")
       .set("agradecimiento", get_conf_val(list, 1) == "1")
       .set("fecha", get_conf_val(list, 2) == "1")
       .set("direccion", get_conf_val(list, 3) == "1")
       .set("rfc", get_conf_val(list, 4) == "1")
       .set("vendedor", get_conf_val(list, 5) == "1")
       .set("contacto", get_conf_val(list, 6) == "1");

    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::test_impresion(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Cambio_M);
    Global::System::imprime_ticket(MLog::create(
        0, 0, "Test Impresion", "Concepto", "EFECTIVO",
        100, 0, 100, "Completado", DateTime::now_local()));
    Global::System::showNotify("Impresión", "Se imprimió hoja de prueba.", "dialog-information");

    return HttpResponse::ok();
}

HttpResponse CConfiguracion::reiniciar(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Apagar_Equipo);
#ifndef ESP_PLATFORM
    Global::System::exec("shutdown -r +1 &");
#endif
    Global::System::showNotify(
        "Sistema",
        "Se reiniciará el sistema en un minuto.",
        "dialog-information");
    return HttpResponse::ok();
}

HttpResponse CConfiguracion::apagar(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Apagar_Equipo);
#ifndef ESP_PLATFORM
    Global::System::exec("shutdown +1 &");
#endif
    Global::System::showNotify(
        "Sistema",
        "Se apagará el sistema en un minuto.",
        "dialog-information");
    return HttpResponse::ok();
}

HttpResponse CConfiguracion::get_informacion_sistema(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);

    Json res = Json::object();
#ifndef ESP_PLATFORM
    const std::string parent = "cat /sys/devices/virtual/dmi/id/";
    const std::string vendor = trim_copy(Global::System::exec((parent + "board_vendor 2>/dev/null").c_str()));
    const std::string product = trim_copy(Global::System::exec((parent + "product_name 2>/dev/null").c_str()));
    const std::string model = vendor.empty()
                                  ? trim_copy(Global::System::exec("cat /proc/device-tree/model 2>/dev/null"))
                                  : trim_copy(vendor + " " + product);

    res.set("hostname", trim_copy(Global::System::exec("cat /etc/hostname 2>/dev/null")))
       .set("model", model)
       .set("processor", trim_copy(Global::System::exec("lscpu | grep -E 'Nombre del modelo|Model name' | awk -F': ' '{print $2}'")))
       .set("ram", trim_copy(Global::System::exec("grep MemTotal /proc/meminfo | awk '{printf \"%.2f GB\", $2/1024/1024}'")))
       .set("memory", trim_copy(Global::System::exec("lsblk -o SIZE -b | head -2 | tail -1 | awk '{printf \"%.1f GB\", $1/1024/1024/1024}'")));
#else
    res.set("hostname", "maxicajero-esp32p4")
       .set("model", "ESP32-P4")
       .set("processor", "RISC-V Dual Core")
       .set("ram", "PSRAM")
       .set("memory", "SD Card");
#endif
    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::desactiva_carrousel(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);
    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("0");
    });
    return HttpResponse::ok();
}

HttpResponse CConfiguracion::sube_carpeta_pos(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);

    auto file = req.multipart_file("file");
    if (!file.valid())
        return HttpResponse::error(400, "No se recibio el archivo multipart 'file'");

    const std::string safe_name = std::filesystem::path(file.filename).filename().string();
    std::error_code ec;
    std::filesystem::create_directories(Maxi::Paths::kCarrouselDir, ec);

    const std::string temp_zip = std::string("/tmp/") + safe_name;
    {
        std::ofstream out(temp_zip, std::ios::binary);
        if (!out)
            return HttpResponse::error(500, "No se pudo escribir el archivo temporal");
        out.write(file.data.data(), static_cast<std::streamsize>(file.data.size()));
    }

#ifndef ESP_PLATFORM
    const std::string cmd = "unzip -o \"" + temp_zip + "\" -d \"" + std::string(Maxi::Paths::kCarrouselDir) + "\"";
    (void)std::system(cmd.c_str());
    std::filesystem::remove(temp_zip, ec);
#endif

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_carrousel)
            Global::Widget::v_carrousel->init();
    });

    Json res = Json::object();
    res.set("message", "Archivo recibido: " + safe_name);
    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::sube_imagen_pos(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);

    auto file = req.multipart_file("file");
    if (!file.valid())
        return HttpResponse::error(400, "No se recibio el archivo multipart 'file'");

    const std::string safe_name = std::filesystem::path(file.filename).filename().string();
    std::error_code ec;
    std::filesystem::create_directories(Maxi::Paths::kLogosDir, ec);

    const std::filesystem::path dest = std::filesystem::path(Maxi::Paths::kLogosDir) / safe_name;
    std::ofstream out(dest, std::ios::binary);
    if (!out)
        return HttpResponse::error(500, "No se pudo guardar la imagen");

    out.write(file.data.data(), static_cast<std::streamsize>(file.data.size()));
    out.close();

    Json res = Json::object();
    res.set("message", "Imagen recibida: " + safe_name)
       .set("path", dest.string());
    return HttpResponse::ok(res.dump());
}

HttpResponse CConfiguracion::actualiza_pos(const HttpRequest &req)
{
    Sesion::valida_autorizacion(req, Global::User::Rol::Configuracion);

#ifdef ESP_PLATFORM
    return HttpResponse::error(501, "Actualizacion por ZIP no soportada en ESP32 (usar OTA)");
#else
    auto file = req.multipart_file("file");
    if (!file.valid())
        return HttpResponse::error(400, "No se recibio el archivo multipart 'file'");

    const std::string safe_name = std::filesystem::path(file.filename).filename().string();
    {
        std::ofstream out(safe_name, std::ios::binary);
        if (!out)
            return HttpResponse::error(500, "No se pudo escribir el paquete de actualizacion");
        out.write(file.data.data(), static_cast<std::streamsize>(file.data.size()));
    }

    const std::string stem = std::filesystem::path(safe_name).stem().string();
    descomprime_zip(safe_name);

    const int result = std::system(("sh ./" + stem + "/update/install.sh").c_str());
    if (result != 0)
    {
        Global::System::showNotify("Sistema", "Error al ejecutar el script de instalación.", "dialog-error");
        return HttpResponse::error(500, "Error al ejecutar el script de instalacion");
    }

    limpiar_archivos(safe_name, stem);
    Global::System::showNotify("Sistema", "Actualizando sistema, no apague el equipo.", "dialog-information");

    Json res = Json::object();
    res.set("message", "Archivo recibido: " + safe_name);
    return HttpResponse::ok(res.dump());
#endif
}

HttpResponse CConfiguracion::custom_command(const HttpRequest &req)
{
    Json body = Json::parse(req.body);
    if (!body.is_object())
        return HttpResponse::error(400, "JSON invalido");

    const auto rol = static_cast<Global::User::Rol>(body.get_int("rol"));
    Sesion::valida_autorizacion(req, rol);

    Json response_json = Json::object();
    return HttpResponse::ok(response_json.dump());
}

void CConfiguracion::descomprime_zip(const std::string &filename)
{
#ifndef ESP_PLATFORM
    const std::string command = "unzip -o \"" + filename + "\" -d .";
    if (std::system(command.c_str()) != 0)
    {
        Global::System::showNotify("Sistema", "Error al descomprimir el archivo.", "dialog-error");
        throw std::runtime_error("Error al descomprimir el archivo.");
    }
    Global::System::showNotify("Sistema", "Se descomprimió el archivo.", "dialog-information");
#else
    (void)filename;
#endif
}

void CConfiguracion::limpiar_archivos(const std::string &filename, const std::string &path)
{
    std::error_code ec;
    std::filesystem::remove(filename, ec);
    if (!path.empty())
        std::filesystem::remove_all(path, ec);
    Global::System::showNotify("Sistema", "Se eliminó el archivo comprimido.", "dialog-information");
}