#pragma once
#include <vector>
#include <optional>
#include <memory>

#include "collectors/ICollector.hpp"
#include "model/Metric.hpp"
#include "Logger.hpp"
#include "ThreadPool.hpp"

class SystemMonitor {
public:
    explicit SystemMonitor(Logger& logger, ThreadPool& thread_pool);

    void add_collector(std::unique_ptr<ICollector> collector);
    std::optional<std::vector<Metric>> collect_all();

private:
    std::vector<std::unique_ptr<ICollector>> collectors_;
    Logger& logger_;
    ThreadPool& thread_pool_;
};