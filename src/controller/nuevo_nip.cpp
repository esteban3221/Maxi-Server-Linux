#include "controller/nuevo_nip.hpp"
#include "ui/view_stack.hpp"

#include <memory>

NuevoNip::NuevoNip(adw::Widget &parent)
    : VBaseNip(parent)
{
    borra_cache();
}

void NuevoNip::on_btn_nip_enter()
{
    const std::string ingresado = get_pin();

    if (!nip_.empty() && nip_ == ingresado)
    {
        auto db = std::make_unique<Configuracion>();
        db->update_conf(MConfiguracion::create(100, "Nip Actualizado", nip_));
        Global::System::showNotify("Configuración", "Pin actualizado exitosamente.", "dialog-information");
        borra_cache();
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("5");
    }
    else if (nip_.empty() && ingresado.size() == 6)
    {
        nip_ = ingresado;
        clear();
        set_placeholder("Confirme Pin");
    }
    else if (!nip_.empty())
    {
        clear();
        mostrar_error("Los PIN no coinciden");
    }
    else
    {
        clear();
        mostrar_error("El PIN debe tener 6 dígitos");
        Global::System::showNotify("Configuración", "Pin debe de tener 6 caracteres.", "dialog-error");
    }
}

void NuevoNip::on_btn_nip_back()
{
    borra_cache();
    if (Global::Widget::v_main_stack)
        Global::Widget::v_main_stack->set_visible_child("5");
}

void NuevoNip::borra_cache()
{
    nip_.clear();
    clear();
    set_placeholder("Digite el nuevo Pin");
}