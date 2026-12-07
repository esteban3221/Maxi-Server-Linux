#pragma once

#include "adw_lvgl.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

class VRoles
{
public:
    explicit VRoles(adw::Widget &parent);
    virtual ~VRoles() = default;

    VRoles(const VRoles &) = delete;
    VRoles &operator=(const VRoles &) = delete;

protected:
    void clear_users();
    void add_user_item(const std::string &nombre, std::function<void()> on_select);
    void clear_permisos();
    void set_permiso(size_t index, bool active);

    adw::ScrollView users_scroll_;
    std::vector<lv_obj_t *> user_buttons_;
    std::array<lv_obj_t *, 19> v_rol_{};
};