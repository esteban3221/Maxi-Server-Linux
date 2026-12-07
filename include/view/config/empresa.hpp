#pragma once

#include "adw_lvgl.h"

#include <array>

class VEmpresa
{
public:
    explicit VEmpresa(adw::Widget &parent);
    virtual ~VEmpresa() = default;

    VEmpresa(const VEmpresa &) = delete;
    VEmpresa &operator=(const VEmpresa &) = delete;

protected:
    std::array<adw::EntryRow, 5> v_list_ety_datos_;
};