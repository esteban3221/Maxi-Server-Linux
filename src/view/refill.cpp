#include "view/refill.hpp"

#include <cstdio>

namespace
{
std::string fmt_mxn(double val)
{
    char buf[40];
    std::snprintf(buf, sizeof(buf), "$%.2f MXN", val);
    return buf;
}

std::string fmt_denom(double val)
{
    char buf[24];
    if (val < 1.0)
        std::snprintf(buf, sizeof(buf), "$%.2f", val);
    else
        std::snprintf(buf, sizeof(buf), "$%.0f", val);
    return buf;
}
} // namespace

VRefill::VRefill(adw::Widget &parent)
    : root_(parent, adw::Orientation::Vertical, 0)
    , header_(root_, "Recarga de Efectivo (Refill)", false)
    , split_(root_, adw::Orientation::Horizontal, 14)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));
    split_.set_flex_grow(1);
    split_.set_padding(14);

    // ---- Columna izquierda: Tablas de Monedas y Billetes ----
    adw::Box left_col(split_, adw::Orientation::Vertical, 12);
    left_col.set_flex_grow(1);
    lv_obj_set_height(left_col.raw(), lv_pct(100));

    const std::vector<adw::ColumnSpec> cols = {
        {"Denom.",  2, LV_TEXT_ALIGN_LEFT},
        {"Alm.",    1, LV_TEXT_ALIGN_RIGHT},
        {"Recy.",   1, LV_TEXT_ALIGN_RIGHT},
        {"Ingreso", 2, LV_TEXT_ALIGN_RIGHT},
        {"Inmo.",   1, LV_TEXT_ALIGN_RIGHT},
    };

    auto card_mon = create_card(left_col);
    card_mon.set_flex_grow(1);
    adw::Box hdr_mon(card_mon, adw::Orientation::Horizontal, 8);
    hdr_mon.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    adw::Label title_mon(hdr_mon, "Monedas", ADW_FONT_HEADING);
    title_mon.set_flex_grow(1);
    v_lbl_total_parcial_monedas_ = create_pill_badge(hdr_mon, ADW_COLOR_SUCCESS_TEXT);
    v_tree_reciclador_monedas_ = adw::ColumnView(card_mon, cols);

    auto card_bil = create_card(left_col);
    card_bil.set_flex_grow(1);
    adw::Box hdr_bil(card_bil, adw::Orientation::Horizontal, 8);
    hdr_bil.set_align(LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    adw::Label title_bil(hdr_bil, "Billetes", ADW_FONT_HEADING);
    title_bil.set_flex_grow(1);
    v_lbl_total_parcial_billetes_ = create_pill_badge(hdr_bil, ADW_COLOR_SUCCESS_TEXT);
    v_tree_reciclador_billetes_ = adw::ColumnView(card_bil, cols);

    // ---- Columna derecha: KPIs y botón Detener ----
    adw::Box right_col(split_, adw::Orientation::Vertical, 12);
    right_col.set_size_request(240, lv_pct(100));

    adw::Box status_box(right_col, adw::Orientation::Horizontal, 8);
    status_box.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    status_box.set_padding(8);
    lv_obj_set_style_radius(status_box.raw(), 10, 0);
    lv_obj_set_style_bg_color(status_box.raw(), ADW_COLOR_SUCCESS_TEXT, 0);
    lv_obj_set_style_bg_opa(status_box.raw(), 26, 0);
    status_pill_ = status_box.raw();
    lbl_status_ = adw::Label(status_box, LV_SYMBOL_OK "  Aceptando efectivo", ADW_FONT_CAPTION, ADW_COLOR_SUCCESS_TEXT);

    v_lbl_total_ = build_kpi_card(right_col, "Total General", ADW_COLOR_ACCENT_TEXT, ADW_FONT_MONO_LG, true);
    v_lbl_total_monedas_ = build_kpi_card(right_col, "Total Monedas", ADW_COLOR_FG, ADW_FONT_MONO);
    v_lbl_total_billetes_ = build_kpi_card(right_col, "Total Billetes", ADW_COLOR_FG, ADW_FONT_MONO);

    adw::Box spacer(right_col);
    spacer.set_flex_grow(1);

    v_btn_deten_ = adw::Button(right_col, "Detener", adw::BtnVariant::Destructive, false);
    v_btn_deten_.set_hexpand(true);
    v_btn_deten_.set_height(48);

    v_btn_deten_.signal_clicked().connect([this]()
    {
        adw::AlertDialog::show(
            "¿Detener recarga?",
            "Se cerrará la sesión de refill y se guardará el ingreso acumulado.",
            "Continuar",
            "Detener",
            adw::BtnVariant::Destructive,
            [this]()
            {
                if (on_detener_)
                    on_detener_();
            });
    });
}

