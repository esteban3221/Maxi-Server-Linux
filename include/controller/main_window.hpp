#pragma once

#include <memory>

#include "controller/config.hpp"
#include "controller/config/terminal.hpp"
#include "controller/log.hpp"
#include "controller/nip.hpp"
#include "controller/nuevo_nip.hpp"
#include "controller/session.hpp"
#include "controller/pago.hpp"
#include "controller/refill.hpp"
#include "controller/venta/metodo_pago.hpp"
#include "controller/configuracion.hpp"

#include "core/interfaces/http_server.hpp"
#include "view/carrousel.hpp"
#include "view/cortinilla_carga.hpp"
#include "view/main_window.hpp"

class MainWindow : public VMainWindow
{
public:
    MainWindow();
    ~MainWindow() override;

private:
    void on_btn_pill_clicked();
    void on_map_view();

    int contador_click;

    std::unique_ptr<IHttpServer> http_server_;
    Sesion sesion;
    LogData log_data;
    Terminal terminales;

    std::unique_ptr<ViewCarga> vista_carga_;
    std::unique_ptr<VCarrousel> vista_carrousel_;
    std::unique_ptr<Nip> vista_nip_;
    std::unique_ptr<NuevoNip> vista_nuevo_nip_;
    std::unique_ptr<Config> vista_config_;
    std::unique_ptr<Pago> vista_pago_;
    std::unique_ptr<Refill> vista_refill_;
    std::unique_ptr<MetodoPago> vista_metodo_pago_;
    CConfiguracion c_configuracion;;
};