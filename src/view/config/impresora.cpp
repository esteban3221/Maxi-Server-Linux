#include "view/config/impresora.hpp"

VImpresora::VImpresora(adw::Widget &parent)
{
    adw::Box row(parent, adw::Orientation::Horizontal, 16);
    row.set_size_request(lv_pct(100), lv_pct(100));
    row.set_padding(16);

    // Columna izquierda: Configuración
    adw::ScrollView left_scroll(row, 4);
    left_scroll.set_flex_grow(1);
    left_scroll.set_height(lv_pct(100));
    lv_obj_set_style_pad_row(left_scroll.raw(), 14, 0);

    adw::BoxedList list_act(left_scroll, "Impresión Térmica");
    v_switch_impresion_ = adw::SwitchRow(
        list_act, "Activar Impresión", "Emitir ticket al finalizar operación", true, true);
    v_row_test_ = adw::NavRow(
        list_act, LV_SYMBOL_FILE, "Impresión de Prueba", "Enviar ticket de diagnóstico", "Probar", false);

    adw::BoxedList list_vis(left_scroll, "Campos en Ticket");
    v_check_config_[0] = adw::CheckRow(list_vis, "Mensaje de Agradecimiento", "", true, true);
    v_check_config_[1] = adw::CheckRow(list_vis, "Fecha y Hora", "", true, true);
    v_check_config_[2] = adw::CheckRow(list_vis, "Dirección", "", true, true);
    v_check_config_[3] = adw::CheckRow(list_vis, "RFC", "", true, true);
    v_check_config_[4] = adw::CheckRow(list_vis, "Vendedor", "", true, true);
    v_check_config_[5] = adw::CheckRow(list_vis, "Contacto", "", true, false);

    // Columna derecha: Vista previa del ticket
    adw::Box right_col(row, adw::Orientation::Vertical, 8);
    right_col.set_size_request(290, lv_pct(100));

    adw::Label lbl_prev(right_col, "Vista previa", ADW_FONT_HEADING, ADW_COLOR_FG);
    adw::ScrollView ticket_scroll(right_col, 14);
    ticket_scroll.set_flex_grow(1);
    lv_obj_set_style_bg_color(ticket_scroll.raw(), ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(ticket_scroll.raw(), LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ticket_scroll.raw(), 12, 0);
    lv_obj_set_style_border_width(ticket_scroll.raw(), 1, 0);
    lv_obj_set_style_border_color(ticket_scroll.raw(), ADW_COLOR_FG, 0);
    lv_obj_set_style_border_opa(ticket_scroll.raw(), 24, 0);

    v_lbl_ticket_ = adw::Label(ticket_scroll, "", ADW_FONT_MONO, ADW_COLOR_FG);
    v_lbl_ticket_.set_hexpand(true);
    v_lbl_ticket_.set_wrap(true);
}

void VImpresora::set_ticket_preview(const std::string &text)
{
    v_lbl_ticket_.set_text(text);
}