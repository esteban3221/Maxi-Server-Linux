#include "view/config/validador.hpp"

VDetallesValidador::VDetallesValidador(adw::Widget &parent)
{
    adw::Page page(parent, 600);

    adw::Box hdr(page, adw::Orientation::Horizontal, 12);
    hdr.set_width(lv_pct(100));
    hdr.set_align(LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    adw::Label lbl_sub(hdr, "Monitorea el estado y puerto serial de los validadores.", ADW_FONT_BODY, ADW_COLOR_FG);
    lbl_sub.set_color(ADW_COLOR_FG, ADW_OPA_DIM);
    lbl_sub.set_flex_grow(1);
    lbl_sub.set_wrap(true);

    v_btn_test_coneccion_ = adw::Button(hdr, "Reconectar", adw::BtnVariant::Suggested, true);

    v_box_bill_ = std::make_unique<VValidador>(page, "Validador de Billetes (SSP 0)", 1);
    v_box_coin_ = std::make_unique<VValidador>(page, "Validador de Monedas (SSP 16)", 3);
}

void VDetallesValidador::on_show()
{
    if (v_box_bill_) v_box_bill_->on_show();
    if (v_box_coin_) v_box_coin_->on_show();
}