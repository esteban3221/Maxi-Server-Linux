#pragma once

#include "model/configuracion.hpp"
#include "shared/global.hpp"
#include "view/base.nip.hpp"

class Nip : public VBaseNip
{
public:
    explicit Nip(adw::Widget &parent);
    ~Nip() override = default;

private:
    void on_btn_nip_enter() override;
    void on_btn_nip_back() override;
};