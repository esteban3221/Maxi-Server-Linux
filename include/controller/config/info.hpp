#pragma once

#include "view/config/info.hpp"

class Info : public VInfo
{
public:
    explicit Info(adw::Widget &parent);
    ~Info() override = default;

    void init_data();

};