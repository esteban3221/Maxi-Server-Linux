#include "view/config/base.validador.hpp"
#include "model/configuracion.hpp"

#include <algorithm>
#include <filesystem>
#include <memory>

namespace
{
constexpr std::array<const char *, 11> kCamposValidador = {
    "ID", "Conectado", "Ver. SSP", "Error", "Firmware",
    "Set Regional", "ID Serial", "ID Módulo", "Revisión",
    "Revisión Módulo", "Reloj Interno"
};
} // namespace

VValidador::VValidador(adw::Widget &parent, const std::string &titulo_inicial, uint16_t id_conf)
    : id_conf_(id_conf)
{
    adw::BoxedList list(parent, titulo_inicial);

    v_row_modelo_ = adw::ValueRow(list, "Modelo", "", "Sin Definir", ADW_COLOR_ACCENT_TEXT, ADW_FONT_HEADING, true);
    v_drop_puerto_ = adw::ComboRow(list, "Puerto Serial", "", "Sin puertos", 0, true);

    for (size_t i = 0; i < kCamposValidador.size(); ++i)
    {
        const bool sep = (i + 1 < kCamposValidador.size());
        v_lbl_data_[i] = adw::ValueRow(list, kCamposValidador[i], "", "--", ADW_COLOR_FG, ADW_FONT_MONO, sep);
    }

    v_drop_puerto_.signal_changed().connect([this](uint32_t)
    {
        if (loading_)
            return;

        const std::string puerto = get_puerto_seleccionado();
        if (!puerto.empty() && puerto != "Sin puertos")
        {
            auto db = std::make_unique<Configuracion>();
            db->update_conf(MConfiguracion::create(id_conf_, "Puerto Validador", puerto));
        }
    });

    on_show();
}

void VValidador::llena_puertos()
{
    puertos_.clear();
#ifndef ESP_PLATFORM
    std::error_code ec;
    for (const auto &entry : std::filesystem::directory_iterator("/dev", ec))
    {
        if (entry.is_character_file() && entry.path().string().find("ttyUSB") != std::string::npos)
            puertos_.emplace_back(entry.path().string());
    }
    std::sort(puertos_.begin(), puertos_.end());
#endif
}

void VValidador::on_show()
{
    loading_ = true;
    llena_puertos();

    std::string opciones;
    if (puertos_.empty())
    {
        opciones = "Sin puertos";
    }
    else
    {
        for (size_t i = 0; i < puertos_.size(); ++i)
        {
            if (i > 0) opciones += '\n';
            opciones += puertos_[i];
        }
    }

    lv_dropdown_set_options(v_drop_puerto_.raw(), opciones.c_str());

    auto db = std::make_unique<Configuracion>();
    auto data = db->get_conf_data(id_conf_, id_conf_);
    const std::string puerto_db = (!data.empty() && data[0]) ? data[0]->m_valor : "";

    uint32_t selected = 0;
    for (size_t i = 0; i < puertos_.size(); ++i)
    {
        if (puertos_[i] == puerto_db)
        {
            selected = static_cast<uint32_t>(i);
            break;
        }
    }
    v_drop_puerto_.set_selected(selected);
    loading_ = false;
}

std::string VValidador::get_puerto_seleccionado() const
{
    const uint32_t idx = v_drop_puerto_.get_selected();
    if (idx < puertos_.size())
        return puertos_[idx];
    return "";
}

void VValidador::set_data_lbl(const std::string &json)
{
    auto j = crow::json::load(json);
    if (j)
        set_data_lbl(j);
}

void VValidador::set_data_lbl(const crow::json::rvalue &json)
{
    v_row_modelo_.set_value(std::string(json["deviceModel"].s()));
    v_lbl_data_[0].set_value(std::string(json["deviceID"].s()));
    v_lbl_data_[1].set_value(json["isOpen"].b() ? "Sí" : "No");
    v_lbl_data_[2].set_value(std::to_string(json["sspProtocolVersion"].i()));
    v_lbl_data_[3].set_value(std::string(json["deviceError"].s()));
    v_lbl_data_[4].set_value(std::string(json["firmware"].s()));
    v_lbl_data_[5].set_value(std::string(json["dataset"].s()));

    v_lbl_data_[6].set_value(json.has("validatorSerialNumber")
                                 ? std::string(json["validatorSerialNumber"].s())
                                 : std::string(json["primaryHopperSerialNumber"].s()));
    v_lbl_data_[7].set_value(json.has("payoutModuleSerialNumber")
                                 ? std::string(json["payoutModuleSerialNumber"].s())
                                 : std::string(json["coinFeederSerialNumber"].s()));
    v_lbl_data_[8].set_value(json.has("validatorRevision")
                                 ? std::string(json["validatorRevision"].s())
                                 : std::string(json["primaryHopperBuildRevision"].s()));
    v_lbl_data_[9].set_value(json.has("payoutModuleRevision")
                                 ? std::string(json["payoutModuleRevision"].s())
                                 : std::string(json["coinFeederBuildRevision"].s()));
    v_lbl_data_[10].set_value(std::string(json["realTimeClock"].s()));
}