#include "view/config/empresa.hpp"

VEmpresa::VEmpresa(adw::Widget &parent)
{
    adw::Page page(parent, 560);
    adw::BoxedList list(page, "Datos de la Empresa y Ticket");

    v_list_ety_datos_[0] = adw::EntryRow(list, "Razón Social", "Nombre de la empresa",
                                         false, adw::KeyboardMode::TextUpper, true);
    v_list_ety_datos_[1] = adw::EntryRow(list, "Dirección", "Calle, número y colonia",
                                         false, adw::KeyboardMode::TextLower, true);
    v_list_ety_datos_[2] = adw::EntryRow(list, "RFC", "RFC de la empresa",
                                         false, adw::KeyboardMode::TextUpper, true);
    v_list_ety_datos_[3] = adw::EntryRow(list, "Contacto", "Teléfono o correo",
                                         false, adw::KeyboardMode::TextLower, true);
    v_list_ety_datos_[4] = adw::EntryRow(list, "Agradecimiento", "Mensaje al pie del ticket",
                                         false, adw::KeyboardMode::TextLower, false);
}