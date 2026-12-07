#include "view/metodo_pago.hpp"

#include <cstdio>

namespace
{
std::string fmt_pesos(int64_t val)
{
    char buf[40];
    std::snprintf(buf, sizeof(buf), "$%lld.00 MXN", static_cast<long long>(val));
    return buf;
}
} // namespace

VMetodoPago::VMetodoPago(adw::Widget &parent)
    : root_(parent, adw::Orientation::Vertical, 0)
    , header_(root_, "Método de Pago", false)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));

    adw::Box body(root_, adw::Orientation::Vertical, 18);
    body.set_flex_grow(1);
    body.set_padding(24);
    body.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // Banner superior de monto
    adw::Box banner(body, adw::Orientation::Horizontal, 24);
    banner.set_size_request(560, LV_SIZE_CONTENT);
    banner.set_padding(18);
    banner.set_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(banner.raw(), ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(banner.raw(), ADW_OPA_CARD_BG, 0);
    lv_obj_set_style_radius(banner.raw(), 14, 0);
    lv_obj_set_style_border_width(banner.raw(), 1, 0);
    lv_obj_set_style_border_color(banner.raw(), ADW_COLOR_ACCENT_TEXT, 0);
    lv_obj_set_style_border_opa(banner.raw(), 110, 0);

    adw::Box col_tot(banner, adw::Orientation::Vertical, 4);
    lv_obj_set_width(col_tot.raw(), LV_SIZE_CONTENT);
    col_tot.set_flex_grow(1);
    col_tot.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    adw::Label lbl_t(col_tot, "TOTAL", ADW_FONT_CAPTION);
    lbl_t.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    v_lbl_total_ = adw::Label(col_tot, "$0.00 MXN", ADW_FONT_TITLE_2, ADW_COLOR_FG);

    adw::Box col_res(banner, adw::Orientation::Vertical, 4);
    lv_obj_set_width(col_res.raw(), LV_SIZE_CONTENT);
    col_res.set_flex_grow(1);
    col_res.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    adw::Label lbl_r(col_res, "RESTANTE POR PAGAR", ADW_FONT_CAPTION);
    lbl_r.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    v_lbl_restante_ = adw::Label(col_res, "$0.00 MXN", ADW_FONT_TITLE_2, ADW_COLOR_ACCENT_TEXT);

    adw::Label lbl_instr(body, "Seleccione cómo desea realizar el pago", ADW_FONT_HEADING, ADW_COLOR_FG);
    lbl_instr.set_color(ADW_COLOR_FG, ADW_OPA_DIM);

    adw::Box grid(body, adw::Orientation::Horizontal, 14);
    grid.set_size_request(560, LV_SIZE_CONTENT);

    v_btn_cash_ = adw::Button(grid, "Efectivo", adw::BtnVariant::Suggested, false);
    v_btn_cash_.set_flex_grow(1);
    v_btn_cash_.set_height(84);

    v_btn_card_ = adw::Button(grid, "Tarjeta", adw::BtnVariant::Default, false);
    v_btn_card_.set_flex_grow(1);
    v_btn_card_.set_height(84);

    v_btn_deferred_ = adw::Button(grid, "Pago Mixto", adw::BtnVariant::Warning, false);
    v_btn_deferred_.set_flex_grow(1);
    v_btn_deferred_.set_height(84);

    // Cancelar
    v_btn_cancela_ = adw::Button(body, "Cancelar Transacción", adw::BtnVariant::Destructive, false);
    v_btn_cancela_.set_size_request(280, 48);
}

void VMetodoPago::set_resumen(int64_t total, int64_t restante)
{
    v_lbl_total_.set_text(fmt_pesos(total));
    v_lbl_restante_.set_text(fmt_pesos(restante));
}

void VMetodoPago::set_deferred_visible(bool visible)
{
    lv_obj_set_hidden(v_btn_deferred_.raw(), !visible);
}