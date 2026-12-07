#include "controller/venta/metodo_pago.hpp"
#include "controller/config/impresora.hpp"
#include "controller/session.hpp"
#include "model/configuracion.hpp"
#include "shared/global.hpp"
#include "shared/json.hpp"
#include "ui/view_stack.hpp"
#include "view/cortinilla_carga.hpp"
#include "view/carrousel.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>

MetodoPago::MetodoPago(adw::Widget &parent, IHttpServer &server)
    : VMetodoPago(parent)
{
    efectivo_controller_ = std::make_unique<Efectivo>(parent, server);
    if (Global::Widget::v_main_stack)
        Global::Widget::v_main_stack->add(efectivo_controller_->root(), "8");

    tarjeta_controller_ = std::make_unique<Tarjeta>();

    dial_monto_ = std::make_unique<DialMonto>(parent);
    if (Global::Widget::v_main_stack)
        Global::Widget::v_main_stack->add(dial_monto_->root(), "11", [this]() { dial_monto_->clear(); });

    dial_monto_->set_on_monto_entered([this](uint64_t monto) { on_dial_monto_entered(monto); });
    dial_monto_->set_on_cancel([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("9");
    });

    v_btn_cash_.signal_clicked().connect([this]() { btn_efectivo_on_click(); });
    v_btn_card_.signal_clicked().connect([this]() { btn_tarjeta_on_click(); });
    v_btn_deferred_.signal_clicked().connect([this]() { btn_diferido_on_click(); });
    v_btn_cancela_.signal_clicked().connect([this]() { btn_cancelar_on_click(); });

    server.route(HttpMethod::POST, "/accion/inicia_venta", [this](const HttpRequest &r) { return procesa_pago(r); });
}

void MetodoPago::on_show()
{
    set_deferred_visible(!is_mixto_);
    if (m_log_)
    {
        const int64_t restante = (total_original_ > m_log_->m_ingreso) ? (total_original_ - m_log_->m_ingreso) : 0;
        set_resumen(total_original_, restante);
    }
}

void MetodoPago::cancelacion_completa()
{
    if (m_log_)
    {
        m_log_->m_estatus = "Operación cancelada";
        log_.update_log(m_log_);
    }

    {
        std::lock_guard<std::mutex> lock(mtx_espera_);
        transaccion_terminada_ = true;
    }
    cv_finalizado_.notify_one();

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
    });
}

void MetodoPago::btn_cancelar_on_click()
{
    adw::AlertDialog::show(
        "Venta",
        "¿Desea cancelar la transacción actual?",
        "Continuar",
        "Cancelar Venta",
        adw::BtnVariant::Destructive,
        [this]() { cancelacion_completa(); });
}

HttpResponse MetodoPago::procesa_pago(const HttpRequest &req)
{
    try
    {
        Json param = Json::parse(req.body);
        if (!param.is_object())
            return HttpResponse::error(400, "Cuerpo de peticion invalido (No es JSON)");

        if (!transaccion_terminada_)
            return HttpResponse::error(406, "No se puede aceptar hasta que se termine la operacion en curso.");

        auto db = std::make_unique<Configuracion>();
        auto db_imp = db->get_conf_data(15, 15);
        const bool imprimir_ticket = (!db_imp.empty() && db_imp[0] && db_imp[0]->m_valor == "1");

        transaccion_terminada_ = is_mixto_ = false;
        is_view_ingreso_ = param.has("is_view_ingreso") && param.get_bool("is_view_ingreso");

        is_view_ingreso_
            ? Sesion::valida_autorizacion(req, Global::User::Rol::Ingresos)
            : Sesion::valida_autorizacion(req, Global::User::Rol::Venta);

        const Metodo metodo_inicial = obtener_metodo_predeterminado();

        m_log_ = MLog::create(
            0,
            Global::User::id,
            is_view_ingreso_ ? "Ingreso" : "Venta",
            param.get_string("concepto"),
            get_metodo_nombre(metodo_inicial),
            0,
            0,
            static_cast<int>(param.get_int("value")),
            "Creacion de evento",
            DateTime::now_local());

        m_log_->m_id = log_.insert_log(m_log_);
        total_original_ = m_log_->m_total;

        pagar_por_metodo(metodo_inicial);

        {
            std::unique_lock<std::mutex> lock(mtx_espera_);
            const bool finalizado_ok = cv_finalizado_.wait_for(
                lock, std::chrono::minutes(15), [this] { return transaccion_terminada_; });

            if (!finalizado_ok)
                throw std::runtime_error("Timeout: El hardware no respondio en el tiempo esperado.");
        }

        m_log_->m_total = static_cast<int>(total_original_);

        if (imprimir_ticket)
        {
            auto log_copy = m_log_;
            adw::UiDispatcher::post([log_copy]() { Global::System::imprime_ticket(log_copy); });
        }

        return HttpResponse::ok(Log::json_ticket(m_log_));
    }
    catch (const std::exception &e)
    {
        transaccion_terminada_ = true;
        return HttpResponse::error(500, e.what());
    }
}

