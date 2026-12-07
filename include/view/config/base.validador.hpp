#pragma once

#include "adw_lvgl.h"
#include "shared/json.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

class VValidador
{
public:
    VValidador(adw::Widget &parent, const std::string &titulo_inicial, uint16_t id_conf);
    virtual ~VValidador() = default;

    void on_show();
    void set_data_lbl(const std::string &json);
    void set_data_lbl(const Json &json);
    std::string get_puerto_seleccionado() const;

private:
    void llena_puertos();

    uint16_t id_conf_ = 0;
    bool loading_ = false;
    std::vector<std::string> puertos_;

    adw::ValueRow v_row_modelo_;
    adw::ComboRow v_drop_puerto_;
    std::array<adw::ValueRow, 11> v_lbl_data_;
};