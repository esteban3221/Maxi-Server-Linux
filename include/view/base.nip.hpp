#pragma once

#include "ui/adw_lvgl.h"

#include <cstddef>
#include <functional>
#include <string>

class VBaseNip {
public:
    explicit VBaseNip(adw::Widget& parent);
    virtual ~VBaseNip() = default;

    // Los callbacks de LVGL y error_timer_ capturan `this`
    VBaseNip(const VBaseNip&) = delete;
    VBaseNip& operator=(const VBaseNip&) = delete;
    VBaseNip(VBaseNip&&) = delete;
    VBaseNip& operator=(VBaseNip&&) = delete;

    void set_modo_monto(bool es_monto);
    void set_titulo(adw::Str titulo);
    void set_max_pin_length(size_t len);
    void set_placeholder(const std::string &);
    void clear();

    bool es_modo_monto() const noexcept;
    const std::string& get_pin() const noexcept;
    double get_monto() const noexcept;

    void mostrar_error(adw::Str mensaje, bool limpiar_entrada = false);

    adw::Box& root() noexcept { return root_; }
    const adw::Box& root() const noexcept { return root_; }
    adw::Box& top_bar() noexcept { return top_bar_; }

protected:
    virtual void on_btn_nip_back();
    virtual void on_btn_nip_enter();

    adw::Box root_;
    adw::Box container_;
    adw::Box top_bar_;
    adw::IconButton v_btn_nip_back_;

private:
    void build_top_bar();
    void build_display();
    void build_keypad();

    lv_obj_t* make_key(adw::Widget& parent, const char* text, bool is_icon,
                       lv_color_t bg, lv_opa_t bg_opa, lv_opa_t act_opa,
                       lv_color_t fg, uint8_t grow, std::function<void()> on_press);

    static void set_key_enabled(lv_obj_t* btn, bool en);
    static std::string format_amount_display(const std::string& raw);

    void on_digit(char d);
    void on_dot();
    void on_backspace();
    void clear_error_state();
    void refresh_display();

    bool es_monto_      = false;
    bool peek_pin_      = false;
    size_t max_pin_len_ = 6;
    std::string buffer_;
    std::string placeholder_ = "Digite NIP";

    adw::Label lbl_titulo_;
    adw::Label lbl_mode_badge_;
    lv_obj_t* display_box_ = nullptr;
    adw::Label lbl_value_;
    adw::IconButton btn_peek_;
    adw::Label lbl_hint_;

    lv_obj_t* btn_dot_ = nullptr;
    lv_obj_t* btn_00_  = nullptr;
    adw::Timer error_timer_;
};