#pragma once

#include "adw_lvgl.h"

#include <cstdint>
#include <string>

class BVentaPago
{
public:
    explicit BVentaPago(adw::Widget &parent);
    virtual ~BVentaPago() = default;

    BVentaPago(const BVentaPago &) = delete;
    BVentaPago &operator=(const BVentaPago &) = delete;

    adw::Widget &root() { return root_; }

protected:
    virtual void on_btn_retry_click() {}
    virtual void on_btn_cancel_click() {}

    void set_titulo(const std::string &titulo);
    void set_subtitulo(const std::string &subtitulo);
    void set_montos(int64_t total, int64_t recibido, int64_t faltante, int64_t cambio);
    void set_cambio_visible(bool visible);
    void set_retry_visible(bool visible);
    void set_logo_from_file(const std::string &path);

private:
    adw::Box create_card(adw::Widget &parent, bool accent = false);
    adw::Label create_kpi_row(adw::Widget &parent, const char *label, lv_color_t color, lv_obj_t **out_card = nullptr);

    adw::Box root_;
    adw::HeaderBar header_;
    adw::Box split_;

    lv_obj_t *v_img_logo_ = nullptr;
    adw::Label v_lbl_logo_fallback_;
    adw::Label v_lbl_titulo_;
    adw::Label v_lbl_subtitulo_;

    adw::Label v_lbl_monto_total_;
    adw::Label v_lbl_recibido_;
    adw::Label v_lbl_faltante_;
    adw::Label v_lbl_cambio_;
    lv_obj_t *card_cambio_ = nullptr;

    adw::Button v_btn_retry_;
    adw::Button v_btn_cancel_;
    std::string lv_img_path_;
};