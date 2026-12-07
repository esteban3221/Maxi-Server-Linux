#include "controller/cloud/worker.hpp"

void CloudWorker::process_queue()
{
    while (m_running.load())
    {
        try
        {
            sincronizar_logs_pendientes();
            checkAndApplyUpdate();
        }
        catch (const std::exception &e)
        {
            CROW_LOG_WARNING << "Error en el worker de sincronizacion: " << e.what();
        }

        std::unique_lock<std::mutex> lock(m_cv_mutex);
        m_cv.wait_for(lock, std::chrono::minutes(15), [this]() { return !m_running.load(); });
    }
}

void CloudWorker::sincronizar_logs_pendientes()
{
    auto &database = Database::getInstance();
    auto result = database.sqlite3->command(
        "SELECT Id, IdUser, Tipo, Descripcion, Metodo, Ingreso, Cambio, Total, Estatus, Fecha, uuid_cloud "
        "FROM log WHERE sync_status = 0");

    if (!result || result->empty() || !result->contains("Id"))
        return;

    size_t total_rows = result->at("Id").size();
    for (size_t i = 0; i < total_rows; ++i)
    {
        if (!m_running.load())
            break;

        auto mlog = MLog::create(
            static_cast<size_t>(std::stoull(result->at("Id")[i])),
            static_cast<size_t>(std::stoull(result->at("IdUser")[i])),
            result->at("Tipo")[i],
            result->at("Descripcion")[i],
            result->at("Metodo")[i],
            static_cast<int>(std::stod(result->at("Ingreso")[i])),
            static_cast<int>(std::stod(result->at("Cambio")[i])),
            static_cast<int>(std::stod(result->at("Total")[i])),
            result->at("Estatus")[i],
            DateTime::from_string(result->at("Fecha")[i]),
            result->at("uuid_cloud")[i]);

        Cloud::sincronizar_con_nube_async(mlog);
    }
}

void CloudWorker::start()
{
    if (!m_running.exchange(true))
    {
        m_worker_thread = std::thread(&CloudWorker::process_queue, this);
        CROW_LOG_INFO << "Worker de sincronizacion en la nube iniciado.";
    }
}

void CloudWorker::stop()
{
    if (m_running.exchange(false))
    {
        {
            std::lock_guard<std::mutex> lock(m_cv_mutex);
        }
        m_cv.notify_all();
        if (m_worker_thread.joinable())
        {
            m_worker_thread.join();
        }
        CROW_LOG_INFO << "Worker de sincronizacion detenido.";
    }
}