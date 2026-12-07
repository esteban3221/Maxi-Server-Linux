#include "view/config/wifi.hpp"

#include <utility>

VWifi::VWifi(adw::Widget &parent)
    : v_stack_wifi_(parent)
{
    // Página 1: Estado de red
    auto page_status = v_stack_wifi_.add_page("status_red", 14);
    adw::ScrollView scroll(page_status, 14);

    adw::Box hdr_wifi(scroll, adw::Orientation::Horizontal, 10);
    hdr_wifi.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    adw::Label lbl_wifi(hdr_wifi, "Inalámbrica", ADW_FONT_TITLE_2);
    lbl_wifi.set_flex_grow(1);
    v_btn_redes_ = adw::Button(hdr_wifi, "Conectar Wi-Fi", adw::BtnVariant::Suggested);

    adw::ListBox list_wifi(scroll);
    v_lbl_red_[4] = list_wifi.add_value_row("Red", "Consultando...");
    v_lbl_red_[0] = list_wifi.add_value_row("Dirección IP", "- - - -", true, ADW_COLOR_FG, ADW_FONT_MONO);
    v_lbl_red_[1] = list_wifi.add_value_row("Dirección MAC", "--", false, ADW_COLOR_FG, ADW_FONT_MONO);

    adw::Box hdr_eth(scroll, adw::Orientation::Horizontal, 10);
    hdr_eth.set_margin_top(10);
    hdr_eth.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    adw::Label lbl_eth(hdr_eth, "Ethernet", ADW_FONT_TITLE_2);
    lbl_eth.set_flex_grow(1);
    v_btn_red_ = adw::Button(hdr_eth, "Gestionar conexiones", adw::BtnVariant::Warning);

    adw::ListBox list_eth(scroll);
    v_lbl_red_[2] = list_eth.add_value_row("Dirección IP", "No conectado.", true, ADW_COLOR_FG, ADW_FONT_MONO);
    v_lbl_red_[3] = list_eth.add_value_row("Dirección MAC", "--", false, ADW_COLOR_FG, ADW_FONT_MONO);

    // Página 2: Redes disponibles
    auto page_redes = v_stack_wifi_.add_page("redes_wifi", 10);

    adw::Box hdr_redes(page_redes, adw::Orientation::Horizontal, 10);
    hdr_redes.set_padding(10);
    hdr_redes.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    v_btn_regresar_ = adw::IconButton(hdr_redes, LV_SYMBOL_LEFT, adw::BtnVariant::Flat);
    adw::Label lbl_disp(hdr_redes, "Redes disponibles", ADW_FONT_TITLE_2);
    lbl_disp.set_flex_grow(1);
    v_btn_refresh_ = adw::IconButton(hdr_redes, LV_SYMBOL_REFRESH, adw::BtnVariant::Default);

    adw::ScrollView scroll_redes(page_redes, 14);
    v_list_box_wifi_ = adw::ListBox(scroll_redes);
}

void VWifi::poblar_redes(const std::vector<NetworkInfo> &redes,
                         std::function<void(const std::string &ssid)> on_select)
{
    v_list_box_wifi_.remove_all();

    if (redes.empty())
    {
        v_list_box_wifi_.add_value_row("Sin redes disponibles", "Verifica el adaptador Wi-Fi", false);
        return;
    }

    for (size_t i = 0; i < redes.size(); ++i)
    {
        const auto &net = redes[i];
        std::string titulo = net.ssid.empty() ? "[Red Oculta]" : net.ssid;
        std::string sub = net.security + " - " + net.signal + "%";
        std::string estado = net.is_connected ? "Conectada" : "";
        bool divisor = (i + 1 < redes.size());

        v_list_box_wifi_.add_nav_row(
            LV_SYMBOL_WIFI, titulo, sub, estado,
            [cb = on_select, ssid = net.ssid]()
            {
                if (cb && !ssid.empty())
                    cb(ssid);
            },
            divisor);
    }
}