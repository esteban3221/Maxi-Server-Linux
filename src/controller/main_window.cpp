#include "controller/main_window.hpp"

#ifndef ESP_PLATFORM
#include "platform/http_server_crow.hpp"
#else
#include "platform/http_server_esp.hpp"
#endif

namespace
{
    std::unique_ptr<IHttpServer> create_http_server()
    {
#ifndef ESP_PLATFORM
        return std::make_unique<CrowHttpServer>();
#else
        return std::make_unique<EspHttpServer>();
#endif
    }
} // namespace

MainWindow::MainWindow()
    : contador_click(0),
      http_server_(create_http_server()),
      sesion(*http_server_),
      log_data(*http_server_),
      terminales(*http_server_),
      c_configuracion(*http_server_)
{
    hide_pill();

    set_on_logo_clicked([this]()
                        { on_btn_pill_clicked(); });

    v_stack_->add(v_box_principal_, "0", [this]()
                  { on_map_view(); });

    vista_carga_ = std::make_unique<ViewCarga>(v_stack_->host());
    Global::Widget::v_view_carga = vista_carga_.get();
    v_stack_->add(vista_carga_->root(), "12", [this]()
                  { vista_carga_->on_show(); });

    vista_carrousel_ = std::make_unique<VCarrousel>(v_stack_->host());
    Global::Widget::v_carrousel = vista_carrousel_.get();
    v_stack_->add(vista_carrousel_->root(), "10", [this]()
                  { vista_carrousel_->start(); });

    vista_pago_ = std::make_unique<Pago>(v_stack_->host(), *http_server_);
    v_stack_->add(vista_pago_->root(), "3");

    vista_refill_ = std::make_unique<Refill>(v_stack_->host(), *http_server_);
    v_stack_->add(vista_refill_->root(), "4", [this]()
                  { vista_refill_->on_show(); });

    vista_nip_ = std::make_unique<Nip>(v_stack_->host());
    v_stack_->add(vista_nip_->root(), "6", [this]()
                  { vista_nip_->clear(); });

    vista_nuevo_nip_ = std::make_unique<NuevoNip>(v_stack_->host());
    v_stack_->add(vista_nuevo_nip_->root(), "7", [this]()
                  { vista_nuevo_nip_->borra_cache(); });

    vista_config_ = std::make_unique<Config>(v_stack_->host());
    v_stack_->add(vista_config_->root(), "5", [this]()
                  { vista_config_->on_show(); });

    vista_metodo_pago_ = std::make_unique<MetodoPago>(v_stack_->host(), *http_server_);
    v_stack_->add(vista_metodo_pago_->root(), "9", [this]()
                  { vista_metodo_pago_->on_show(); });

    v_stack_->set_visible_child(Global::Widget::default_home);

    http_server_->start(44333);
    scr_.init_keyboard();
}

void MainWindow::on_btn_pill_clicked()
{
    if (contador_click >= 4)
    {
        v_stack_->set_visible_child("6");
        contador_click = 0;
        hide_pill();
    }
    else
    {
        contador_click++;
        set_pill_count(contador_click);
    }
}

void MainWindow::on_map_view()
{
    auto db_conf = std::make_unique<Configuracion>();
    auto data = db_conf->get_conf_data(6, 7);

    if (data.size() >= 2)
    {
        set_main_title(data[1]->m_valor);
        set_logo_from_file(data[0]->m_valor);
    }
    else if (data.size() == 1)
    {
        set_logo_from_file(data[0]->m_valor);
    }
}

MainWindow::~MainWindow()
{
    if (http_server_)
        http_server_->stop();
}