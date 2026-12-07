#pragma once

#include "adw_lvgl.h"
#include "model/level_cash.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class VRefill
{
public:
    explicit VRefill(adw::Widget &parent);
    virtual ~VRefill() = default;

    VRefill(const VRefill &) = delete;
    VRefill &operator=(const VRefill &) = delete;

    adw::Widget &root() { return root_; }

protected:
    void set_on_detener(std::function<void()> cb) { on_detener_ = std::move(cb); }
    void set_mostrar_cassette(bool visible);
    void set_estado_activo(bool activo);

    void render_monedas(const std::vector<std::shared_ptr<MLevelCash>> &items);
    void render_billetes(const std::vector<std::shared_ptr<MLevelCash>> &items);
    void update_moneda_row(size_t idx, const std::shared_ptr<MLevelCash> &item, bool highlight);
    void update_billete_row(size_t idx, const std::shared_ptr<MLevelCash> &item, bool highlight);
    void set_totales(double total_general, double total_mon, double parcial_mon, double total_bil, double parcial_bil);

private:
    adw::Box create_card(adw::Widget &parent, bool accent_border = false);
    adw::Label create_pill_badge(adw::Widget &parent, lv_color_t color);
    adw::Label build_kpi_card(adw::Widget &parent, const char *title, lv_color_t color, const lv_font_t *font, bool accent_border = false);
    void update_table_row(adw::ColumnView &table, size_t idx, const std::shared_ptr<MLevelCash> &item, bool show_alm);

    adw::Box root_;
    adw::HeaderBar header_;
    adw::Box split_;

    adw::ColumnView v_tree_reciclador_monedas_;
    adw::ColumnView v_tree_reciclador_billetes_;
    adw::Label v_lbl_total_parcial_monedas_;
    adw::Label v_lbl_total_parcial_billetes_;

    lv_obj_t *status_pill_ = nullptr;
    adw::Label lbl_status_;
    adw::Label v_lbl_total_;
    adw::Label v_lbl_total_monedas_;
    adw::Label v_lbl_total_billetes_;
    adw::Button v_btn_deten_;

    size_t monedas_rows_ = 0;
    size_t billetes_rows_ = 0;
    bool mostrar_cassette_ = true;
    std::function<void()> on_detener_;
};