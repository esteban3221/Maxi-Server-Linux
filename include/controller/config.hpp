#pragma once

#include "view/config.hpp"
#include "controller/config/empresa.hpp"
#include "controller/config/info.hpp"
#include "controller/config/general.hpp"
#include "controller/config/roles.hpp"
#include "controller/config/impresora.hpp"
#include "controller/config/validador.hpp"
#include "controller/config/wifi.hpp"
#include "controller/config/qr_cloud.hpp"
class Config : public VConfig
{
public:
    explicit Config(adw::Widget &parent);
    ~Config() override = default;

    void on_show();

private:
    void add_placeholder(adw::Box page, const char *titulo, const char *detalle);
    std::unique_ptr<Empresa> page_empresa_;
    std::unique_ptr<Info> page_info_;
    std::unique_ptr<General> page_general_;
    std::unique_ptr<Roles> page_roles_;
    std::unique_ptr<Impresora> page_impresora_;
    std::unique_ptr<DetallesValidador> page_validador_;
    std::unique_ptr<Wifi> page_wifi_;
    std::unique_ptr<QrCloud> page_qr_cloud_;
};