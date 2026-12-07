#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "coneccion.hpp"

class MPagoPendiente
{
public:
    size_t m_id;
    int m_id_log;
    int m_remanente;
    std::string m_status;

    MPagoPendiente(size_t id, int id_log, int remanente, std::string status)
        : m_id(id),
          m_id_log(id_log),
          m_remanente(remanente),
          m_status(std::move(status))
    {
    }

    static std::shared_ptr<MPagoPendiente> create(size_t id, int id_log, int remanente, std::string status)
    {
        return std::make_shared<MPagoPendiente>(id, id_log, remanente, std::move(status));
    }
};

class PagoPendiente
{
public:
    PagoPendiente();
    ~PagoPendiente();

    std::vector<std::shared_ptr<MPagoPendiente>> get_log_historial();
    void update_log_historial(const std::shared_ptr<MPagoPendiente> &list);
};