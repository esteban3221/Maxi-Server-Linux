#pragma once

#include "adw_lvgl.h"

#include <array>
#include <string>

class VInfo
{
public:
    explicit VInfo(adw::Widget &parent);
    virtual ~VInfo() = default;

    VInfo(const VInfo &) = delete;
    VInfo &operator=(const VInfo &) = delete;

protected:
    void set_info_value(size_t index, const std::string &value);

    std::array<adw::ValueRow, 6> v_list_info_system_;
};