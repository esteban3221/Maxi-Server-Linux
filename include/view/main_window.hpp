#pragma once

#include "adw_lvgl.h"
#include "ui/view_stack.hpp"

#include <functional>
#include <memory>
#include <string>

class VMainWindow
{
public:
    VMainWindow();
    virtual ~VMainWindow();

    VMainWindow(const VMainWindow &) = delete;
    VMainWindow &operator=(const VMainWindow &) = delete;

    ViewStack &stack() noexcept { return *v_stack_; }

protected:
    void set_main_title(const std::string &titulo);
    void set_version_text(const std::string &version);
    void set_logo_from_file(const std::string &ruta);
    void set_pill_count(int count);
    void hide_pill();
    void set_on_logo_clicked(std::function<void()> cb);

    adw::Screen scr_;
    std::unique_ptr<ViewStack> v_stack_;

    adw::Box v_box_principal_;
    lv_obj_t *v_btn_logo_nip_ = nullptr;
    lv_obj_t *v_img_main_logo_ = nullptr;
    adw::Label v_lbl_logo_fallback_;
    adw::Label v_lbl_main_;
    lv_obj_t *v_pill_box_ = nullptr;
    adw::Label v_lbl_pill_;
    adw::Label v_lbl_version_;

private:
    void build_home_page();
    std::function<void()> on_logo_clicked_;
};