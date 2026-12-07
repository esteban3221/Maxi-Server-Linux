#include "controller/nip.hpp"
#include "ui/view_stack.hpp"
#include "view/carrousel.hpp"

#include <memory>

Nip::Nip(adw::Widget &parent)
    : VBaseNip(parent)
{
}

void Nip::on_btn_nip_enter()
{
    auto db_conf = std::make_unique<Configuracion>();
    auto data = db_conf->get_conf_data(100, 100);

    if (!data.empty() && data[0] && data[0]->m_valor == get_pin())
    {
        clear();
        if (Global::Widget::v_main_stack)
        {
            if (!Global::Widget::v_main_stack->set_visible_child("5"))
            {
                adw::Toast::show("NIP correcto (vista Config \"5\" pendiente)", 2200);
            }
        }
    }
    else
    {
        clear();
        mostrar_error("NIP incorrecto");
    }
}

void Nip::on_btn_nip_back()
{
    clear();
    if (Global::Widget::v_main_stack)
    {
        const auto &destino = Global::Widget::default_home.empty()
                                  ? std::string("0")
                                  : Global::Widget::default_home;
        Global::Widget::v_main_stack->set_visible_child(destino);
    }
}