MetodoPago::Metodo MetodoPago::obtener_metodo_predeterminado()
{
    auto config = std::make_unique<Configuracion>();
    auto data_conf = config->get_conf_data(24, 25);

    int metodo = 0;
    bool permite_diferir = false;
    if (data_conf.size() >= 2 && data_conf[0] && data_conf[1])
    {
        try { metodo = std::stoi(data_conf[0]->m_valor); } catch (...) { metodo = 0; }
        permite_diferir = (data_conf[1]->m_valor == "1");
    }

    adw::UiDispatcher::post([this, permite_diferir]()
    {
        set_deferred_visible(permite_diferir && metodo_seleccionado_ != Metodo::MIXTO);
    });

    switch (metodo)
    {
    case 0:  return Metodo::EFECTIVO;
    case 1:  return Metodo::TARJETA;
    case 2:  return Metodo::MIXTO;
    default: return Metodo::NINGUNO;
    }
}

void MetodoPago::pagar_por_metodo(Metodo metodo, size_t remanente)
{
    if (remanente > 0 && m_log_)
        m_log_->m_total = static_cast<int>(remanente);

    adw::UiDispatcher::post([]()
    {
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("12");
    });

    std::thread([this, metodo]()
    {
        switch (metodo)
        {
        case Metodo::EFECTIVO:
            adw::UiDispatcher::post([]()
            {
                if (Global::Widget::v_view_carga)
                    Global::Widget::v_view_carga->modo(ViewCarga::Modo::Efectivo);
            });
            efectivo_controller_->inicia(m_log_, is_view_ingreso_);
            if (efectivo_controller_->is_cancelacion_total())
                cancelacion_completa();
            break;

        case Metodo::TARJETA:
            adw::UiDispatcher::post([]()
            {
                if (Global::Widget::v_view_carga)
                    Global::Widget::v_view_carga->modo(ViewCarga::Modo::Tarjeta);
            });
            tarjeta_controller_->iniciar(m_log_);
            break;

        case Metodo::MIXTO:
        default:
            break;
        }

        adw::UiDispatcher::post([this]()
        {
            if (m_log_->m_ingreso >= total_original_ || efectivo_controller_->is_cancelacion_total())
            {
                {
                    std::lock_guard<std::mutex> lock(mtx_espera_);
                    transaccion_terminada_ = true;
                }
                cv_finalizado_.notify_one();
                if (Global::Widget::v_main_stack)
                    Global::Widget::v_main_stack->set_visible_child(Global::Widget::default_home);
            }
            else if (Global::Widget::v_main_stack)
            {
                Global::Widget::v_main_stack->set_visible_child("9");
            }
        });
    }).detach();
}

std::string MetodoPago::get_metodo_nombre(Metodo m)
{
    switch (m)
    {
    case Metodo::EFECTIVO: return "EFECTIVO";
    case Metodo::TARJETA:  return "TARJETA";
    case Metodo::MIXTO:    return "MIXTO";
    default:               return "NO SELECCIONADO";
    }
}

void MetodoPago::btn_efectivo_on_click()
{
    metodo_seleccionado_ = Metodo::EFECTIVO;
    const uint64_t restante = (m_log_ && total_original_ > m_log_->m_ingreso)
                                  ? static_cast<uint64_t>(total_original_ - m_log_->m_ingreso)
                                  : 0;
    if (is_mixto_)
    {
        dial_monto_->configurar(get_metodo_nombre(metodo_seleccionado_), restante);
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("11");
    }
    else
    {
        m_log_->m_metodo = get_metodo_nombre(metodo_seleccionado_);
        log_.update_log(m_log_);
        pagar_por_metodo(metodo_seleccionado_);
    }
}

void MetodoPago::btn_tarjeta_on_click()
{
    metodo_seleccionado_ = Metodo::TARJETA;
    const uint64_t restante = (m_log_ && total_original_ > m_log_->m_ingreso)
                                  ? static_cast<uint64_t>(total_original_ - m_log_->m_ingreso)
                                  : 0;
    if (is_mixto_)
    {
        dial_monto_->configurar(get_metodo_nombre(metodo_seleccionado_), restante);
        if (Global::Widget::v_main_stack)
            Global::Widget::v_main_stack->set_visible_child("11");
    }
    else
    {
        m_log_->m_metodo = get_metodo_nombre(metodo_seleccionado_);
        log_.update_log(m_log_);
        pagar_por_metodo(metodo_seleccionado_);
    }
}

void MetodoPago::btn_diferido_on_click()
{
    m_log_->m_metodo = get_metodo_nombre(Metodo::MIXTO);
    log_.update_log(m_log_);
    metodo_seleccionado_ = Metodo::MIXTO;
    is_mixto_ = true;
    btn_tarjeta_on_click();
}

void MetodoPago::on_dial_monto_entered(uint64_t monto)
{
    const uint64_t restante = (m_log_ && total_original_ > m_log_->m_ingreso)
                                  ? static_cast<uint64_t>(total_original_ - m_log_->m_ingreso)
                                  : 0;
    if (monto > restante)
    {
        Global::System::showNotify("Error", "El monto ingresado excede el total restante por pagar.", "dialog-error");
        return;
    }
    pagar_por_metodo(metodo_seleccionado_, static_cast<size_t>(monto));
}