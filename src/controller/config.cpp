#include "controller/config.hpp"
#include "shared/global.hpp"
#include "ui/view_stack.hpp"
#include "view/carrousel.hpp"

Config::Config(adw::Widget &parent)
    : VConfig(parent)
{
    auto page_gen = add_page("0", LV_SYMBOL_SETTINGS, "General");
    page_general_ = std::make_unique<General>(page_gen);

    auto page_info = add_page("1", LV_SYMBOL_LIST, "Información");
    page_info_ = std::make_unique<Info>(page_info);

    auto page_emp = add_page("2", LV_SYMBOL_HOME, "Empresa");
    page_empresa_ = std::make_unique<Empresa>(page_emp);

    auto page_imp = add_page("3", LV_SYMBOL_FILE, "Impresora");
    page_impresora_ = std::make_unique<Impresora>(page_imp);

    auto page_rol = add_page("4", LV_SYMBOL_EDIT, "Roles");
    page_roles_ = std::make_unique<Roles>(page_rol);

    auto page_wf = add_page("5", LV_SYMBOL_WIFI, "Wi-Fi");
    page_wifi_ = std::make_unique<Wifi>(page_wf);

    auto page_val = add_page("6", LV_SYMBOL_USB, "Validadores");
    page_validador_ = std::make_unique<DetallesValidador>(page_val);

    auto page_qr = add_page("7", LV_SYMBOL_UPLOAD, "Maxi Cloud");
    page_qr_cloud_ = std::make_unique<QrCloud>(page_qr);

    set_on_back_clicked([]()
    {
        if (Global::Widget::v_main_stack)
        {
            const auto &destino = Global::Widget::default_home.empty()
                                      ? std::string("0")
                                      : Global::Widget::default_home;
            Global::Widget::v_main_stack->set_visible_child(destino);
        } 
    });

    set_on_page_changed([this](const std::string &id)
                        {
        if (id == "0" && page_general_) page_general_->carga_estado_inicial();
        if (id == "2" && page_empresa_) page_empresa_->init_data();
        if (id == "4" && page_roles_)   page_roles_->init_data(); 
        if (id == "3" && page_impresora_) page_impresora_->init_data();
        if (id == "6" && page_validador_) page_validador_->on_show();
        if (page_wifi_)     { if (id == "5") page_wifi_->on_show(); else page_wifi_->on_hide(); }
        if (page_qr_cloud_) { if (id == "7") page_qr_cloud_->on_show(); else page_qr_cloud_->on_hide(); } });
}

void Config::on_show()
{
    set_visible_child("0");
}

void Config::add_placeholder(adw::Box page, const char *titulo, const char *detalle)
{
    adw::Page p(page, 560);
    adw::BoxedList list(p, titulo);
    adw::ValueRow(list, "Estado", detalle, "Pendiente", ADW_COLOR_WARNING_TEXT, ADW_FONT_BODY, false);
}