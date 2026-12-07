#pragma once

#include "adw_lvgl.h"

#include <cstdint>
#include <string>

class VMetodoPago
{
public:
    explicit VMetodoPago(adw::Widget &parent);
    virtual ~VMetodoPago() = default;

    VMetodoPago(const VMetodoPago &) = delete;
    VMetodoPago &operator=(const VMetodoPago &) = delete;

    adw::Widget &root() { return root_; }

protected:
    void set_resumen(int64_t total, int64_t restante);
    void set_deferred_visible(bool visible);

    adw::Box root_;
    adw::HeaderBar header_;
    adw::Label v_lbl_total_;
    adw::Label v_lbl_restante_;
    adw::Button v_btn_cash_;
    adw::Button v_btn_card_;
    adw::Button v_btn_deferred_;
    adw::Button v_btn_cancela_;
};