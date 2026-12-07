#include "controller/config/empresa.hpp"

#include <algorithm>
#include <memory>
#include <string>

Empresa::Empresa(adw::Widget &parent)
    : VEmpresa(parent)
{
    for (size_t i = 0; i < v_list_ety_datos_.size(); ++i)
    {
        v_list_ety_datos_[i].signal_changed().connect([this](const std::string &)
        {
            if (!loading_)
                actualiza_datos();
        });
    }

    init_data();
}

void Empresa::init_data()
{
    loading_ = true;
    auto db = std::make_unique<Configuracion>();
    auto db_empresa = db->get_conf_data(10, 14);

    const size_t count = std::min(db_empresa.size(), v_list_ety_datos_.size());
    for (size_t i = 0; i < count; ++i)
    {
        if (db_empresa[i])
            v_list_ety_datos_[i].set_text(db_empresa[i]->m_valor);
    }
    loading_ = false;
}

void Empresa::actualiza_datos()
{
    auto db = std::make_unique<Configuracion>();

    for (size_t i = 0; i < v_list_ety_datos_.size(); ++i)
    {
        db->update_conf(MConfiguracion::create(
            i + 10,
            std::to_string(i) + " - Datos Empresa",
            v_list_ety_datos_[i].get_text()));
    }
}