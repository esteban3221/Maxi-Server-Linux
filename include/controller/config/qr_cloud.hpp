#pragma once

#include "controller/cloud/cloud.h"
#include "model/configuracion.hpp"
#include "view/config/qr_cloud.hpp"

#include <atomic>
#include <memory>

class QrCloud : public VQrCloud
{
public:
    explicit QrCloud(adw::Widget &parent);
    ~QrCloud() override;

    void on_show();
    void on_hide();

private:
    void on_dropdown_canal_changed(uint32_t selected_index);

    bool loading_ = false;
    std::shared_ptr<std::atomic<bool>> alive_ = std::make_shared<std::atomic<bool>>(true);
};