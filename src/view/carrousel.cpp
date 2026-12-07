#include "view/carrousel.hpp"
#include "ui/view_stack.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <memory>
#include <utility>

namespace Global
{
    namespace Widget
    {
        VCarrousel *v_carrousel = nullptr;
        std::string default_home = "0";
    } // namespace Widget
} // namespace Global

namespace
{
std::string default_fs_prefix()
{
#if defined(LV_USE_FS_POSIX) && LV_USE_FS_POSIX
    return std::string(1, LV_FS_POSIX_LETTER) + ":";
#elif defined(LV_USE_FS_STDIO) && LV_USE_FS_STDIO
    return std::string(1, LV_FS_STDIO_LETTER) + ":";
#else
    return "A:";
#endif
}
} // namespace

VCarrousel::VCarrousel(adw::Widget &parent)
    : carousel_(parent, true)
{
    carousel_.signal_tap().connect([this]() { on_img_clicked(); });
    init();
}

VCarrousel::~VCarrousel()
{
    if (lv_display_get_next(nullptr) != nullptr)
    {
        clear_pages();
    }
}

void VCarrousel::set_on_exit(std::function<void()> cb)
{
    on_exit_ = std::move(cb);
}

void VCarrousel::set_interval(DropdownTime option)
{
    switch (option)
    {
    case DropdownTime::FIVE:    interval_ms_ = 5000;  break;
    case DropdownTime::TEN:     interval_ms_ = 10000; break;
    case DropdownTime::FIFTEEN: interval_ms_ = 15000; break;
    case DropdownTime::THIRTY:  interval_ms_ = 30000; break;
    case DropdownTime::ONE_MIN: interval_ms_ = 60000; break;
    case DropdownTime::NONE:
    default:                    interval_ms_ = 0;     break;
    }

    Global::Widget::default_home = should_start_in_carrousel() ? "10" : "0";
    apply_autoplay();
}

void VCarrousel::set_interval_ms(uint32_t ms)
{
    interval_ms_ = ms;
    Global::Widget::default_home = should_start_in_carrousel() ? "10" : "0";
    apply_autoplay();
}

bool VCarrousel::should_start_in_carrousel() const noexcept
{
    return interval_ms_ > 0 && carousel_.count() > 0;
}

void VCarrousel::clear_pages()
{
    carousel_.stop_autoplay();
    carousel_.clear_slides();
}

void VCarrousel::load_from_folder(const std::string &ruta_carpeta, const std::string &drive_prefix)
{
    clear_pages();

    if (ruta_carpeta.empty())
        return;

    const std::string prefix = drive_prefix.empty() ? default_fs_prefix() : drive_prefix;
    for (const auto &ruta : listar_contenido(ruta_carpeta))
    {
        carousel_.add_image_slide(prefix + ruta, true);
    }

    Global::Widget::default_home = should_start_in_carrousel() ? "10" : "0";
    apply_autoplay();
}

void VCarrousel::init()
{
    obtener_tiempo_carrousel();

    auto db = std::make_unique<Configuracion>();
    auto db_general = db->get_conf_data(8, 9);

    if (!db_general.empty() && db_general[0])
    {
        load_from_folder(db_general[0]->m_valor);
    }

    Global::Widget::default_home = should_start_in_carrousel() ? "10" : "0";
}

void VCarrousel::obtener_tiempo_carrousel()
{
    auto db = std::make_unique<Configuracion>();
    auto db_general = db->get_conf_data(9, 9);

    int opcion = 0;
    if (!db_general.empty() && db_general[0] && !db_general[0]->m_valor.empty())
    {
        try
        {
            opcion = std::stoi(db_general[0]->m_valor);
        }
        catch (...)
        {
            opcion = 0;
        }
    }

    set_interval(static_cast<DropdownTime>(opcion));
}

void VCarrousel::start()
{
    apply_autoplay();
}

void VCarrousel::stop()
{
    carousel_.stop_autoplay();
}

void VCarrousel::next()
{
    carousel_.next();
}

void VCarrousel::apply_autoplay()
{
    if (interval_ms_ > 0 && carousel_.count() > 1)
    {
        carousel_.start_autoplay(interval_ms_);
    }
    else
    {
        carousel_.stop_autoplay();
    }
}

void VCarrousel::on_img_clicked()
{
    constexpr uint32_t kTapWindowMs = 2500;
    constexpr int kRequiredTaps = 6;

    if (lv_tick_elaps(last_tap_tick_) > kTapWindowMs)
    {
        count_click_image_ = 0;
    }
    last_tap_tick_ = lv_tick_get();
    ++count_click_image_;

    if (count_click_image_ >= kRequiredTaps)
    {
        count_click_image_ = 0;
        stop();

        if (on_exit_)
        {
            on_exit_();
        }
        else if (Global::Widget::v_main_stack)
        {
            Global::Widget::v_main_stack->set_visible_child("0");
        }
    }
}

std::vector<std::string> VCarrousel::listar_contenido(const std::string &ruta_carpeta)
{
    std::vector<std::string> archivos;
    std::error_code ec;

    for (const auto &entry : std::filesystem::directory_iterator(ruta_carpeta, ec))
    {
        if (!entry.is_regular_file())
            continue;

        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".bin")
        {
            archivos.push_back(entry.path().string());
        }
    }

    if (ec)
    {
        CROW_LOG_ERROR << "Error al acceder al directorio de carrusel (" << ruta_carpeta << "): " << ec.message();
    }

    std::sort(archivos.begin(), archivos.end());
    return archivos;
}