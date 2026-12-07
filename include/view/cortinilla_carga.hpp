#pragma once

#include "adw_lvgl.h"
#include "shared/signal.hpp"

#include <functional>

class ViewCarga
{
public:
    enum Modo
    {
        Tarjeta,
        Efectivo,
        Retirada
    };

    explicit ViewCarga(adw::Widget &parent);
    virtual ~ViewCarga() = default;

    ViewCarga(const ViewCarga &) = delete;
    ViewCarga &operator=(const ViewCarga &) = delete;
    ViewCarga(ViewCarga &&) = delete;
    ViewCarga &operator=(ViewCarga &&) = delete;

    void modo(Modo m);
    void on_show();

    void set_cancel_enabled(bool enabled);
    void set_on_cancel(std::function<void()> cb);

    adw::Box &root() noexcept { return root_; }
    const adw::Box &root() const noexcept { return root_; }

    // Equivalente a v_btn_cancel->signal_clicked()
    Signal<> signal_cancel;

protected:
    adw::Box root_;
    lv_obj_t *icon_badge_ = nullptr;
    adw::Label v_lbl_icon_;
    adw::Label v_lbl_main_;
    adw::Label v_lbl_sub_;
    lv_obj_t *v_spinner_ = nullptr;
    lv_obj_t *v_btn_cancel_ = nullptr;

private:
    void build_ui();
    std::function<void()> on_cancel_cb_;
};