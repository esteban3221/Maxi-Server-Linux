#include "controller/config/wifi.hpp"
#include "shared/global.hpp"

#include <cstdlib>
#include <sstream>
#include <thread>

namespace
{
std::string trim_line(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' '))
        s.pop_back();
    return s;
}
} // namespace

Wifi::Wifi(adw::Widget &parent)
    : VWifi(parent)
{
    v_btn_red_.signal_clicked().connect([]()
    {
#ifndef ESP_PLATFORM
        std::system("nm-connection-editor &");
#endif
    });

    v_btn_redes_.signal_clicked().connect([this]()
    {
        v_stack_wifi_.set_visible_child("redes_wifi");
        escanea_redes();
    });

    v_btn_regresar_.signal_clicked().connect([this]()
    {
        v_stack_wifi_.set_visible_child("status_red");
    });

    v_btn_refresh_.signal_clicked().connect([this]()
    {
        escanea_redes();
    });

    actualiza_estado_red();
}

Wifi::~Wifi()
{
    alive_->store(false);
    status_timer_.stop();
}

void Wifi::on_show()
{
    actualiza_estado_red();
    status_timer_.start(5000, [this]()
    {
        actualiza_estado_red();
        return true;
    });
}

void Wifi::on_hide()
{
    status_timer_.stop();
}

void Wifi::actualiza_estado_red()
{
    auto alive = alive_;
    std::thread([this, alive]()
    {
        const std::string ssid = trim_line(Global::System::exec(
            "nmcli -t -f name,device connection show --active 2>/dev/null | grep -v ':lo' | cut -d':' -f1 | head -n 1"));

        const std::string ip_wlan = trim_line(Global::System::exec(
            "for iface in wlan0 wlp2s0 wlo1; do "
            "  ip=$(ip -o -4 addr show $iface 2>/dev/null | awk '{print $4}' | cut -d/ -f1); "
            "  if [ -n \"$ip\" ]; then echo $ip; break; fi; "
            "done"));

        const std::string mac_wlan = trim_line(Global::System::exec(
            "for iface in wlan0 wlp2s0 wlo1; do "
            "  mac=$(cat /sys/class/net/$iface/address 2>/dev/null); "
            "  if [ -n \"$mac\" ]; then echo $mac; break; fi; "
            "done"));

        const std::string ip_eth = trim_line(Global::System::exec(
            "for iface in eth0 end0 enp0s31f6 enp0s20f0u1u4; do "
            "  ip=$(ip -o -4 addr show $iface 2>/dev/null | awk '{print $4}' | cut -d/ -f1); "
            "  if [ -n \"$ip\" ]; then echo $ip; break; fi; "
            "done"));

        const std::string mac_eth = trim_line(Global::System::exec(
            "for iface in eth0 end0 enp0s31f6 enp0s20f0u1u4; do "
            "  mac=$(cat /sys/class/net/$iface/address 2>/dev/null); "
            "  if [ -n \"$mac\" ]; then echo $mac; break; fi; "
            "done"));

        adw::UiDispatcher::post([this, alive, ssid, ip_wlan, mac_wlan, ip_eth, mac_eth]()
        {
            if (!alive->load())
                return;

            v_lbl_red_[4].set_value(ssid.empty() ? "No conectado." : ssid);
            v_lbl_red_[0].set_value(ip_wlan.empty() ? "- - - -" : ip_wlan);
            v_lbl_red_[1].set_value(mac_wlan.empty() ? "--" : mac_wlan);
            v_lbl_red_[2].set_value(ip_eth.empty() ? "No conectado." : ip_eth);
            v_lbl_red_[3].set_value(mac_eth.empty() ? "--" : mac_eth);
        });
    }).detach();
}

void Wifi::escanea_redes()
{
    loading_.show("Escaneando redes...");
    auto alive = alive_;

    std::thread([this, alive]()
    {
        const std::string output = Global::System::exec(
            "nmcli -t -f SSID,SIGNAL,SECURITY,BARS,IN-USE dev wifi 2>/dev/null");
        auto redes = parsea_redes(output);

        adw::UiDispatcher::post([this, alive, redes = std::move(redes)]()
        {
            if (!alive->load())
                return;

            loading_.close();
            poblar_redes(redes, [this](const std::string &ssid)
            {
                abrir_dialogo_password(ssid);
            });
        });
    }).detach();
}

void Wifi::abrir_dialogo_password(const std::string &ssid)
{
    adw::PromptDialog::show(
        "Conectar Wi-Fi",
        "Ingresa la contraseña para la red: " + ssid,
        "Contraseña",
        true,
        "Cancelar",
        "Conectar",
        [this, ssid](std::string password)
        {
            if (password.empty())
            {
                adw::Toast::show("Contraseña vacía");
                return;
            }
#ifndef ESP_PLATFORM
            std::string cmd = "nmcli dev wifi connect '" + ssid + "' password '" + password + "' &";
            std::system(cmd.c_str());
#endif
            v_stack_wifi_.set_visible_child("status_red");
            adw::Toast::show("Conectando a " + ssid + "...");
            actualiza_estado_red();
        });
}

std::vector<VWifi::NetworkInfo> Wifi::parsea_redes(const std::string &data)
{
    std::istringstream stream(data);
    std::string line;
    std::vector<NetworkInfo> networks;

    while (std::getline(stream, line))
    {
        std::istringstream ls(line);
        std::vector<std::string> fields;
        std::string field;

        while (std::getline(ls, field, ':'))
            fields.push_back(field);

        if (fields.size() >= 5)
        {
            NetworkInfo net;
            net.ssid = fields[0];
            net.signal = fields[1];
            net.security = fields[2];
            net.bars = fields[3];
            net.is_connected = (fields[4] == "*");
            networks.push_back(std::move(net));
        }
    }
    return networks;
}