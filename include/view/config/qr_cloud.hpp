#pragma once

#include "adw_lvgl.h"

#include <cstdint>
#include <string>

enum class CloudStatus
{
    Desconectado,
    EsperandoVinculo,
    Conectado
};

class VQrCloud
{
public:
    explicit VQrCloud(adw::Widget &parent);
    virtual ~VQrCloud() = default;

    VQrCloud(const VQrCloud &) = delete;
    VQrCloud &operator=(const VQrCloud &) = delete;

    void actualizar_qr(const std::string &url);
    void set_uuid(adw::Str uuid);
    void set_pin(adw::Str pin);
    void set_estado(CloudStatus st, adw::Str texto_custom = "");
    void set_canal(uint32_t idx);
    uint32_t get_canal() const;
    adw::SignalProxy<uint32_t> signal_canal_changed();

private:
    void build_left_qr_panel();
    void build_right_info_panel();

    adw::Box split_;
    lv_obj_t *qr_obj_ = nullptr;
    adw::Label lbl_pin_badge_;

    adw::BoxedList list_info_;
    adw::ValueRow v_label_uuid_;
    adw::ValueRow v_label_status_;
    adw::ValueRow v_label_pin_;
    adw::ComboRow v_dropdown_canal_;
};