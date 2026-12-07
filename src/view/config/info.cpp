#include "view/config/info.hpp"

VInfo::VInfo(adw::Widget &parent)
{
    adw::Page page(parent, 560);
    adw::BoxedList list(page, "Información del Sistema");

    v_list_info_system_[0] = adw::ValueRow(list, "Nombre del Dispositivo", "", "--", ADW_COLOR_FG, ADW_FONT_MONO, true);
    v_list_info_system_[1] = adw::ValueRow(list, "Modelo de Hardware", "", "--", ADW_COLOR_FG, ADW_FONT_BODY, true);
    v_list_info_system_[2] = adw::ValueRow(list, "Procesador", "", "--", ADW_COLOR_FG, ADW_FONT_BODY, true);
    v_list_info_system_[3] = adw::ValueRow(list, "Memoria", "", "--", ADW_COLOR_FG, ADW_FONT_MONO, true);
    v_list_info_system_[4] = adw::ValueRow(list, "Disco", "", "--", ADW_COLOR_FG, ADW_FONT_MONO, true);
    v_list_info_system_[5] = adw::ValueRow(list, "Versión POS", "", "--", ADW_COLOR_ACCENT_TEXT, ADW_FONT_MONO, false);
}

void VInfo::set_info_value(size_t index, const std::string &value)
{
    if (index < v_list_info_system_.size())
        v_list_info_system_[index].set_value(value.empty() ? "--" : value);
}