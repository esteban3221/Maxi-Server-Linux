#pragma once

#include "model/configuracion.hpp"
#include "view/config/general.hpp"

#include <string>
#include <vector>

class General : public VGeneral
{
public:
    explicit General(adw::Widget &parent);
    ~General() override = default;

    void carga_estado_inicial();

private:
    void on_notifi_changed(bool active);
    void on_logo_selected(uint32_t selected);
    void on_mensaje_changed(const std::string &msg);
    void on_temporizador_changed(uint32_t selected);

    void on_click_reboot();
    void on_click_shutdown();
    void on_rest_app();

    static std::vector<std::string> listar_imagenes(const std::string &dir);

    std::vector<std::string> logo_files_; // rutas completas correspondientes al ComboRow (índice + 1)
    bool loading_ = false;
};