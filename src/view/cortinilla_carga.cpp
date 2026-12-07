#include "view/cortinilla_carga.hpp"

#include <utility>

ViewCarga::ViewCarga(adw::Widget &parent)
    : root_(parent, adw::Orientation::Vertical, 24)
{
    build_ui();
    modo(Tarjeta);
}

void ViewCarga::build_ui()
{
    root_.set_size_request(lv_pct(100), lv_pct(100));
    root_.set_flex_grow(1);
    root_.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    root_.set_padding(28);

    // Contenedor circular para el ícono principal
    icon_badge_ = lv_obj_create(root_.raw());
    lv_obj_remove_style_all(icon_badge_);
    adw_set_scrollable(icon_badge_, false);
    lv_obj_set_size(icon_badge_, 96, 96);
    lv_obj_set_flex_flow(icon_badge_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(icon_badge_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(icon_badge_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(icon_badge_, ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(icon_badge_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(icon_badge_, 2, 0);
    lv_obj_set_style_border_color(icon_badge_, ADW_COLOR_FG, 0);
    lv_obj_set_style_border_opa(icon_badge_, 26, 0);

    adw::Widget badge_w(icon_badge_);
    v_lbl_icon_ = adw::Label(badge_w, LV_SYMBOL_WIFI, &lv_font_montserrat_28, ADW_COLOR_ACCENT_TEXT);

    // Bloque de textos
    adw::Box text_box(root_, adw::Orientation::Vertical, 8);
    text_box.set_width(lv_pct(85));
    lv_obj_set_style_max_width(text_box.raw(), 560, 0);
    text_box.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    v_lbl_main_ = adw::Label(text_box, "Terminal de Pago Activa", ADW_FONT_TITLE_1, ADW_COLOR_FG);
    lv_obj_set_width(v_lbl_main_.raw(), lv_pct(100));
    lv_obj_set_style_text_align(v_lbl_main_.raw(), LV_TEXT_ALIGN_CENTER, 0);

    v_lbl_sub_ = adw::Label(text_box, "", ADW_FONT_HEADING, ADW_COLOR_FG);
    v_lbl_sub_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    lv_obj_set_width(v_lbl_sub_.raw(), lv_pct(100));
    lv_label_set_long_mode(v_lbl_sub_.raw(), LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(v_lbl_sub_.raw(), LV_TEXT_ALIGN_CENTER, 0);

    // Spinner nativo de LVGL 9
    v_spinner_ = lv_spinner_create(root_.raw());
    lv_spinner_set_anim_params(v_spinner_, 1000, 200);
    lv_obj_set_size(v_spinner_, 52, 52);
    lv_obj_set_style_arc_width(v_spinner_, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_color(v_spinner_, ADW_COLOR_FG, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(v_spinner_, 30, LV_PART_MAIN);
    lv_obj_set_style_arc_width(v_spinner_, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(v_spinner_, ADW_COLOR_ACCENT_BG, LV_PART_INDICATOR);

    // Botón destructivo tipo pill ("Cancelar")
    v_btn_cancel_ = lv_button_create(root_.raw());
    lv_obj_remove_style_all(v_btn_cancel_);
    lv_obj_set_size(v_btn_cancel_, 200, 48);
    lv_obj_set_style_margin_top(v_btn_cancel_, 8, 0);
    lv_obj_set_style_radius(v_btn_cancel_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(v_btn_cancel_, ADW_COLOR_ERROR_TEXT, 0);
    lv_obj_set_style_bg_opa(v_btn_cancel_, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_opa(v_btn_cancel_, 180, LV_STATE_PRESSED);
    lv_obj_set_style_opa(v_btn_cancel_, ADW_OPA_DIM, LV_STATE_DISABLED);

    lv_obj_t *lbl_cancel = lv_label_create(v_btn_cancel_);
    lv_label_set_text(lbl_cancel, "Cancelar");
    lv_obj_set_style_text_font(lbl_cancel, ADW_FONT_HEADING, 0);
    lv_obj_set_style_text_color(lbl_cancel, ADW_COLOR_FG, 0);
    lv_obj_center(lbl_cancel);

    lv_obj_set_hidden(v_btn_cancel_, true);

    adw::detail::connect_raw(v_btn_cancel_, LV_EVENT_CLICKED, [this](lv_event_t *)
    {
        if (on_cancel_cb_)
            on_cancel_cb_();
        signal_cancel.emit();
    });
}

void ViewCarga::on_show()
{
    set_cancel_enabled(true);
}

void ViewCarga::set_cancel_enabled(bool enabled)
{
    if (!v_btn_cancel_)
        return;

    if (enabled)
    {
        lv_obj_remove_state(v_btn_cancel_, LV_STATE_DISABLED);
        adw_set_clickable(v_btn_cancel_, true);
    }
    else
    {
        lv_obj_add_state(v_btn_cancel_, LV_STATE_DISABLED);
        adw_set_clickable(v_btn_cancel_, false);
    }
}

void ViewCarga::set_on_cancel(std::function<void()> cb)
{
    on_cancel_cb_ = std::move(cb);
}

void ViewCarga::modo(Modo m)
{
    switch (m)
    {
    case Efectivo:
        v_lbl_icon_.set_text(LV_SYMBOL_USB);
        v_lbl_main_.set_text("Espere un momento");
        v_lbl_sub_.set_text("Cargando información de pago en efectivo...");
        lv_obj_set_hidden(v_btn_cancel_, true);
        break;

    case Tarjeta:
        v_lbl_icon_.set_text(LV_SYMBOL_WIFI);
        v_lbl_main_.set_text("Terminal de Pago Activa");
        v_lbl_sub_.set_text("Por favor, siga las instrucciones en la pantalla de la terminal bancaria.");
        lv_obj_set_hidden(v_btn_cancel_, true);
        break;

    case Retirada:
        v_lbl_icon_.set_text(LV_SYMBOL_USB);
        v_lbl_main_.set_text("Retirada de Cassette");
        v_lbl_sub_.set_text("Retire los billetes almacenados en el cassete.");
        lv_obj_set_hidden(v_btn_cancel_, false);
        break;
    }
}