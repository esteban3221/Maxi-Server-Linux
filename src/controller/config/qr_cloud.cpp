#include "controller/config/qr_cloud.hpp"
#include "shared/global.hpp"

#include <mutex>
#include <string>
#include <thread>

QrCloud::QrCloud(adw::Widget &parent)
    : VQrCloud(parent)
{
    signal_canal_changed().connect([this](uint32_t idx)
    {
        if (!loading_)
            on_dropdown_canal_changed(idx);
    });
}

QrCloud::~QrCloud()
{
    alive_->store(false);
    Cloud::poll_status_pair.store(false);
}

void QrCloud::on_dropdown_canal_changed(uint32_t selected_index)
{
    auto db = std::make_unique<Configuracion>();
    std::string canal = (selected_index == 0) ? "lts" : "test";
    db->update_conf(MConfiguracion::create(105, "Canal de Actualización", canal));
}

void QrCloud::on_hide()
{
    Cloud::poll_status_pair.store(false);
}

void QrCloud::on_show()
{
    loading_ = true;
    Cloud::poll_status_pair.store(true);
    {
        std::lock_guard<std::mutex> lock(Cloud::cloud_mutex);
        Cloud::qr_url.clear();
        Cloud::pairing_code.clear();
    }

    auto db = std::make_unique<Configuracion>();
    auto config_data = db->get_conf_data(101, 105);

    const auto get_val = [&](size_t idx) -> std::string
    {
        return (idx < config_data.size() && config_data[idx]) ? config_data[idx]->m_valor : "";
    };

    const std::string server_url = get_val(0);
    const std::string token = get_val(1);
    const std::string device_uuid = get_val(2);
    const std::string canal = get_val(4);

    set_uuid(device_uuid.empty() ? "No encontrado" : device_uuid);
    set_canal(canal == "lts" ? 0 : 1);
    loading_ = false;

    if (!token.empty())
    {
        set_estado(CloudStatus::Conectado, "Dispositivo vinculado");
        set_pin("Vinculado");
        return;
    }

    if (server_url.empty())
    {
        set_estado(CloudStatus::Desconectado, "URL no configurada");
        return;
    }

    set_estado(CloudStatus::EsperandoVinculo, "Conectando...");
    auto alive = alive_;

    std::thread([this, alive, server_url]()
    {
        bool ok = iniciar_vinculacion_qr(server_url, [this, alive](std::string url, std::string pin)
        {
            adw::UiDispatcher::post([this, alive, url = std::move(url), pin = std::move(pin)]()
            {
                if (!alive->load())
                    return;
                actualizar_qr(url);
                set_pin(pin);
                set_estado(CloudStatus::EsperandoVinculo);
            });
        });

        adw::UiDispatcher::post([this, alive, ok]()
        {
            if (!alive->load())
                return;
            if (ok)
            {
                set_estado(CloudStatus::Conectado, "Vinculado y conectado");
                Global::System::showNotify("Maxicajero", "¡Vinculación Exitosa!", "dialog-information");
            }
            else
            {
                set_estado(CloudStatus::Desconectado, "Detenida o expirada");
            }
        });
    }).detach();
}