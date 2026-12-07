#pragma once

#include "adw_lvgl.h"

#include <cstdint>
#include <functional>
#include <string>

class DialMonto
{
public:
    explicit DialMonto(adw::Widget &parent);
    ~DialMonto() = default;

    adw::Widget &root() { return root_; }

    void configurar(const std::string &metodo, uint64_t monto_max);
    void clear();

    void set_on_monto_entered(std::function<void(uint64_t)> cb) { on_monto_entered_ = std::move(cb); }
    void set_on_cancel(std::function<void()> cb) { on_cancel_ = std::move(cb); }

private:
    void append_digit(char d);
    void backspace();
    void update_display();

    adw::Box root_;
    adw::HeaderBar header_;
    adw::Label lbl_info_;
    adw::Label lbl_monto_;

    std::string metodo_;
    uint64_t monto_max_ = 0;
    std::string digits_;

    std::function<void(uint64_t)> on_monto_entered_;
    std::function<void()> on_cancel_;
};