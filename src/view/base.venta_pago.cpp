#include "view/base.venta_pago.hpp"

#include <cstdio>
#include <filesystem>

namespace
{
    std::string fmt_pesos(int64_t val)
    {
        char buf[40];
        std::snprintf(buf, sizeof(buf), "$%lld.00 MXN", static_cast<long long>(val));
        return buf;
    }

    void set_obj_visible(lv_obj_t *obj, bool visible)
    {
        if (obj)
            lv_obj_set_hidden(obj, !visible);
    }
} // namespace

BVentaPago::BVentaPago(adw::Widget &parent)
    : root_(parent, adw::Orientation::Vertical, 0), header_(root_, "Operación en Efectivo", false), split_(root_, adw::Orientation::Horizontal, 16)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));
    split_.set_flex_grow(1);
    split_.set_padding(18);

    // ---- Panel izquierdo: Identidad y estado ----
    auto left_card = create_card(split_, false);
    left_card.set_size_request(250, lv_pct(100));
    left_card.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    left_card.set_padding(20);

    v_img_logo_ = lv_image_create(left_card.raw());
    lv_obj_set_size(v_img_logo_, 140, 140);
    set_obj_visible(v_img_logo_, false);

    v_lbl_logo_fallback_ = adw::Label(left_card, "$", ADW_FONT_TITLE_1, ADW_COLOR_ACCENT_TEXT);

    v_lbl_titulo_ = adw::Label(left_card, "Venta", ADW_FONT_TITLE_2, ADW_COLOR_FG);
    lv_obj_set_style_text_align(v_lbl_titulo_.raw(), LV_TEXT_ALIGN_CENTER, 0);

    v_lbl_subtitulo_ = adw::Label(left_card, "Inserte billetes o monedas en el cajero", ADW_FONT_CAPTION, ADW_COLOR_FG);
    v_lbl_subtitulo_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    v_lbl_subtitulo_.set_width(lv_pct(100));
    v_lbl_subtitulo_.set_wrap(true);
    lv_obj_set_style_text_align(v_lbl_subtitulo_.raw(), LV_TEXT_ALIGN_CENTER, 0);

    // ---- Panel derecho: Montos KPI + Botones ----
    adw::Box right_col(split_, adw::Orientation::Vertical, 12);
    right_col.set_flex_grow(1);
    lv_obj_set_height(right_col.raw(), lv_pct(100));

    // KPI principal: Total
    auto card_total = create_card(right_col, true);
    card_total.set_width(lv_pct(100));
    card_total.set_padding(16);
    adw::Label lbl_t(card_total, "TOTAL A PAGAR", ADW_FONT_CAPTION);
    lbl_t.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    v_lbl_monto_total_ = adw::Label(card_total, "$0.00 MXN", ADW_FONT_TITLE_1, ADW_COLOR_ACCENT_TEXT);

    // Filas secundarias: Recibido / Faltante / Cambio
    v_lbl_recibido_ = create_kpi_row(right_col, "Recibido", ADW_COLOR_SUCCESS_TEXT);
    v_lbl_faltante_ = create_kpi_row(right_col, "Faltante", ADW_COLOR_WARNING_TEXT);
    v_lbl_cambio_ = create_kpi_row(right_col, "Cambio", ADW_COLOR_ACCENT_TEXT, &card_cambio_);

    adw::Box spacer(right_col);
    spacer.set_flex_grow(1);

    // Acciones inferiores
    adw::Box actions(right_col, adw::Orientation::Horizontal, 12);
    actions.set_width(lv_pct(100));

    v_btn_retry_ = adw::Button(actions, "Reintentar", adw::BtnVariant::Suggested, false);
    v_btn_retry_.set_flex_grow(1);
    v_btn_retry_.set_height(48);
    v_btn_retry_.signal_clicked().connect([this]()
                                          { on_btn_retry_click(); });

    v_btn_cancel_ = adw::Button(actions, "Cancelar", adw::BtnVariant::Destructive, false);
    v_btn_cancel_.set_flex_grow(1);
    v_btn_cancel_.set_height(48);
    v_btn_cancel_.signal_clicked().connect([this]()
                                           { on_btn_cancel_click(); });
}

adw::Box BVentaPago::create_card(adw::Widget &parent, bool accent)
{
    adw::Box card(parent, adw::Orientation::Vertical, 6);
    card.set_padding(12);
    lv_obj_set_style_bg_color(card.raw(), ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(card.raw(), ADW_OPA_CARD_BG, 0);
    lv_obj_set_style_radius(card.raw(), 12, 0);
    lv_obj_set_style_border_width(card.raw(), 1, 0);
    lv_obj_set_style_border_color(card.raw(), accent ? ADW_COLOR_ACCENT_TEXT : ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(card.raw(), accent ? 110 : 45, 0);
    return card;
}

adw::Label BVentaPago::create_kpi_row(adw::Widget &parent, const char *label, lv_color_t color, lv_obj_t **out_card)
{
    adw::Box row(parent, adw::Orientation::Horizontal, 12);
    row.set_width(lv_pct(100));
    row.set_padding(14);
    row.set_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(row.raw(), ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(row.raw(), ADW_OPA_CARD_BG, 0);
    lv_obj_set_style_radius(row.raw(), 12, 0);

    adw::Label lbl_k(row, label, ADW_FONT_HEADING, ADW_COLOR_FG);
    lbl_k.set_color(ADW_COLOR_FG, ADW_OPA_DIM);

    adw::Label lbl_v(row, "$0.00 MXN", ADW_FONT_MONO_LG, color);

    if (out_card)
        *out_card = row.raw();
    return lbl_v;
}

void BVentaPago::set_titulo(const std::string &titulo)
{
    v_lbl_titulo_.set_text(titulo);
    header_.set_title(titulo);
}

void BVentaPago::set_subtitulo(const std::string &subtitulo)
{
    v_lbl_subtitulo_.set_text(subtitulo);
}

void BVentaPago::set_montos(int64_t total, int64_t recibido, int64_t faltante, int64_t cambio)
{
    v_lbl_monto_total_.set_text(fmt_pesos(total));
    v_lbl_recibido_.set_text(fmt_pesos(recibido));
    v_lbl_faltante_.set_text(fmt_pesos(faltante));
    v_lbl_cambio_.set_text(fmt_pesos(cambio));
}

void BVentaPago::set_cambio_visible(bool visible)
{
    set_obj_visible(card_cambio_, visible);
}

void BVentaPago::set_retry_visible(bool visible)
{
    set_obj_visible(v_btn_retry_.raw(), visible);
}

void BVentaPago::set_logo_from_file(const std::string &path)
{
    std::error_code ec;
    if (path.empty() || !std::filesystem::is_regular_file(path, ec))
    {
        set_obj_visible(v_img_logo_, false);
        set_obj_visible(v_lbl_logo_fallback_.raw(), true);
        return;
    }

#if defined(LV_USE_FS_POSIX) && LV_USE_FS_POSIX
    lv_img_path_ = std::string(1, static_cast<char>(LV_FS_POSIX_LETTER)) + ":" + path;
    lv_image_set_src(v_img_logo_, lv_img_path_.c_str());
    set_obj_visible(v_img_logo_, true);
    set_obj_visible(v_lbl_logo_fallback_.raw(), false);
#else
    set_obj_visible(v_img_logo_, false);
    set_obj_visible(v_lbl_logo_fallback_.raw(), true);
#endif
}