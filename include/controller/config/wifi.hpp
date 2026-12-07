#pragma once

#include "view/config/wifi.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <vector>

class Wifi : public VWifi
{
public:
    explicit Wifi(adw::Widget &parent);
    ~Wifi() override;

    void on_show();
    void on_hide();

private:
    void actualiza_estado_red();
    void escanea_redes();
    void abrir_dialogo_password(const std::string &ssid);
    static std::vector<NetworkInfo> parsea_redes(const std::string &data);

    adw::Timer status_timer_;
    std::shared_ptr<std::atomic<bool>> alive_ = std::make_shared<std::atomic<bool>>(true);
};