#include "view/main_window.hpp"
#include "config/version.hpp"
#include "shared/global.hpp"

#include <filesystem>

VMainWindow::VMainWindow()
    : scr_(lv_screen_active()),
      v_stack_(std::make_unique<ViewStack>(scr_))
{
    Global::Widget::v_main_stack = v_stack_.get();
    build_home_page();
    set_version_text("v" + Maxicajero::Version::getVersion());
}

VMainWindow::~VMainWindow()
{
    if (Global::Widget::v_main_stack == v_stack_.get())
        Global::Widget::v_main_stack = nullptr;
}

void VMainWindow::build_home_page()
{
    v_box_principal_ = adw::Box(v_stack_->host(), adw::Orientation::Vertical, 18);
    v_box_principal_.set_size_request(lv_pct(100), lv_pct(100));
    v_box_principal_.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    v_box_principal_.set_padding(24);

    // Zona central interactiva (logo + título)
    adw::Box center_col(v_box_principal_, adw::Orientation::Vertical, 18);
    center_col.set_flex_grow(1);
    center_col.set_align(LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    // Botón-tarjeta del logo (equivale a v_btn_logo_nip)
    v_btn_logo_nip_ = lv_button_create(center_col.raw());
    lv_obj_remove_style_all(v_btn_logo_nip_);
    adw_set_scrollable(v_btn_logo_nip_, false);
    lv_obj_set_size(v_btn_logo_nip_, 210, 210);
    lv_obj_set_flex_flow(v_btn_logo_nip_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(v_btn_logo_nip_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_radius(v_btn_logo_nip_, 28, 0);
    lv_obj_set_style_bg_color(v_btn_logo_nip_, ADW_COLOR_VIEW_BG, 0);
    lv_obj_set_style_bg_opa(v_btn_logo_nip_, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_opa(v_btn_logo_nip_, ADW_OPA_CTRL_ACT, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(v_btn_logo_nip_, 2, 0);
    lv_obj_set_style_border_color(v_btn_logo_nip_, ADW_COLOR_FG, 0);
    lv_obj_set_style_border_opa(v_btn_logo_nip_, 26, 0);

    // Imagen del logo (oculta hasta cargar archivo válido)
    v_img_main_logo_ = lv_image_create(v_btn_logo_nip_);
    lv_obj_set_hidden(v_img_main_logo_, true);
    adw_set_clickable(v_img_main_logo_, false);

    // Respaldo vectorial cuando no hay imagen configurada
    adw::Widget btn_w(v_btn_logo_nip_);
    v_lbl_logo_fallback_ = adw::Label(btn_w, LV_SYMBOL_HOME, &lv_font_montserrat_28, ADW_COLOR_ACCENT_TEXT);
    adw_set_clickable(v_lbl_logo_fallback_.raw(), false);

    adw::detail::connect_raw(v_btn_logo_nip_, LV_EVENT_CLICKED, [this](lv_event_t *)
                             {
        if (on_logo_clicked_)
            on_logo_clicked_(); });

    // Título principal de la empresa (conf id 7)
    v_lbl_main_ = adw::Label(center_col, "MaxiCajero", ADW_FONT_TITLE_1, ADW_COLOR_FG);
    lv_obj_set_style_text_align(v_lbl_main_.raw(), LV_TEXT_ALIGN_CENTER, 0);

    // Píldora de contador de clics para entrar a NIP (oculta inicialmente)
    v_pill_box_ = lv_obj_create(center_col.raw());
    lv_obj_remove_style_all(v_pill_box_);
    adw_set_scrollable(v_pill_box_, false);
    lv_obj_set_size(v_pill_box_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(v_pill_box_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(v_pill_box_, ADW_COLOR_ACCENT_BG, 0);
    lv_obj_set_style_bg_opa(v_pill_box_, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(v_pill_box_, 16, 0);
    lv_obj_set_style_pad_ver(v_pill_box_, 5, 0);
    lv_obj_set_hidden(v_pill_box_, true);

    adw::Widget pill_w(v_pill_box_);
    v_lbl_pill_ = adw::Label(pill_w, "0", ADW_FONT_MONO, ADW_COLOR_FG);

    // Pie con versión
    v_lbl_version_ = adw::Label(v_box_principal_, "", ADW_FONT_CAPTION, ADW_COLOR_FG);
    v_lbl_version_.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
}

void VMainWindow::set_main_title(const std::string &titulo)
{
    v_lbl_main_.set_text(titulo.empty() ? "MaxiCajero" : titulo);
}

void VMainWindow::set_version_text(const std::string &version)
{
    v_lbl_version_.set_text(version);
}

void VMainWindow::set_logo_from_file(const std::string &ruta)
{
#if defined(LV_USE_FS_POSIX) && LV_USE_FS_POSIX && (LV_USE_LODEPNG || LV_USE_LIBPNG)
    std::error_code ec;
    if (!ruta.empty() && std::filesystem::exists(ruta, ec))
    {
        std::string lv_path = std::string(1, LV_FS_POSIX_LETTER) + ":" + ruta;
        lv_image_set_src(v_img_main_logo_, lv_path.c_str());
        lv_obj_set_hidden(v_img_main_logo_, true);
        lv_obj_set_hidden(v_lbl_logo_fallback_.raw(), false);
        return;
    }
#else
    (void)ruta;
#endif
    lv_obj_set_hidden(v_img_main_logo_, true);
    lv_obj_set_hidden(v_lbl_logo_fallback_.raw(), false);
}

void VMainWindow::set_pill_count(int count)
{
    v_lbl_pill_.set_text(std::to_string(count));
    lv_obj_set_hidden(v_pill_box_, false);
}

void VMainWindow::hide_pill()
{
    lv_obj_set_hidden(v_pill_box_, true);
}

void VMainWindow::set_on_logo_clicked(std::function<void()> cb)
{
    on_logo_clicked_ = std::move(cb);
}