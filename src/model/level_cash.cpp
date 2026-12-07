#include "model/level_cash.hpp"

LevelCash::LevelCash(const std::string &tipo) : TIPO(tipo) {}
LevelCash::~LevelCash() = default;

std::vector<std::shared_ptr<MLevelCash>> LevelCash::get_level_cash()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM " + TIPO);

    std::vector<std::shared_ptr<MLevelCash>> m_list_log;
    const size_t n = contenedor_data->at("Denominacion").size();
    m_list_log.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list_log.push_back(MLevelCash::create(
            std::stoull(contenedor_data->at("Denominacion")[i]),
            static_cast<uint32_t>(std::stoul(contenedor_data->at("Cant_Alm")[i])),
            static_cast<uint32_t>(std::stoul(contenedor_data->at("Cant_Recy")[i])),
            static_cast<uint16_t>(std::stoul(contenedor_data->at("Nivel_Inmo_Min")[i])),
            static_cast<uint16_t>(std::stoul(contenedor_data->at("Nivel_Inmo")[i])),
            static_cast<uint16_t>(std::stoul(contenedor_data->at("Nivel_Inmo_Max")[i])),
            0));
    }

    return m_list_log;
}

void LevelCash::update_level_cash(const std::shared_ptr<MLevelCash> &level)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE " + TIPO + " SET Cant_Alm = ?, Cant_Recy = ?, Nivel_Inmo_Min = ?, Nivel_Inmo = ?, Nivel_Inmo_Max = ? WHERE Denominacion = ?",
        level->m_cant_alm,
        level->m_cant_recy,
        level->m_nivel_inmo_min,
        level->m_nivel_inmo,
        level->m_nivel_inmo_max,
        level->m_denominacion);
}

void LevelCash::update_nivel_inmo(int denominacion, int nivel_inmo_min, int nivel_inmo, int nivel_inmo_max)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE " + TIPO + " SET Nivel_Inmo_Min = ?, Nivel_Inmo = ?, Nivel_Inmo_Max = ? WHERE Denominacion = ?",
        nivel_inmo_min,
        nivel_inmo,
        nivel_inmo_max,
        denominacion);
}