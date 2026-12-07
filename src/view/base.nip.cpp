#include "view/base.nip.hpp"

#include <cstdlib>
#include <utility>

VBaseNip::VBaseNip(adw::Widget& parent)
    : root_(parent, adw::Orientation::Vertical, 0)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));
    root_.set_flex_grow(1);
    root_.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    root_.set_padding(14);

    // Columna centrada que luce bien en 800x480, 1024x600 o vertical
    container_ = adw::Box(root_, adw::Orientation::Vertical, 12);
    container_.set_size_request(470, lv_pct(100));
    lv_obj_set_style_max_height(container_.raw(), 456, 0);

    build_top_bar();
    build_display();
    build_keypad();

    set_modo_monto(false);
}

void VBaseNip::set_placeholder(const std::string &text)
{
    placeholder_ = text;
    refresh_display();
}

void VBaseNip::set_modo_monto(bool es_monto)
{
    es_monto_ = es_monto;
    peek_pin_ = false;
    buffer_.clear();
    clear_error_state();

    lbl_titulo_.set_text(es_monto_ ? "Ingrese el monto" : "Acceso con NIP");
    lbl_mode_badge_.set_text(es_monto_ ? "MXN" : "PIN");
    btn_peek_.set_visible(!es_monto_);
    btn_peek_.set_icon(LV_SYMBOL_EYE_OPEN);

    set_key_enabled(btn_dot_, es_monto_);
    set_key_enabled(btn_00_, es_monto_);

    refresh_display();
}

void VBaseNip::set_titulo(adw::Str titulo)
{
    lbl_titulo_.set_text(titulo);
}

void VBaseNip::set_max_pin_length(size_t len)
{
    max_pin_len_ = (len > 0) ? len : 6;
}

void VBaseNip::clear()
{
    buffer_.clear();
    clear_error_state();
    refresh_display();
}

bool VBaseNip::es_modo_monto() const noexcept
{
    return es_monto_;
}

const std::string& VBaseNip::get_pin() const noexcept
{
    return buffer_;
}

double VBaseNip::get_monto() const noexcept
{
    if (buffer_.empty()) return 0.0;
    return std::strtod(buffer_.c_str(), nullptr);
}

void VBaseNip::mostrar_error(adw::Str mensaje, bool limpiar_entrada)
{
    if (limpiar_entrada) {
        buffer_.clear();
        refresh_display();
    }

    lv_obj_set_style_border_color(display_box_, ADW_COLOR_ERROR_TEXT, 0);
    lv_obj_set_style_border_opa(display_box_, LV_OPA_COVER, 0);
    lbl_hint_.set_text(mensaje);
    lbl_hint_.set_color(ADW_COLOR_ERROR_TEXT);

    error_timer_.start(1800, [this]() {
        clear_error_state();
        return false;
    });
}

void VBaseNip::on_btn_nip_back() {}

void VBaseNip::on_btn_nip_enter() {}

