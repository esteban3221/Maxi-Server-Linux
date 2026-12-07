#pragma once

#include "adw_lvgl.h"
#include "model/configuracion.hpp"
#include "shared/global.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class VCarrousel
{
public:
    enum class DropdownTime
    {
        NONE = 0,
        FIVE,
        TEN,
        FIFTEEN,
        THIRTY,
        ONE_MIN
    };

    explicit VCarrousel(adw::Widget &parent);
    ~VCarrousel();

    VCarrousel(const VCarrousel &) = delete;
    VCarrousel &operator=(const VCarrousel &) = delete;

    adw::Widget &root() noexcept { return carousel_; }
    const adw::Widget &root() const noexcept { return carousel_; }

    // Recarga carpeta e intervalo desde BD (ids 8 y 9) y actualiza Global::Widget::default_home
    void init();
    void reload() { init(); }

    void set_on_exit(std::function<void()> cb);
    void set_interval(DropdownTime option);
    void set_interval_ms(uint32_t ms);

    void clear_pages();
    void load_from_folder(const std::string &ruta_carpeta, const std::string &drive_prefix = "");

    void start();
    void stop();
    void next();

    bool should_start_in_carrousel() const noexcept;
    size_t count() const noexcept { return carousel_.count(); }
    uint32_t &property_miliseconds_move() noexcept { return interval_ms_; }

    static std::vector<std::string> listar_contenido(const std::string &ruta_carpeta);

private:
    void apply_autoplay();
    void obtener_tiempo_carrousel();
    void on_img_clicked();

    adw::Carousel carousel_;
    std::function<void()> on_exit_;
    uint32_t interval_ms_ = 0;
    uint32_t last_tap_tick_ = 0;
    int count_click_image_ = 0;
};

namespace Global
{
    namespace Widget
    {
        extern std::string default_home;
        extern VCarrousel *v_carrousel;
    } // namespace Widget
} // namespace Global