adw::Box VRefill::create_card(adw::Widget &parent, bool accent_border)
{
    adw::Box card(parent, adw::Orientation::Vertical, 8);
    card.set_padding(12);
    lv_obj_set_style_bg_color(card.raw(), ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(card.raw(), ADW_OPA_CARD_BG, 0);
    lv_obj_set_style_radius(card.raw(), 12, 0);
    lv_obj_set_style_border_width(card.raw(), 1, 0);
    lv_obj_set_style_border_color(card.raw(), accent_border ? ADW_COLOR_ACCENT_TEXT : ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(card.raw(), accent_border ? 110 : 45, 0);
    return card;
}

adw::Label VRefill::create_pill_badge(adw::Widget &parent, lv_color_t color)
{
    lv_obj_t *pill = lv_obj_create(parent.raw());
    lv_obj_remove_style_all(pill);
    adw_set_scrollable(pill, false);
    lv_obj_set_size(pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(pill, color, 0);
    lv_obj_set_style_bg_opa(pill, 34, 0);
    lv_obj_set_style_pad_hor(pill, 10, 0);
    lv_obj_set_style_pad_ver(pill, 3, 0);

    adw::Widget pill_w(pill);
    return adw::Label(pill_w, "+$0.00 MXN", ADW_FONT_MONO, color);
}

adw::Label VRefill::build_kpi_card(adw::Widget &parent, const char *title, lv_color_t color, const lv_font_t *font, bool accent_border)
{
    auto card = create_card(parent, accent_border);
    adw::Label lbl_t(card, title, ADW_FONT_CAPTION);
    lbl_t.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    return adw::Label(card, "$0.00 MXN", font, color);
}

void VRefill::set_mostrar_cassette(bool visible)
{
    mostrar_cassette_ = visible;
}

void VRefill::set_estado_activo(bool activo)
{
    lv_color_t col = activo ? ADW_COLOR_SUCCESS_TEXT : ADW_COLOR_WARNING_TEXT;
    if (status_pill_)
        lv_obj_set_style_bg_color(status_pill_, col, 0);
    lbl_status_.set_color(col);
    lbl_status_.set_text(activo ? LV_SYMBOL_OK "  Aceptando efectivo" : LV_SYMBOL_PAUSE "  Recarga detenida");
    v_btn_deten_.set_sensitive(activo);
}

void VRefill::update_table_row(adw::ColumnView &table, size_t idx, const std::shared_ptr<MLevelCash> &item, bool show_alm)
{
    if (!item)
        return;

    table.set_cell(idx, 0, fmt_denom(item->m_denominacion));
    table.set_cell(idx, 1, show_alm ? std::to_string(item->m_cant_alm) : "--", ADW_COLOR_FG, show_alm ? LV_OPA_COVER : ADW_OPA_DIM);
    table.set_cell(idx, 2, std::to_string(item->m_cant_recy));

    if (item->m_ingreso > 0)
        table.set_cell(idx, 3, "+" + std::to_string(item->m_ingreso), ADW_COLOR_SUCCESS_TEXT);
    else
        table.set_cell(idx, 3, "0", ADW_COLOR_FG, ADW_OPA_DIM);

    table.set_cell(idx, 4, std::to_string(item->m_nivel_inmo), ADW_COLOR_FG, ADW_OPA_DIM);
}

void VRefill::render_monedas(const std::vector<std::shared_ptr<MLevelCash>> &items)
{
    v_tree_reciclador_monedas_.clear_highlights();
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (i >= monedas_rows_)
        {
            v_tree_reciclador_monedas_.add_row({"--", "--", "0", "0", "0"});
            ++monedas_rows_;
        }
        update_table_row(v_tree_reciclador_monedas_, i, items[i], false);
    }
}

void VRefill::render_billetes(const std::vector<std::shared_ptr<MLevelCash>> &items)
{
    v_tree_reciclador_billetes_.clear_highlights();
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (i >= billetes_rows_)
        {
            v_tree_reciclador_billetes_.add_row({"--", "--", "0", "0", "0"});
            ++billetes_rows_;
        }
        update_table_row(v_tree_reciclador_billetes_, i, items[i], mostrar_cassette_);
    }
}

void VRefill::update_moneda_row(size_t idx, const std::shared_ptr<MLevelCash> &item, bool highlight)
{
    v_tree_reciclador_monedas_.clear_highlights();
    v_tree_reciclador_billetes_.clear_highlights();
    if (idx < monedas_rows_)
    {
        update_table_row(v_tree_reciclador_monedas_, idx, item, false);
        v_tree_reciclador_monedas_.set_row_highlight(idx, highlight);
    }
}

void VRefill::update_billete_row(size_t idx, const std::shared_ptr<MLevelCash> &item, bool highlight)
{
    v_tree_reciclador_monedas_.clear_highlights();
    v_tree_reciclador_billetes_.clear_highlights();
    if (idx < billetes_rows_)
    {
        update_table_row(v_tree_reciclador_billetes_, idx, item, mostrar_cassette_);
        v_tree_reciclador_billetes_.set_row_highlight(idx, highlight);
    }
}

void VRefill::set_totales(double total_general, double total_mon, double parcial_mon, double total_bil, double parcial_bil)
{
    v_lbl_total_.set_text(fmt_mxn(total_general));
    v_lbl_total_monedas_.set_text(fmt_mxn(total_mon));
    v_lbl_total_parcial_monedas_.set_text("+" + fmt_mxn(parcial_mon));
    v_lbl_total_billetes_.set_text(fmt_mxn(total_bil));
    v_lbl_total_parcial_billetes_.set_text("+" + fmt_mxn(parcial_bil));
}