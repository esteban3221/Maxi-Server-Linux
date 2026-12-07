#pragma once

#include "adw_lvgl.h"
#include "shared/global.hpp"

#include <functional>
#include <string>
#include <unordered_map>
#include <utility>

class ViewStack
{
public:
    explicit ViewStack(adw::Widget &parent)
    {
        container_ = lv_obj_create(parent.raw());
        lv_obj_remove_style_all(container_);
        adw_set_scrollable(container_, false);
        lv_obj_set_size(container_, lv_pct(100), lv_pct(100));
        lv_obj_set_flex_grow(container_, 1);
        lv_obj_set_style_bg_opa(container_, LV_OPA_TRANSP, 0);
        wrapper_ = adw::Widget(container_);
    }

    ~ViewStack() = default;

    ViewStack(const ViewStack &) = delete;
    ViewStack &operator=(const ViewStack &) = delete;

    adw::Widget &host() noexcept { return wrapper_; }
    lv_obj_t *raw() const noexcept { return container_; }

    void add(lv_obj_t *page, const std::string &name, std::function<void()> on_show = nullptr)
    {
        if (!page)
            return;

        lv_obj_set_size(page, lv_pct(100), lv_pct(100));
        lv_obj_set_hidden(page, true);
        pages_[name] = PageEntry{page, std::move(on_show)};
    }

    void add(adw::Widget &page, const std::string &name, std::function<void()> on_show = nullptr)
    {
        add(page.raw(), name, std::move(on_show));
    }

    bool set_visible_child(const std::string &name)
    {
        auto it = pages_.find(name);
        if (it == pages_.end())
            return false;

        for (auto &[key, entry] : pages_)
            lv_obj_set_hidden(entry.obj, key != name);

        current_name_ = name;
        Global::Widget::vista_actual = name;

        if (it->second.on_show)
            it->second.on_show();

        return true;
    }

    void set_visible_child_async(std::string name)
    {
        Global::Async::post_to_gui([this, target = std::move(name)]()
        {
            set_visible_child(target);
        });
    }

    const std::string &get_visible_child_name() const noexcept
    {
        return current_name_;
    }

private:
    struct PageEntry
    {
        lv_obj_t *obj = nullptr;
        std::function<void()> on_show;
    };

    lv_obj_t *container_ = nullptr;
    adw::Widget wrapper_{nullptr};
    std::unordered_map<std::string, PageEntry> pages_;
    std::string current_name_;
};