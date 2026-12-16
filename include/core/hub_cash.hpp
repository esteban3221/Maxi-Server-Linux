#pragma once

#include <atomic>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/context/validador.hpp"
#include "model/detalle_movimiento.hpp"
#include "model/level_cash.hpp"
#include "shared/global.hpp"
#include "shared/signal.hpp"

namespace fs = std::filesystem;

struct DeviceSnapshot
{
    ffi::DeviceType type;
    std::vector<ffi::DenomLevel> levels;
};

class CashHub
{
private:
    std::vector<std::unique_ptr<ValidadorUnit>> unidades;
    std::vector<std::shared_ptr<MLevelCash>> m_list_billetes;
    DetalleMovimiento detalle;

    Signal<const ffi::CashEvent &> signal_credito;
    Signal<const std::string &, const std::string &> signal_hub_error;
    mutable std::mutex m_hub_mutex;
    std::mutex m_billetes_mutex;

    CashHub() = default;
    ~CashHub() { detiene_for_all(); }

    bool intentar_registrar(const std::string &puerto, int ssp);
    std::vector<ffi::RouteRule> rutas_default(const ValidadorUnit *val);
    std::mutex m_entradas_mutex;
    std::map<uint32_t, uint32_t> m_entradas_sesion;

public:
    CashHub(const CashHub &) = delete;
    CashHub &operator=(const CashHub &) = delete;

    static CashHub &instance()
    {
        static CashHub inst;
        return inst;
    }

    std::atomic<bool> is_in_process{false};

    auto &on_credito() { return signal_credito; }
    auto &on_error() { return signal_hub_error; }

    std::string autentica() { return "native-rust-driver"; }

    void inicializar_hardware();

    void inicia_for_all(const Conf &conf = {}, const std::map<std::string, std::vector<ffi::RouteRule>> &set_routes = {});
    void detiene_for_all();

    void inicia_poll_for_all();
    void detiene_poll_for_all(size_t t_id);
    void reiniciar_for_all();

    void inicia_pago(size_t t_id, size_t monto_pesos, bool is_cambio = false);
    void inicia_pago(size_t t_id, const std::map<std::string, std::vector<ffi::PayoutItem>> &pagos_manuales);
    void inicia_pago_por_canales(size_t t_id, const std::map<std::string, std::vector<int32_t>> &mapa_canales);

    std::map<std::string, DeviceSnapshot> obten_ultimo_snapshot_level() const;
    std::map<std::string, DeviceSnapshot> obten_niveles_actuales_for_all();
    std::vector<ffi::DenomLevel> get_nivel_actual_by_id(const std::string &device_id) const;

    bool aceptar_escrow(const std::string &device_id);
    bool rechazar_escrow(const std::string &device_id);
    bool vaciar_dispositivo(const std::string &device_id, bool smart_empty);
    bool habilitar_denominaciones(const std::string &device_id, const std::vector<int32_t> &valores_centavos);
    void limpiar_cashbox(const std::string &device_id);
};