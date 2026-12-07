#pragma once

#include "adw_lvgl.h"
#include "view/config/base.validador.hpp"

#include <memory>

class VDetallesValidador
{
public:
    explicit VDetallesValidador(adw::Widget &parent);
    virtual ~VDetallesValidador() = default;

    VDetallesValidador(const VDetallesValidador &) = delete;
    VDetallesValidador &operator=(const VDetallesValidador &) = delete;

    void on_show();

protected:
    adw::Button v_btn_test_coneccion_;
    std::unique_ptr<VValidador> v_box_bill_;
    std::unique_ptr<VValidador> v_box_coin_;
};