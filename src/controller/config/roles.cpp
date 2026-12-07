#include "controller/config/roles.hpp"

#include <memory>

Roles::Roles(adw::Widget &parent)
    : VRoles(parent)
{
    init_data();
}

void Roles::init_data()
{
    clear_users();
    clear_permisos();

    auto usuarios = std::make_unique<Usuarios>();
    auto lista = usuarios->get_usuarios();

    for (const auto &u : lista)
    {
        if (!u)
            continue;

        const int uid = u->m_id;
        add_user_item(u->m_usuario, [this, uid]() { on_user_selected(uid); });
    }
}

void Roles::on_user_selected(int user_id)
{
    clear_permisos();

    UsuariosRoles u_roles;
    auto roles = u_roles.get_usuario_roles_by_id(user_id);

    for (const auto &r : roles)
    {
        if (r && r->m_id_rol > 0)
            set_permiso(static_cast<size_t>(r->m_id_rol - 1), true);
    }
}