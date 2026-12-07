#include "controller/config/impresora.hpp"
#include "shared/global.hpp"

#include <cstdio>
#include <iomanip>
#include <sstream>

namespace Global
{
    namespace Widget::Impresora
    {
        std::array<bool, 6> state_visualizacion = {true, true, true, true, true, true};
    } // namespace Widget::Impresora

    namespace System
    {
        namespace
        {
        std::string formatea_ticket(const std::shared_ptr<MLog> &log)
        {
            std::ostringstream t;
            auto db = std::make_unique<Configuracion>();
            auto emp = db->get_conf_data(10, 14);
            const auto get_emp = [&](size_t idx) -> std::string
            {
                return (idx < emp.size() && emp[idx]) ? emp[idx]->m_valor : "";
            };

            const auto &vis = Global::Widget::Impresora::state_visualizacion;

            t << log->m_tipo << "\n"
              << "Descripcion: " << log->m_descripcion << "\n";

            if (vis[1]) // Fecha
                t << DateTime::now_local().format("%Y-%m-%d %H:%M:%S") << "\n";

            t << "================================\n";
            if (!get_emp(0).empty()) t << get_emp(0) << "\n";
            if (vis[2] && !get_emp(1).empty()) t << get_emp(1) << "\n";
            if (vis[3] && !get_emp(2).empty()) t << "RFC: " << get_emp(2) << "\n";
            t << "--------------------------------\n";
            t << "Folio: " << log->m_id << "\n";
            if (vis[4]) t << "Atendio: " << Global::User::Current << "\n";
            t << "--------------------------------\n";
            t << std::left << std::setw(16) << "Total:" << "$" << log->m_total << "\n";
            t << std::left << std::setw(16) << "Tipo de pago:" << log->m_metodo << "\n";
            t << std::left << std::setw(16) << "Ingreso:" << "$" << log->m_ingreso << "\n";
            t << std::left << std::setw(16) << "Cambio:" << "$" << log->m_cambio << "\n";
            t << "--------------------------------\n";
            t << "Estado: " << log->m_estatus << "\n";
            t << "================================\n";
            if (vis[5] && !get_emp(3).empty()) t << get_emp(3) << "\n";
            if (vis[0] && !get_emp(4).empty()) t << "\n" << get_emp(4) << "\n";
            t << "\n\n";

            return t.str();
        }
        } // namespace

        void imprime_ticket(const std::shared_ptr<MLog> &log)
        {
            if (!log)
                return;

            const std::string contenido = formatea_ticket(log);

#ifndef ESP_PLATFORM
            FILE *pipe = popen("lp -o media=Custom.80x297mm 2>/dev/null", "w");
            if (!pipe)
            {
                Global::System::showNotify("Error al imprimir", "No se pudo abrir la cola de impresión (lp).", "dialog-error");
                return;
            }
            std::fwrite(contenido.data(), 1, contenido.size(), pipe);
            int rc = pclose(pipe);
            if (rc == 0)
                Global::System::showNotify("Impresión", "Ticket impreso correctamente.", "dialog-information");
            else
                Global::System::showNotify("Error al imprimir", "Error al enviar el ticket a la impresora.", "dialog-error");
#else
            CROW_LOG_INFO << "[TICKET]\n" << contenido;
#endif
        }
    } // namespace System
} // namespace Global

Impresora::Impresora(adw::Widget &parent)
    : VImpresora(parent)
{
    v_switch_impresion_.signal_toggled().connect([this](bool)
    {
        if (!loading_)
            guarda_config();
    });

    for (auto &chk : v_check_config_)
    {
        chk.signal_toggled().connect([this](bool)
        {
            if (!loading_)
                guarda_config();
        });
    }

    v_row_test_.signal_clicked().connect([this]() { activa_test(); });

    init_data();
}

void Impresora::init_data()
{
    loading_ = true;
    auto db = std::make_unique<Configuracion>();
    auto db_imp = db->get_conf_data(15, 21);

    if (!db_imp.empty() && db_imp[0])
    {
        Global::Widget::Impresora::impresion_activa = Global::System::stob(db_imp[0]->m_valor);
        v_switch_impresion_.set_active(Global::Widget::Impresora::impresion_activa);
    }

    for (size_t i = 1; i < db_imp.size() && i <= 6; ++i)
    {
        const bool val = db_imp[i] ? Global::System::stob(db_imp[i]->m_valor) : true;
        Global::Widget::Impresora::state_visualizacion[i - 1] = val;
        v_check_config_[i - 1].set_active(val);
    }

    loading_ = false;
    actualiza_preview();
}

void Impresora::guarda_config()
{
    auto db = std::make_unique<Configuracion>();
    Global::Widget::Impresora::impresion_activa = v_switch_impresion_.get_active();
    db->update_conf(MConfiguracion::create(
        15, "Activa Impresion", Global::Widget::Impresora::impresion_activa ? "1" : "0"));

    for (size_t i = 0; i < v_check_config_.size(); ++i)
    {
        const bool val = v_check_config_[i].get_active();
        Global::Widget::Impresora::state_visualizacion[i] = val;
        db->update_conf(MConfiguracion::create(
            static_cast<int>(16 + i), "Visualiza Impresion", val ? "1" : "0"));
    }

    actualiza_preview();
}

void Impresora::activa_test()
{
    auto log_test = MLog::create(
        1110, 1, "Test Impresion",
        "Ticket de prueba", "EFECTIVO",
        10000, 10000, 0, "Exito", DateTime::now_local());
    Global::System::imprime_ticket(log_test);
}

std::string Impresora::genera_ticket_prueba() const
{
    auto log_test = MLog::create(
        10000, 1, "Test Impresion",
        "Impresora POS", "Efectivo",
        10000, 10000, 0, "Completado", DateTime::now_local());

    std::ostringstream t;
    auto db = std::make_unique<Configuracion>();
    auto emp = db->get_conf_data(10, 14);
    const auto get_emp = [&](size_t idx) -> std::string
    {
        return (idx < emp.size() && emp[idx]) ? emp[idx]->m_valor : "";
    };
    const auto &vis = Global::Widget::Impresora::state_visualizacion;

    t << "Test Impresion\n"
      << "Descripcion: Impresora POS\n";
    if (vis[1]) t << DateTime::now_local().format("%Y-%m-%d %H:%M:%S") << "\n";
    t << "============================\n";
    if (!get_emp(0).empty()) t << get_emp(0) << "\n";
    if (vis[2] && !get_emp(1).empty()) t << get_emp(1) << "\n";
    if (vis[3] && !get_emp(2).empty()) t << "RFC: " << get_emp(2) << "\n";
    t << "----------------------------\n"
      << "Folio: 10000\n";
    if (vis[4]) t << "Atendio: " << Global::User::Current << "\n";
    t << "----------------------------\n"
      << "Total:        $10000\n"
      << "Tipo de pago: Efectivo\n"
      << "Ingreso:      $10000\n"
      << "Cambio:       $0\n"
      << "----------------------------\n"
      << "Estado: Completado\n"
      << "============================\n";
    if (vis[5] && !get_emp(3).empty()) t << get_emp(3) << "\n";
    if (vis[0] && !get_emp(4).empty()) t << "\n" << get_emp(4) << "\n";

    return t.str();
}

void Impresora::actualiza_preview()
{
    set_ticket_preview(genera_ticket_prueba());
}