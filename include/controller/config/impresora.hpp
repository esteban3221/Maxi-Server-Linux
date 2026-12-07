#pragma once

#include "model/configuracion.hpp"
#include "model/log.hpp"
#include "view/config/impresora.hpp"

#include <array>
#include <memory>
#include <string>

class Impresora : public VImpresora
{
public:
    explicit Impresora(adw::Widget &parent);
    ~Impresora() override = default;

    void init_data();

private:
    void guarda_config();
    void actualiza_preview();
    void activa_test();
    std::string genera_ticket_prueba() const;

    bool loading_ = false;
};

namespace Global
{
    namespace Widget::Impresora
    {
        extern std::array<bool, 6> state_visualizacion;
    } // namespace Widget::Impresora

    namespace System
    {
        void imprime_ticket(const std::shared_ptr<MLog> &log);
    } // namespace System
} // namespace Global