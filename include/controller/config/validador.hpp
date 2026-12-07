#pragma once

#include "view/config/validador.hpp"

class DetallesValidador : public VDetallesValidador
{
public:
    explicit DetallesValidador(adw::Widget &parent);
    ~DetallesValidador() override = default;

    void init_validadores();
};