#include "view/config/roles.hpp"

#include <utility>

namespace
{
constexpr std::array<const char *, 19> kPermisos = {
    "Venta",
    "Pago",
    "Carga",
    "Retirada",
    "Cambio Manual",
    "Cambio Automático",
    "Ingresos",
    "Enviar a casette",
    "Retirada Casette",
    "Consulta de Efectivo",
    "Mov. Pendientes",
    "Consulta Movimiento",
    "Cierre con Faltantes",
    "Estadísticas",
    "Fianza",
    "Mostrar Reportes",
    "Configuración",
    "Salir a Windows",
    "Apagar el equipo",
};
} // namespace

VRoles::VRoles(adw::Widget &parent)
{
    adw::Box row(parent, adw::Orientation::Horizontal, 12);
    row.set_size_request(lv_pct(100), lv_pct(100));
    row.set_padding(16);

    // Columna izquierda: Usuarios
    adw::Box left_col(row, adw::Orientation::Vertical, 8);
    left_col.set_size_request(210, lv_pct(100));

    adw::Label lbl_users(left_col, "Usuarios", ADW_FONT_HEADING, ADW_COLOR_FG);
    users_scroll_ = adw::ScrollView(left_col, 6);
    users_scroll_.set_flex_grow(1);
    lv_obj_set_style_bg_color(users_scroll_.raw(), ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(users_scroll_.raw(), LV_OPA_COVER, 0);
    lv_obj_set_style_radius(users_scroll_.raw(), 12, 0);
    lv_obj_set_style_pad_row(users_scroll_.raw(), 4, 0);

    // Columna derecha: 19 Permisos
    adw::Box right_col(row, adw::Orientation::Vertical, 8);
    right_col.set_flex_grow(1);
    right_col.set_height(lv_pct(100));

    adw::Label lbl_perms(right_col, "Permisos asignados", ADW_FONT_HEADING, ADW_COLOR_FG);
    adw::ScrollView perms_scroll(right_col, 12);
    perms_scroll.set_flex_grow(1);
    lv_obj_set_style_bg_color(perms_scroll.raw(), ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(perms_scroll.raw(), LV_OPA_COVER, 0);
    lv_obj_set_style_radius(perms_scroll.raw(), 12, 0);
    lv_obj_set_style_pad_row(perms_scroll.raw(), 8, 0);

    for (size_t i = 0; i < kPermisos.size(); ++i)
    {
        lv_obj_t *cb = lv_checkbox_create(perms_scroll.raw());
        lv_checkbox_set_text(cb, kPermisos[i]);
        lv_obj_set_style_text_font(cb, ADW_FONT_BODY, 0);
        lv_obj_set_style_text_color(cb, ADW_COLOR_FG, 0);
        lv_obj_add_state(cb, LV_STATE_DISABLED);
        v_rol_[i] = cb;
    }
}

void VRoles::clear_users()
{
    lv_obj_clean(users_scroll_.raw());
    user_buttons_.clear();
}

void VRoles::add_user_item(const std::string &nombre, std::function<void()> on_select)
{
    lv_obj_t *btn = lv_button_create(users_scroll_.raw());
    lv_obj_remove_style_all(btn);
    lv_obj_set_size(btn, lv_pct(100), 40);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(btn, 12, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_bg_color(btn, ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(btn, 28, LV_STATE_PRESSED);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, nombre.c_str());
    lv_obj_set_style_text_font(lbl, ADW_FONT_BODY, 0);
    lv_obj_set_style_text_color(lbl, ADW_COLOR_FG, 0);
    adw_set_clickable(lbl, false);

    adw::detail::connect_raw(btn, LV_EVENT_CLICKED, [this, btn, cb = std::move(on_select)](lv_event_t *)
    {
        for (lv_obj_t *b : user_buttons_)
            lv_obj_set_style_bg_opa(b, (b == btn) ? 32 : LV_OPA_TRANSP, 0);

        if (cb)
            cb();
    });

    user_buttons_.push_back(btn);
}

void VRoles::clear_permisos()
{
    for (lv_obj_t *cb : v_rol_)
    {
        if (cb)
            lv_obj_remove_state(cb, LV_STATE_CHECKED);
    }
}

void VRoles::set_permiso(size_t index, bool active)
{
    if (index >= v_rol_.size() || !v_rol_[index])
        return;

    if (active)
        lv_obj_add_state(v_rol_[index], LV_STATE_CHECKED);
    else
        lv_obj_remove_state(v_rol_[index], LV_STATE_CHECKED);
}