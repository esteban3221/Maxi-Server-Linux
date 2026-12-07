#include "view/config/general.hpp"

#include <utility>

VGeneral::VGeneral(adw::Widget &parent)
{
    adw::Page page(parent, 560);

    adw::BoxedList list_interfaz(page, "Interfaz y Carrusel");
    v_switch_notifi_ = adw::SwitchRow(
        list_interfaz, "Mostrar Notificaciones", "Avisos emergentes del sistema", true, true);
    v_drop_logo_ = adw::ComboRow(
        list_interfaz, "Logo de Inicio", "Imágenes disponibles en almacenamiento", "Predeterminado", 0, true);
    v_ety_mensaje_inicio_ = adw::EntryRow(
        list_interfaz, "Mensaje de Inicio", "Texto de bienvenida", false, adw::KeyboardMode::TextLower, true);
    v_row_carrousel_info_ = adw::ValueRow(
        list_interfaz, "Carrusel de Imágenes", "Gestionado desde cliente / SD", "0 imágenes",
        ADW_COLOR_FG, ADW_FONT_MONO, true);
    v_drop_temporizador_ = adw::ComboRow(
        list_interfaz,
        "Temporizador de Carrusel",
        "Tiempo entre cada imagen",
        "Ninguno\n5 Seg.\n10 Seg.\n15 Seg.\n30 Seg.\n1 Min.",
        0,
        false);

    adw::BoxedList list_sistema(page, "Seguridad y Energía");
    v_row_pin_ = adw::NavRow(
        list_sistema, LV_SYMBOL_EDIT, "Establecer PIN de acceso", "Cambiar clave de configuración", "••••••", true);
    v_row_reboot_ = adw::NavRow(
        list_sistema, LV_SYMBOL_REFRESH, "Reiniciar equipo", "", "", true);
    v_row_shutdown_ = adw::NavRow(
        list_sistema, LV_SYMBOL_POWER, "Apagar equipo", "", "", true);
    v_row_factory_ = adw::NavRow(
        list_sistema, LV_SYMBOL_WARNING, "Restablecer de Fábrica", "Elimina configuración y base de datos", "", false);
}

void VGeneral::set_logo_options(const std::vector<std::string> &nombres, uint32_t selected_idx)
{
    std::string opciones = "Predeterminado";
    for (const auto &n : nombres)
    {
        opciones += '\n';
        opciones += n;
    }

    lv_dropdown_set_options(v_drop_logo_.raw(), opciones.c_str());
    v_drop_logo_.set_selected(selected_idx);
}

void VGeneral::set_carrousel_count(size_t count)
{
    if (count == 0)
        v_row_carrousel_info_.set_value("Sin imágenes");
    else if (count == 1)
        v_row_carrousel_info_.set_value("1 imagen");
    else
        v_row_carrousel_info_.set_value(std::to_string(count) + " imágenes");
}

void VGeneral::mostrar_confirmacion(const std::string &titulo,
                                    const std::string &mensaje,
                                    const std::string &texto_ok,
                                    bool destructivo,
                                    std::function<void()> on_confirm)
{
    adw::AlertDialog::show(
        titulo,
        mensaje,
        "Cancelar",
        texto_ok,
        destructivo ? adw::BtnVariant::Destructive : adw::BtnVariant::Suggested,
        std::move(on_confirm));
}