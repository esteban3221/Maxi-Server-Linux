#include <atomic>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

#ifndef ESP_PLATFORM
#include <limits.h>
#include <unistd.h>
#endif

#include "adw_lvgl.h"
#include "shared/global.hpp"
#include "controller/main_window.hpp" // <- Descomentar al migrar MainWindow
#include <worker.hpp>

namespace
{
    std::atomic<bool> g_running{true};

    void handle_signal(int)
    {
        g_running.store(false);
    }

    void clear_update_flag()
    {
#ifndef ESP_PLATFORM
        char result_[PATH_MAX];
        ssize_t count = readlink("/proc/self/exe", result_, PATH_MAX);
        if (count <= 0)
            return;

        std::string current_executable_path(result_, static_cast<size_t>(count));
        std::string flag_path = current_executable_path + ".update_in_progress";

        std::error_code ec;
        if (std::filesystem::exists(flag_path, ec))
        {
            std::filesystem::remove(flag_path, ec);
            if (!ec)
            {
                std::cout << "[Health Check] Nueva versión validada con éxito. Archivo de flag eliminado.\n";
            }
        }
#endif
    }
} // namespace

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    clear_update_flag();

    lv_init();

    // Ventana SDL2 en Linux (800x480 o 1024x600 según tu pantalla destino)
    lv_display_t *disp = lv_sdl_window_create(1024, 600);
    lv_display_add_event_cb(disp, [](lv_event_t *)
                            { g_running.store(false); }, LV_EVENT_DELETE, nullptr);
    lv_sdl_window_set_title(disp, "Maxicajero Server");
    lv_sdl_mouse_create();
    lv_sdl_mousewheel_create();
    lv_sdl_keyboard_create();

    adw::UiDispatcher::init();
    Global::Async::init_pump();

    auto main_window = std::make_unique<MainWindow>();

    while (g_running.load() && lv_display_get_next(nullptr) != nullptr)
    {
        uint32_t delay_ms = lv_timer_handler();
        if (delay_ms < 1)
            delay_ms = 1;
        else if (delay_ms > 16)
            delay_ms = 16;
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }

    main_window.reset();
    CloudWorker::getInstance().stop();
    lv_deinit();
    
    return 0;
}