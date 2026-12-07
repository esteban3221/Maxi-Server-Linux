#pragma once

#include "controller/venta/dialmonto.hpp"
#include "controller/venta/efectivo.hpp"
#include "controller/venta/tarjeta.hpp"
#include "core/interfaces/http_server.hpp"
#include "model/log.hpp"
#include "view/metodo_pago.hpp"

#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

class MetodoPago final : public VMetodoPago
{
public:
    enum class Metodo
    {
        EFECTIVO = 0,
        TARJETA  = 1,
        MIXTO    = 2,
        NINGUNO  = 3
    };

    MetodoPago(adw::Widget &parent, IHttpServer &server);
    ~MetodoPago() override = default;

    void on_show();

private:
    HttpResponse procesa_pago(const HttpRequest &req);
    Metodo obtener_metodo_predeterminado();
    void pagar_por_metodo(Metodo metodo, size_t remanente = 0);
    void cancelacion_completa();
    static std::string get_metodo_nombre(Metodo m);

    void btn_efectivo_on_click();
    void btn_tarjeta_on_click();
    void btn_diferido_on_click();
    void btn_cancelar_on_click();
    void on_dial_monto_entered(uint64_t monto);

    std::unique_ptr<Efectivo> efectivo_controller_;
    std::unique_ptr<Tarjeta> tarjeta_controller_;
    std::unique_ptr<DialMonto> dial_monto_;

    Log log_;
    std::shared_ptr<MLog> m_log_;
    int64_t total_original_ = 0;

    Metodo metodo_seleccionado_ = Metodo::NINGUNO;
    bool is_mixto_ = false;
    bool is_view_ingreso_ = false;
    bool transaccion_terminada_ = true;

    std::condition_variable cv_finalizado_;
    std::mutex mtx_espera_;
};