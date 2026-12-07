#pragma once

#include <string>

#include "model/configuracion.hpp"
#include "shared/global.hpp"
#include "view/base.nip.hpp"

class NuevoNip : public VBaseNip
{
public:
    explicit NuevoNip(adw::Widget &parent);
    ~NuevoNip() override = default;

    void borra_cache();

private:
    void on_btn_nip_enter() override;
    void on_btn_nip_back() override;

    std::string nip_;
};