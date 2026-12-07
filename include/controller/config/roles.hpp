#pragma once

#include "model/usuarios.hpp"
#include "model/usuarios_roles.hpp"
#include "view/config/roles.hpp"

class Roles : public VRoles
{
public:
    explicit Roles(adw::Widget &parent);
    ~Roles() override = default;

    void init_data();

private:
    void on_user_selected(int user_id);
};