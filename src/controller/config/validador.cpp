#include "controller/config/validador.hpp"
#include "core/hub_cash.hpp"

DetallesValidador::DetallesValidador(adw::Widget &parent)
    : VDetallesValidador(parent)
{
    v_btn_test_coneccion_.signal_clicked().connect([this]()
    {
        init_validadores();
        adw::Toast::show("Reinicializando validadores...", 1800);
    });

    init_validadores();
}

void DetallesValidador::init_validadores()
{
    CashHub::instance().inicializar_hardware();
}