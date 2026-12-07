#pragma once

#include "adw_lvgl.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

class VWifi
{
public:
    struct NetworkInfo
    {
        std::string ssid;
        std::string signal;
        std::string security;
        std::string bars;
        bool is_connected = false;
    };

    explicit VWifi(adw::Widget &parent);
    virtual ~VWifi() = default;

    VWifi(const VWifi &) = delete;
    VWifi &operator=(const VWifi &) = delete;

protected:
    void poblar_redes(const std::vector<NetworkInfo> &redes,
                      std::function<void(const std::string &ssid)> on_select);

    adw::Stack v_stack_wifi_;
    std::array<adw::ValueRow, 5> v_lbl_red_;
    adw::Button v_btn_red_;
    adw::Button v_btn_redes_;
    adw::IconButton v_btn_regresar_;
    adw::IconButton v_btn_refresh_;
    adw::ListBox v_list_box_wifi_;
    adw::LoadingOverlay loading_;
};