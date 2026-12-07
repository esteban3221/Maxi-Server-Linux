#pragma once

#include "adw_lvgl.h"

#include <array>
#include <string>

class VImpresora
{
public:
    explicit VImpresora(adw::Widget &parent);
    virtual ~VImpresora() = default;

    VImpresora(const VImpresora &) = delete;
    VImpresora &operator=(const VImpresora &) = delete;

protected:
    void set_ticket_preview(const std::string &text);

    adw::SwitchRow v_switch_impresion_;
    std::array<adw::CheckRow, 6> v_check_config_;
    adw::NavRow v_row_test_;
    adw::Label v_lbl_ticket_;
};