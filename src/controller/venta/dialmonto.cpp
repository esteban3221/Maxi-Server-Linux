#include "controller/venta/dialmonto.hpp"

#include <array>

DialMonto::DialMonto(adw::Widget &parent)
    : root_(parent, adw::Orientation::Vertical, 0)
    , header_(root_, "Monto a Pagar", true)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));

    header_.signal_back_clicked().connect([this]()
    {
        clear();
        if (on_cancel_)
            on_cancel_();
    });

    adw::Box body(root_, adw::Orientation::Vertical, 14);
    body.set_flex_grow(1);
    body.set_padding(18);
    body.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lbl_info_ = adw::Label(body, "Ingrese el monto", ADW_FONT_BODY, ADW_COLOR_FG);
    lbl_info_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);

    adw::Box disp(body, adw::Orientation::Horizontal, 8);
    disp.set_size_request(340, 62);
    disp.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(disp.raw(), ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(disp.raw(), LV_OPA_COVER, 0);
    lv_obj_set_style_radius(disp.raw(), 12, 0);
    lv_obj_set_style_border_width(disp.raw(), 1, 0);
    lv_obj_set_style_border_color(disp.raw(), ADW_COLOR_ACCENT_TEXT, 0);
    lv_obj_set_style_border_opa(disp.raw(), 110, 0);

    lbl_monto_ = adw::Label(disp, "$0 MXN", ADW_FONT_TITLE_1, ADW_COLOR_ACCENT_TEXT);

    // Teclado numérico 4x3
    static constexpr std::array<std::array<const char *, 3>, 4> kKeys = {{
        {"1", "2", "3"},
        {"4", "5", "6"},
        {"7", "8", "9"},
        {"Borrar", "0", "OK"},
    }};

    adw::Box pad(body, adw::Orientation::Vertical, 8);
    pad.set_size_request(340, LV_SIZE_CONTENT);

    for (size_t r = 0; r < 4; ++r)
    {
        adw::Box row(pad, adw::Orientation::Horizontal, 8);
        row.set_width(lv_pct(100));

        for (size_t c = 0; c < 3; ++c)
        {
            const char *txt = kKeys[r][c];
            adw::BtnVariant var = adw::BtnVariant::Default;
            if (r == 3 && c == 0) var = adw::BtnVariant::Warning;
            if (r == 3 && c == 2) var = adw::BtnVariant::Suggested;

            adw::Button btn(row, txt, var, false);
            btn.set_flex_grow(1);
            btn.set_height(58);

            if (r == 3 && c == 0)
            {
                btn.signal_clicked().connect([this]() { backspace(); });
            }
            else if (r == 3 && c == 2)
            {
                btn.signal_clicked().connect([this]()
                {
                    uint64_t val = digits_.empty() ? 0 : std::stoull(digits_);
                    if (val == 0)
                    {
                        adw::Toast::show("Ingrese un monto mayor a $0", 1600);
                        return;
                    }
                    if (on_monto_entered_)
                        on_monto_entered_(val);
                });
            }
            else
            {
                const char digit = txt[0];
                btn.signal_clicked().connect([this, digit]() { append_digit(digit); });
            }
        }
    }
}

void DialMonto::configurar(const std::string &metodo, uint64_t monto_max)
{
    metodo_ = metodo;
    monto_max_ = monto_max;
    digits_.clear();
    lbl_info_.set_text("Pago con " + metodo_ + " — Máximo disponible: $" + std::to_string(monto_max_) + " MXN");
    update_display();
}

void DialMonto::clear()
{
    digits_.clear();
    update_display();
}

void DialMonto::append_digit(char d)
{
    if (digits_.size() >= 7)
        return;
    if (digits_.empty() && d == '0')
        return;
    digits_.push_back(d);
    update_display();
}

void DialMonto::backspace()
{
    if (!digits_.empty())
        digits_.pop_back();
    update_display();
}

void DialMonto::update_display()
{
    lbl_monto_.set_text("$" + (digits_.empty() ? std::string("0") : digits_) + " MXN");
}