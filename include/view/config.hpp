#pragma once

#include "adw_lvgl.h"

#include <functional>
#include <string>
#include <vector>

class VConfig
{
public:
    explicit VConfig(adw::Widget &parent);
    virtual ~VConfig() = default;

    VConfig(const VConfig &) = delete;
    VConfig &operator=(const VConfig &) = delete;
    VConfig(VConfig &&) = delete;
    VConfig &operator=(VConfig &&) = delete;

    adw::Box &root() noexcept { return root_; }
    const adw::Box &root() const noexcept { return root_; }

    adw::Box add_page(const std::string &id, adw::Str icon, adw::Str title, int32_t pad = 0);
    void set_visible_child(const std::string &id);
    void set_item_status(const std::string &id, lv_color_t color, bool visible = true);
    void set_sidebar_visible(bool visible);
    void set_version_text(adw::Str version);

    adw::HeaderBar &header_bar() noexcept { return content_header_; }

    void set_on_back_clicked(std::function<void()> cb);
    void set_on_page_changed(std::function<void(const std::string &)> cb);

protected:
    adw::Box root_;
    adw::Box sidebar_;
    adw::ScrollView nav_scroll_;
    adw::Label lbl_version_;

    adw::Box content_col_;
    adw::HeaderBar content_header_;
    adw::IconButton btn_toggle_sidebar_;
    adw::Stack v_stack_;

private:
    struct SidebarItem
    {
        std::string id;
        std::string title;
        lv_obj_t *btn = nullptr;
        lv_obj_t *accent_bar = nullptr;
        lv_obj_t *ico = nullptr;
        lv_obj_t *lbl = nullptr;
        lv_obj_t *status_dot = nullptr;
    };

    void build_sidebar();
    void build_content_pane();

    std::vector<SidebarItem> items_;
    std::string active_id_;
    bool sidebar_visible_ = true;

    std::function<void()> on_back_;
    std::function<void(const std::string &)> on_page_changed_;
};