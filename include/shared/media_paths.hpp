#pragma once

#include <string>

namespace Maxi::Paths
{
#ifdef ESP_PLATFORM
    inline constexpr const char *kMediaRoot     = "/sdcard/maxi/media";
    inline constexpr const char *kLogosDir      = "/sdcard/maxi/media/logos";
    inline constexpr const char *kCarrouselDir  = "/sdcard/maxi/media/carrousel";
#else
    inline constexpr const char *kMediaRoot     = "/opt/maxi/media";
    inline constexpr const char *kLogosDir      = "/opt/maxi/media/logos";
    inline constexpr const char *kCarrouselDir  = "/opt/maxi/media/carrousel";
#endif
} // namespace Maxi::Paths