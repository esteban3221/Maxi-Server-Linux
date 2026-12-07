#ifndef LV_CONF_H
#define LV_CONF_H

/* Color y memoria (32-bit en escritorio; en ESP32-P4 se configura vía menuconfig/Kconfig) */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_XRGB8888
#define LV_USE_STDLIB_MALLOC    LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING    LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_CLIB

/* Backend de ventana/entrada en Linux */
#define LV_USE_SDL              1
#define LV_SDL_INCLUDE_PATH     <SDL2/SDL.h>
#define LV_SDL_RENDER_MODE      LV_DISPLAY_RENDER_MODE_DIRECT
#define LV_SDL_BUF_COUNT        2
#define LV_SDL_FULLSCREEN       0
#define LV_SDL_DIRECT_EXIT      0
#define LV_SDL_MOUSEWHEEL_MODE  LV_SDL_MOUSEWHEEL_MODE_ENCODER

/* Widgets y librerías usadas por adw_lvgl.h y tus vistas */
#define LV_USE_QRCODE           1
#define LV_USE_SPAN             1
#define LV_USE_TILEVIEW         1
#define LV_USE_SPINNER          1
#define LV_USE_KEYBOARD         1
#define LV_USE_SPINBOX          1
#define LV_USE_DROPDOWN         1
#define LV_USE_TEXTAREA         1
#define LV_USE_SWITCH           1
#define LV_USE_CHECKBOX         1

/* Fuentes integradas de respaldo + símbolos LV_SYMBOL_* */
#define LV_FONT_MONTSERRAT_14   1
#define LV_FONT_MONTSERRAT_16   1
#define LV_FONT_MONTSERRAT_22   1
#define LV_FONT_MONTSERRAT_28   1
#define LV_FONT_DEFAULT         &lv_font_montserrat_16

/* Logs útiles durante migración */
#define LV_USE_LOG              1
#define LV_LOG_LEVEL            LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF           1

#endif /* LV_CONF_H */