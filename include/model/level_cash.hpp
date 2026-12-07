#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "coneccion.hpp"

class MLevelCash
{
public:
    int64_t m_denominacion;
    uint32_t m_cant_alm;
    uint32_t m_cant_recy;
    uint16_t m_nivel_inmo_min;
    uint16_t m_nivel_inmo;
    uint16_t m_nivel_inmo_max;
    uint32_t m_ingreso;

    MLevelCash(uint64_t denominacion,
               uint32_t cant_alm,
               uint32_t cant_recy,
               uint16_t nivel_inmo_min,
               uint16_t nivel_inmo,
               uint16_t nivel_inmo_max,
               uint32_t ingreso)
        : m_denominacion(static_cast<int64_t>(denominacion)),
          m_cant_alm(cant_alm),
          m_cant_recy(cant_recy),
          m_nivel_inmo_min(nivel_inmo_min),
          m_nivel_inmo(nivel_inmo),
          m_nivel_inmo_max(nivel_inmo_max),
          m_ingreso(ingreso)
    {
    }

    static std::shared_ptr<MLevelCash> create(uint64_t denominacion,
                                              uint32_t cant_alm,
                                              uint32_t cant_recy,
                                              uint16_t nivel_inmo_min,
                                              uint16_t nivel_inmo,
                                              uint16_t nivel_inmo_max,
                                              uint32_t ingreso)
    {
        return std::make_shared<MLevelCash>(
            denominacion, cant_alm, cant_recy, nivel_inmo_min, nivel_inmo, nivel_inmo_max, ingreso);
    }
};

class LevelCash
{
private:
    const std::string TIPO;

public:
    explicit LevelCash(const std::string &tipo);
    ~LevelCash();

    std::vector<std::shared_ptr<MLevelCash>> get_level_cash();
    void update_level_cash(const std::shared_ptr<MLevelCash> &level);
    void update_nivel_inmo(int denominacion, int nivel_inmo_min, int nivel_inmo, int nivel_inmo_max);
};