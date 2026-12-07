#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "controller/cloud/cloud.h"
#include "controller/cloud/updaper.hpp"
#include "model/log.hpp"

class CloudWorker
{
private:
    std::atomic<bool> m_running{false};
    std::thread m_worker_thread;
    std::mutex m_cv_mutex;
    std::condition_variable m_cv;

    void process_queue();
    void sincronizar_logs_pendientes();

public:
    static CloudWorker &getInstance()
    {
        static CloudWorker instance;
        return instance;
    }

    ~CloudWorker() { stop(); }

    void start();
    void stop();
};