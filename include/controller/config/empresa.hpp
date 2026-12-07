#pragma once

#include "model/configuracion.hpp"
#include "view/config/empresa.hpp"

class Empresa : public VEmpresa
{
public:
    explicit Empresa(adw::Widget &parent);
    ~Empresa() override = default;

    void init_data();

private:
    void actualiza_datos();
    bool loading_ = false;
};