void VBaseNip::build_top_bar()
{
    top_bar_ = adw::Box(container_, adw::Orientation::Horizontal, 12);
    top_bar_.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    v_btn_nip_back_ = adw::IconButton(top_bar_, LV_SYMBOL_LEFT, adw::BtnVariant::Default);
    v_btn_nip_back_.set_size_request(42, 42);
    v_btn_nip_back_.signal_clicked().connect([this]() { on_btn_nip_back(); });

    lbl_titulo_ = adw::Label(top_bar_, "Acceso con NIP", ADW_FONT_TITLE_3, ADW_COLOR_FG);
    lbl_titulo_.set_flex_grow(1);

    // Píldora discreta de modo ("PIN" / "MXN")
    lv_obj_t* badge = lv_obj_create(top_bar_.raw());
    lv_obj_remove_style_all(badge);
    adw_set_scrollable(badge, false);
    lv_obj_set_size(badge, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(badge, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(badge, ADW_COLOR_ACCENT_TEXT, 0);
    lv_obj_set_style_bg_opa(badge, 30, 0);
    lv_obj_set_style_pad_hor(badge, 12, 0);
    lv_obj_set_style_pad_ver(badge, 4, 0);

    adw::Widget badge_w(badge);
    lbl_mode_badge_ = adw::Label(badge_w, "PIN", ADW_FONT_MONO, ADW_COLOR_ACCENT_TEXT);
}

void VBaseNip::build_display()
{
    display_box_ = lv_obj_create(container_.raw());
    lv_obj_remove_style_all(display_box_);
    adw_set_scrollable(display_box_, false);
    lv_obj_set_size(display_box_, lv_pct(100), 76);
    lv_obj_set_flex_flow(display_box_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(display_box_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(display_box_, 16, 0);
    lv_obj_set_style_pad_column(display_box_, 10, 0);
    lv_obj_set_style_radius(display_box_, 14, 0);
    lv_obj_set_style_bg_color(display_box_, ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(display_box_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(display_box_, 2, 0);
    lv_obj_set_style_border_color(display_box_, ADW_COLOR_FG, 0);
    lv_obj_set_style_border_opa(display_box_, 28, 0);

    adw::Widget disp_w(display_box_);
    lbl_value_ = adw::Label(disp_w, "Digite NIP", ADW_FONT_TITLE_1, ADW_COLOR_FG);
    lbl_value_.set_flex_grow(1);
    lv_obj_set_style_text_align(lbl_value_.raw(), LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(lbl_value_.raw(), LV_LABEL_LONG_CLIP);

    btn_peek_ = adw::IconButton(disp_w, LV_SYMBOL_EYE_OPEN, adw::BtnVariant::Flat);
    btn_peek_.signal_clicked().connect([this]() {
        peek_pin_ = !peek_pin_;
        btn_peek_.set_icon(peek_pin_ ? LV_SYMBOL_EYE_CLOSE : LV_SYMBOL_EYE_OPEN);
        refresh_display();
    });

    lbl_hint_ = adw::Label(container_, "", ADW_FONT_CAPTION, ADW_COLOR_FG);
    lbl_hint_.set_hexpand(true);
    lv_obj_set_style_text_align(lbl_hint_.raw(), LV_TEXT_ALIGN_CENTER, 0);
}

lv_obj_t* VBaseNip::make_key(adw::Widget& parent, const char* text, bool is_icon,
                             lv_color_t bg, lv_opa_t bg_opa, lv_opa_t act_opa,
                             lv_color_t fg, uint8_t grow, std::function<void()> on_press)
{
    lv_obj_t* btn = lv_button_create(parent.raw());
    lv_obj_remove_style_all(btn);
    lv_obj_set_size(btn, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_grow(btn, grow);
    lv_obj_set_style_radius(btn, 12, 0);
    lv_obj_set_style_bg_color(btn, bg, 0);
    lv_obj_set_style_bg_opa(btn, bg_opa, 0);
    lv_obj_set_style_bg_opa(btn, act_opa, LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, ADW_OPA_DIM, LV_STATE_DISABLED);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(btn, 50, 0);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, is_icon ? ADW_FONT_ICONS : ADW_FONT_TITLE_2, 0);
    lv_obj_set_style_text_color(lbl, fg, 0);
    lv_obj_center(lbl);

    adw::detail::connect_raw(btn, LV_EVENT_CLICKED, [fn = std::move(on_press)](lv_event_t*) {
        if (fn) fn();
    });
    return btn;
}

void VBaseNip::set_key_enabled(lv_obj_t* btn, bool en)
{
    if (!btn) return;
    if (en) {
        lv_obj_remove_state(btn, LV_STATE_DISABLED);
        adw_set_clickable(btn, true);
    } else {
        lv_obj_add_state(btn, LV_STATE_DISABLED);
        adw_set_clickable(btn, false);
    }
}

void VBaseNip::build_keypad()
{
    adw::Box pad(container_, adw::Orientation::Horizontal, 10);
    pad.set_flex_grow(1);

    // Izquierda (3 columnas x 4 filas de dígitos)
    adw::Box digits_col(pad, adw::Orientation::Vertical, 8);
    digits_col.set_flex_grow(3);
    digits_col.set_height(lv_pct(100));

    auto add_digit_row = [&](const char* a, const char* b, const char* c) {
        adw::Box row(digits_col, adw::Orientation::Horizontal, 8);
        row.set_flex_grow(1);
        for (const char* k : {a, b, c}) {
            const char ch = k[0];
            make_key(row, k, false, ADW_COLOR_FG, ADW_OPA_CTRL_BG, ADW_OPA_CTRL_ACT,
                     ADW_COLOR_FG, 1, [this, ch]() { on_digit(ch); });
        }
    };

    add_digit_row("1", "2", "3");
    add_digit_row("4", "5", "6");
    add_digit_row("7", "8", "9");

    // Fila 4: [ . ]  [ 0 ]  [ 00 ]
    adw::Box row4(digits_col, adw::Orientation::Horizontal, 8);
    row4.set_flex_grow(1);
    btn_dot_ = make_key(row4, ".", false, ADW_COLOR_FG, ADW_OPA_CARD_BG, ADW_OPA_CTRL_ACT,
                        ADW_COLOR_FG, 1, [this]() { on_dot(); });
    make_key(row4, "0", false, ADW_COLOR_FG, ADW_OPA_CTRL_BG, ADW_OPA_CTRL_ACT,
             ADW_COLOR_FG, 1, [this]() { on_digit('0'); });
    btn_00_ = make_key(row4, "00", false, ADW_COLOR_FG, ADW_OPA_CARD_BG, ADW_OPA_CTRL_ACT,
                       ADW_COLOR_FG, 1, [this]() {
                           on_digit('0');
                           on_digit('0');
                       });

    // Derecha (columna de acciones: Borrar, Limpiar, Aceptar x2)
    adw::Box actions_col(pad, adw::Orientation::Vertical, 8);
    actions_col.set_flex_grow(1);
    actions_col.set_height(lv_pct(100));

    make_key(actions_col, LV_SYMBOL_BACKSPACE, true,
             ADW_COLOR_WARNING_TEXT, 32, 65, ADW_COLOR_WARNING_TEXT, 1,
             [this]() { on_backspace(); });

    make_key(actions_col, "C", false,
             ADW_COLOR_ERROR_TEXT, 30, 65, ADW_COLOR_ERROR_TEXT, 1,
             [this]() { clear(); });

    // Botón Aceptar de doble altura
    lv_obj_t* btn_ok = lv_button_create(actions_col.raw());
    lv_obj_remove_style_all(btn_ok);
    lv_obj_set_size(btn_ok, lv_pct(100), lv_pct(100));
    lv_obj_set_flex_grow(btn_ok, 2);
    lv_obj_set_flex_flow(btn_ok, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(btn_ok, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(btn_ok, 6, 0);
    lv_obj_set_style_radius(btn_ok, 12, 0);
    lv_obj_set_style_bg_color(btn_ok, ADW_COLOR_ACCENT_BG, 0);
    lv_obj_set_style_bg_opa(btn_ok, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn_ok, ADW_COLOR_ACCENT_ACT, LV_STATE_PRESSED);

    adw::Widget ok_w(btn_ok);
    adw::Label ok_ico(ok_w, LV_SYMBOL_OK, ADW_FONT_ICONS, ADW_COLOR_FG);
    adw::Label ok_txt(ok_w, "Aceptar", ADW_FONT_HEADING, ADW_COLOR_FG);
    adw_set_clickable(ok_ico.raw(), false);
    adw_set_clickable(ok_txt.raw(), false);

    adw::detail::connect_raw(btn_ok, LV_EVENT_CLICKED, [this](lv_event_t*) {
        on_btn_nip_enter();
    });
}

void VBaseNip::on_digit(char d)
{
    clear_error_state();

    if (!es_monto_) {
        if (buffer_.size() >= max_pin_len_) return;
        buffer_.push_back(d);
        refresh_display();
        return;
    }

    // Modo Monto: hasta 6 dígitos enteros (999,999) y 2 decimales
    size_t dot = buffer_.find('.');
    if (dot == std::string::npos) {
        if (buffer_ == "0") {
            if (d == '0') return;
            buffer_.assign(1, d);
        } else {
            if (buffer_.size() >= 6) return;
            buffer_.push_back(d);
        }
    } else {
        size_t decimals = buffer_.size() - dot - 1;
        if (decimals >= 2) return;
        buffer_.push_back(d);
    }
    refresh_display();
}

void VBaseNip::on_dot()
{
    if (!es_monto_) return;
    clear_error_state();
    if (buffer_.find('.') != std::string::npos) return;
    if (buffer_.empty()) buffer_ = "0.";
    else                 buffer_.push_back('.');
    refresh_display();
}

void VBaseNip::on_backspace()
{
    clear_error_state();
    if (!buffer_.empty()) {
        buffer_.pop_back();
        refresh_display();
    }
}

void VBaseNip::clear_error_state()
{
    lv_obj_set_style_border_color(display_box_, ADW_COLOR_FG, 0);
    lv_obj_set_style_border_opa(display_box_, 28, 0);
    lbl_hint_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    lbl_hint_.set_text(
        es_monto_
            ? "Máximo $999,999.99 MXN · Hasta 2 decimales"
            : "Ingrese su clave de acceso y pulse Aceptar");
}

std::string VBaseNip::format_amount_display(const std::string& raw)
{
    size_t dot = raw.find('.');
    std::string int_part  = (dot == std::string::npos) ? raw : raw.substr(0, dot);
    std::string frac_part = (dot == std::string::npos) ? ""  : raw.substr(dot);

    std::string grouped;
    grouped.reserve(int_part.size() + int_part.size() / 3);
    for (size_t i = 0; i < int_part.size(); ++i) {
        if (i > 0 && ((int_part.size() - i) % 3 == 0)) grouped.push_back(',');
        grouped.push_back(int_part[i]);
    }
    return "$ " + grouped + frac_part + " MXN";
}

void VBaseNip::refresh_display()
{
    if (!es_monto_) {
        if (buffer_.empty()) {
            lbl_value_.set_font(ADW_FONT_TITLE_2);
            lbl_value_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
            lbl_value_.set_text(placeholder_);
        } else if (peek_pin_) {
            std::string spaced;
            spaced.reserve(buffer_.size() * 3);
            for (size_t i = 0; i < buffer_.size(); ++i) {
                if (i > 0) spaced += "  ";
                spaced.push_back(buffer_[i]);
            }
            lbl_value_.set_font(ADW_FONT_MONO_LG);
            lbl_value_.set_color(ADW_COLOR_ACCENT_TEXT, LV_OPA_COVER);
            lbl_value_.set_text(spaced);
        } else {
            std::string dots;
            dots.reserve(buffer_.size() * 5);
            for (size_t i = 0; i < buffer_.size(); ++i) {
                if (i > 0) dots += "  ";
                dots += "\xE2\x80\xA2"; // '•' (U+2022)
            }
            lbl_value_.set_font(ADW_FONT_TITLE_1);
            lbl_value_.set_color(ADW_COLOR_FG, LV_OPA_COVER);
            lbl_value_.set_text(dots);
        }
        return;
    }

    if (buffer_.empty()) {
        lbl_value_.set_font(ADW_FONT_MONO_LG);
        lbl_value_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
        lbl_value_.set_text("$ 0.00 MXN");
    } else {
        lbl_value_.set_font(ADW_FONT_MONO_LG);
        lbl_value_.set_color(ADW_COLOR_SUCCESS_TEXT, LV_OPA_COVER);
        lbl_value_.set_text(format_amount_display(buffer_));
    }
}