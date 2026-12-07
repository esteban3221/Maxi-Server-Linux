#include "view/config.hpp"
#include "config/version.hpp"

#include <utility>

VConfig::VConfig(adw::Widget &parent)
    : root_(parent, adw::Orientation::Horizontal, 0)
{
    root_.set_size_request(lv_pct(100), lv_pct(100));
    root_.set_flex_grow(1);

    build_sidebar();
    build_content_pane();
    set_version_text("MaxiServer v" + Maxicajero::Version::getVersion());
}

adw::Box VConfig::add_page(const std::string &id, adw::Str icon, adw::Str title, int32_t pad)
{
    adw::Box page = v_stack_.add_page(id, pad);

    SidebarItem item;
    item.id = id;
    item.title = title.ptr ? title.ptr : "";

    lv_obj_t *btn = lv_button_create(nav_scroll_.raw());
    lv_obj_remove_style_all(btn);
    lv_obj_set_size(btn, lv_pct(100), 44);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(btn, 10, 0);
    lv_obj_set_style_pad_column(btn, 10, 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_bg_color(btn, ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(btn, 22, LV_STATE_PRESSED);
    item.btn = btn;

    // Barra vertical de acento (visible solo en el ítem activo)
    lv_obj_t *bar = lv_obj_create(btn);
    lv_obj_remove_style_all(bar);
    adw_set_clickable(bar, false);
    lv_obj_set_size(bar, 3, 20);
    lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(bar, ADW_COLOR_ACCENT_TEXT, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_TRANSP, 0);
    item.accent_bar = bar;

    // Ícono de ancho fijo
    lv_obj_t *ico = lv_label_create(btn);
    lv_label_set_text(ico, icon);
    lv_obj_set_width(ico, 20);
    lv_obj_set_style_text_align(ico, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ico, ADW_FONT_ICONS, 0);
    lv_obj_set_style_text_color(ico, ADW_COLOR_FG, 0);
    lv_obj_set_style_text_opa(ico, ADW_OPA_DIM, 0);
    adw_set_clickable(ico, false);
    item.ico = ico;

    // Título de la sección
    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, title);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_flex_grow(lbl, 1);
    lv_obj_set_style_text_font(lbl, ADW_FONT_BODY, 0);
    lv_obj_set_style_text_color(lbl, ADW_COLOR_FG, 0);
    lv_obj_set_style_text_opa(lbl, 210, 0);
    adw_set_clickable(lbl, false);
    item.lbl = lbl;

    // Punto opcional de estado
    lv_obj_t *dot = lv_obj_create(btn);
    lv_obj_remove_style_all(dot);
    adw_set_clickable(dot, false);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, ADW_COLOR_SUCCESS_TEXT, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_hidden(dot, true);
    item.status_dot = dot;

    std::string target_id = item.id;
    adw::detail::connect_raw(btn, LV_EVENT_CLICKED, [this, target_id](lv_event_t *)
    {
        set_visible_child(target_id);
    });

    items_.push_back(std::move(item));

    if (items_.size() == 1)
    {
        set_visible_child(items_.front().id);
    }
    return page;
}

void VConfig::set_visible_child(const std::string &id)
{
    v_stack_.set_visible_child(id);
    active_id_ = id;

    for (auto &it : items_)
    {
        const bool active = (it.id == id);
        lv_obj_set_style_bg_opa(it.btn, active ? 28 : LV_OPA_TRANSP, 0);
        lv_obj_set_style_bg_opa(it.accent_bar, active ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(it.ico, active ? ADW_COLOR_ACCENT_TEXT : ADW_COLOR_FG, 0);
        lv_obj_set_style_text_opa(it.ico, active ? LV_OPA_COVER : ADW_OPA_DIM, 0);
        lv_obj_set_style_text_font(it.lbl, active ? ADW_FONT_HEADING : ADW_FONT_BODY, 0);
        lv_obj_set_style_text_opa(it.lbl, active ? LV_OPA_COVER : 210, 0);

        if (active)
        {
            content_header_.set_title(it.title);
        }
    }

    if (on_page_changed_)
    {
        on_page_changed_(id);
    }
}

void VConfig::set_item_status(const std::string &id, lv_color_t color, bool visible)
{
    for (auto &it : items_)
    {
        if (it.id == id && it.status_dot)
        {
            lv_obj_set_style_bg_color(it.status_dot, color, 0);
            lv_obj_set_hidden(it.status_dot, !visible);
            break;
        }
    }
}

void VConfig::set_sidebar_visible(bool visible)
{
    sidebar_visible_ = visible;
    lv_obj_set_hidden(sidebar_.raw(), !sidebar_visible_);
}

void VConfig::set_version_text(adw::Str version)
{
    lbl_version_.set_text(version);
}

void VConfig::set_on_back_clicked(std::function<void()> cb)
{
    on_back_ = std::move(cb);
}

void VConfig::set_on_page_changed(std::function<void(const std::string &)> cb)
{
    on_page_changed_ = std::move(cb);
}

void VConfig::build_sidebar()
{
    sidebar_ = adw::Box(root_, adw::Orientation::Vertical, 0);
    sidebar_.set_size_request(224, lv_pct(100));
    lv_obj_set_style_bg_color(sidebar_.raw(), ADW_COLOR_HEADERBAR_BG, 0);
    lv_obj_set_style_bg_opa(sidebar_.raw(), LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(sidebar_.raw(), 1, 0);
    lv_obj_set_style_border_side(sidebar_.raw(), LV_BORDER_SIDE_RIGHT, 0);
    lv_obj_set_style_border_color(sidebar_.raw(), ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(sidebar_.raw(), ADW_OPA_SHADE, 0);

    // Cabecera superior de la barra lateral (52 px para empatar con HeaderBar)
    lv_obj_t *top = lv_obj_create(sidebar_.raw());
    lv_obj_remove_style_all(top);
    adw_set_scrollable(top, false);
    lv_obj_set_size(top, lv_pct(100), 52);
    lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(top, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(top, 8, 0);
    lv_obj_set_style_border_width(top, 1, 0);
    lv_obj_set_style_border_side(top, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(top, ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(top, ADW_OPA_SHADE, 0);

    lv_obj_t *btn_back = lv_button_create(top);
    lv_obj_remove_style_all(btn_back);
    lv_obj_set_size(btn_back, lv_pct(100), 38);
    lv_obj_set_flex_flow(btn_back, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_back, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(btn_back, 10, 0);
    lv_obj_set_style_pad_column(btn_back, 10, 0);
    lv_obj_set_style_radius(btn_back, 9, 0);
    lv_obj_set_style_bg_color(btn_back, ADW_COLOR_FG, 0);
    lv_obj_set_style_bg_opa(btn_back, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(btn_back, ADW_OPA_CTRL_ACT, LV_STATE_PRESSED);

    adw::Widget back_w(btn_back);
    adw::Label ico_back(back_w, LV_SYMBOL_LEFT, ADW_FONT_ICONS, ADW_COLOR_FG);
    adw::Label lbl_back(back_w, "Regresar", ADW_FONT_HEADING, ADW_COLOR_FG);
    adw_set_clickable(ico_back.raw(), false);
    adw_set_clickable(lbl_back.raw(), false);

    adw::detail::connect_raw(btn_back, LV_EVENT_CLICKED, [this](lv_event_t *)
    {
        if (on_back_)
            on_back_();
    });

    nav_scroll_ = adw::ScrollView(sidebar_, 8);
    nav_scroll_.set_flex_grow(1);
    lv_obj_set_style_pad_row(nav_scroll_.raw(), 4, 0);

    lv_obj_t *foot = lv_obj_create(sidebar_.raw());
    lv_obj_remove_style_all(foot);
    adw_set_scrollable(foot, false);
    lv_obj_set_size(foot, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(foot, 14, 0);
    lv_obj_set_style_pad_ver(foot, 8, 0);
    lv_obj_set_style_border_width(foot, 1, 0);
    lv_obj_set_style_border_side(foot, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_color(foot, ADW_COLOR_SHADE, 0);
    lv_obj_set_style_border_opa(foot, 48, 0);

    adw::Widget foot_w(foot);
    lbl_version_ = adw::Label(foot_w, "Configuración · MaxiServer", ADW_FONT_CAPTION, ADW_COLOR_FG);
    lbl_version_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
}

void VConfig::build_content_pane()
{
    content_col_ = adw::Box(root_, adw::Orientation::Vertical, 0);
    content_col_.set_flex_grow(1);
    content_col_.set_height(lv_pct(100));

    content_header_ = adw::HeaderBar(content_col_, "General", false);

    btn_toggle_sidebar_ = adw::IconButton(content_header_, LV_SYMBOL_BARS, adw::BtnVariant::Flat);
    content_header_.pack_start(btn_toggle_sidebar_);
    btn_toggle_sidebar_.signal_clicked().connect([this]()
    {
        set_sidebar_visible(!sidebar_visible_);
    });

    v_stack_ = adw::Stack(content_col_);
    v_stack_.set_flex_grow(1);
}