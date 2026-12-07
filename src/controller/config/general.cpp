#include "controller/config/general.hpp"
#include "shared/global.hpp"
#include "shared/media_paths.hpp"
#include "ui/view_stack.hpp"
#include "view/carrousel.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>

namespace
{
bool es_imagen_valida(const std::filesystem::path &p)
{
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp";
}
} // namespace

General::General(adw::Widget &parent)
    : VGeneral(parent)
{
    v_switch_notifi_.signal_toggled().connect([this](bool active)
    {
        if (!loading_)
            on_notifi_changed(active);
    });

    v_drop_logo_.signal_changed().connect([this](uint32_t idx)
    {
        if (!loading_)
            on_logo_selected(idx);
    });

    v_ety_mensaje_inicio_.signal_changed().connect([this](const std::string &text)
    {
        if (!loading_)
            on_mensaje_changed(text);
    });

    v_drop_temporizador_.signal_changed().connect([this](uint32_t idx)
    {
        if (!loading_)
            on_temporizador_changed(idx);
    });

    v_row_pin_.signal_clicked().connect([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("7");
    });

    v_row_reboot_.signal_clicked().connect([this]() { on_click_reboot(); });
    v_row_shutdown_.signal_clicked().connect([this]() { on_click_shutdown(); });
    v_row_factory_.signal_clicked().connect([this]() { on_rest_app(); });

    carga_estado_inicial();
}

std::vector<std::string> General::listar_imagenes(const std::string &dir)
{
    std::vector<std::string> res;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    for (const auto &entry : std::filesystem::directory_iterator(dir, ec))
    {
        if (entry.is_regular_file() && es_imagen_valida(entry.path()))
            res.push_back(entry.path().string());
    }
    std::sort(res.begin(), res.end());
    return res;
}

void General::carga_estado_inicial()
{
    loading_ = true;
    auto db = std::make_unique<Configuracion>();
    auto db_general = db->get_conf_data(5, 9);

    std::string logo_guardado;
    if (db_general.size() >= 5)
    {
        v_switch_notifi_.set_active(db_general[0]->m_valor == "1");
        logo_guardado = db_general[1]->m_valor;
        v_ety_mensaje_inicio_.set_text(db_general[2]->m_valor);

        // Asegura que la ruta del carrusel en BD apunte a la carpeta administrada
        if (db_general[3]->m_valor != Maxi::Paths::kCarrouselDir)
        {
            db->update_conf(MConfiguracion::create(8, "Ruta Carrusel", Maxi::Paths::kCarrouselDir));
        }

        int idx = 0;
        try
        {
            idx = std::stoi(db_general[4]->m_valor);
        }
        catch (...)
        {
            idx = 0;
        }
        v_drop_temporizador_.set_selected(static_cast<uint32_t>(idx));
    }

    // Poblar selector de logos solo con los archivos en kLogosDir
    logo_files_ = listar_imagenes(Maxi::Paths::kLogosDir);
    std::vector<std::string> nombres;
    nombres.reserve(logo_files_.size());

    uint32_t selected_logo = 0; // 0 = Predeterminado
    for (size_t i = 0; i < logo_files_.size(); ++i)
    {
        nombres.push_back(std::filesystem::path(logo_files_[i]).filename().string());
        if (logo_files_[i] == logo_guardado)
            selected_logo = static_cast<uint32_t>(i + 1);
    }
    set_logo_options(nombres, selected_logo);

    // Mostrar conteo real de imágenes en el carrusel
    set_carrousel_count(listar_imagenes(Maxi::Paths::kCarrouselDir).size());

    loading_ = false;
}

void General::on_notifi_changed(bool active)
{
    auto db = std::make_unique<Configuracion>();
    db->update_conf(MConfiguracion::create(5, "Mostrar Notificacion", active ? "1" : "0"));
}

void General::on_logo_selected(uint32_t selected)
{
    std::string ruta;
    if (selected > 0 && selected <= logo_files_.size())
        ruta = logo_files_[selected - 1];

    auto db = std::make_unique<Configuracion>();
    db->update_conf(MConfiguracion::create(6, "Ruta logo inicio", ruta));
}

void General::on_mensaje_changed(const std::string &msg)
{
    auto db = std::make_unique<Configuracion>();
    db->update_conf(MConfiguracion::create(7, "Mensaje Inicio", msg));
}

void General::on_temporizador_changed(uint32_t selected)
{
    auto db = std::make_unique<Configuracion>();
    db->update_conf(MConfiguracion::create(9, "Tiempo Carrusel", std::to_string(selected)));
    if (Global::Widget::v_carrousel)
        Global::Widget::v_carrousel->init();
}

void General::on_click_reboot()
{
    mostrar_confirmacion("Reinicio", "¿Desea reiniciar el dispositivo?", "Reiniciar", true, []()
    {
        Global::System::exec("systemctl reboot");
    });
}

void General::on_click_shutdown()
{
    mostrar_confirmacion("Apagar", "¿Desea apagar el dispositivo?", "Apagar", true, []()
    {
        Global::System::exec("shutdown -h 0");
    });
}

void General::on_rest_app()
{
    mostrar_confirmacion(
        "Reinicio de Fábrica",
        "Esto eliminará toda configuración y datos guardados.\n¿Desea continuar?",
        "Restablecer",
        true,
        []()
        {
            Global::System::exec("rm -f $HOME/data.db /opt/maxi/data.db && systemctl restart");
        });
}