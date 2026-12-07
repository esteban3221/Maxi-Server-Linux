#include "shared/global.hpp"
#include "adw_lvgl.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <iomanip>
#include <memory>
#include <sstream>
#include <utility>

namespace Global
{
    namespace Widget
    {
        std::string vista_actual;
        ViewCarga *v_view_carga = nullptr;
        ViewStack *v_main_stack = nullptr;

        namespace Impresora
        {
            bool state_vizualizacion[6]{false};
            std::atomic<bool> impresion_activa{false};
        } // namespace Impresora
    } // namespace Widget

    namespace Utility
    {
        int total_anterior(const std::map<int, int> &map)
        {
            int total = 0;
            for (const auto &i : map)
                total += i.first * i.second;
            return total;
        }
    } // namespace Utility

    namespace System
    {
        bool stob(const std::string &data)
        {
            return data == "1";
        }

        std::string exec(const char *cmd)
        {
#if defined(ESP_PLATFORM)
            (void)cmd;
            return {};
#else
            std::array<char, 128> buffer{};
            std::string result;

            auto file_deleter = [](FILE *file)
            {
                if (file)
                    pclose(file);
            };

            std::unique_ptr<FILE, decltype(file_deleter)> pipe(popen(cmd, "r"), file_deleter);
            if (!pipe)
                throw std::runtime_error("popen() failed!");

            while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr)
                result += buffer.data();

            result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
            return result;
#endif
        }

        std::string formatTime(int seconds)
        {
            int minutes = seconds / 60;
            int remainingSeconds = seconds % 60;

            std::ostringstream oss;
            oss << std::setw(2) << std::setfill('0') << minutes << ":"
                << std::setw(2) << std::setfill('0') << remainingSeconds;
            return oss.str();
        }

        void showNotify(const char *title, const char *subtitle, const char *type)
        {
            (void)type;
            std::string msg;
            if (title && title[0] != '\0')
                msg = title;
            if (subtitle && subtitle[0] != '\0')
            {
                if (!msg.empty())
                    msg += ": ";
                msg += subtitle;
            }
            if (msg.empty())
                return;

            Async::post_to_gui([text = std::move(msg)]()
            {
                adw::Toast::show(text, 2800);
            });
        }
    } // namespace System

    namespace User
    {
        std::string Current;
        int id = -1;
    } // namespace User

    namespace
    {
        std::mutex g_ui_queue_mutex;
        std::queue<std::function<void()>> g_ui_queue;
        lv_timer_t *g_ui_pump_timer = nullptr;

        void ui_pump_timer_cb(lv_timer_t *t)
        {
            (void)t;
            Async::process_pending();
        }
    } // namespace

    void Async::init_pump(uint32_t period_ms)
    {
        if (!g_ui_pump_timer)
        {
            g_ui_pump_timer = lv_timer_create(ui_pump_timer_cb, period_ms, nullptr);
        }
    }

    void Async::process_pending()
    {
        std::queue<std::function<void()>> local;
        {
            std::lock_guard<std::mutex> lock(g_ui_queue_mutex);
            std::swap(local, g_ui_queue);
        }
        while (!local.empty())
        {
            auto fn = std::move(local.front());
            local.pop();
            if (fn)
                fn();
        }
    }

    void Async::post_to_gui(std::function<void()> func)
    {
        if (!func)
            return;
        std::lock_guard<std::mutex> lock(g_ui_queue_mutex);
        g_ui_queue.push(std::move(func));
    }

    void Async::on_dispatcher_emit()
    {
        process_pending();
    }

    void Async::dispatch_to_gui(std::function<void()> func)
    {
        post_to_gui(std::move(func));
    }

} // namespace Global