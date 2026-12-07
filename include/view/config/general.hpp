#pragma once

#include "adw_lvgl.h"

#include <functional>
#include <string>
#include <vector>

class VGeneral
{
public:
    explicit VGeneral(adw::Widget &parent);
    virtual ~VGeneral() = default;

    VGeneral(const VGeneral &) = delete;
    VGeneral &operator=(const VGeneral &) = delete;

protected:
    void set_logo_options(const std::vector<std::string> &nombres, uint32_t selected_idx);
    void set_carrousel_count(size_t count);

    void mostrar_confirmacion(const std::string &titulo,
                              const std::string &mensaje,
                              const std::string &texto_ok,
                              bool destructivo,
                              std::function<void()> on_confirm);

    adw::SwitchRow v_switch_notifi_;
    adw::ComboRow v_drop_logo_;
    adw::EntryRow v_ety_mensaje_inicio_;
    adw::ValueRow v_row_carrousel_info_;
    adw::ComboRow v_drop_temporizador_;

    adw::NavRow v_row_pin_;
    adw::NavRow v_row_reboot_;
    adw::NavRow v_row_shutdown_;
    adw::NavRow v_row_factory_;
};