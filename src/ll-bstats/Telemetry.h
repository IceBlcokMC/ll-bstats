#pragma once
#include <atomic>
#include <memory>

#include "ll-bstats/bstats/Metrics.h"

#include "ll/api/thread/ThreadPoolExecutor.h"

namespace ll::coro {
class ConditionVariable;
}

namespace ll_bstats {

class Telemetry : public bukkit::Metrics {
private:
    bool                                         isInited_{false};
    std::atomic_bool                             isRunning_{false};
    std::shared_ptr<std::atomic<bool>>           quit{nullptr};
    std::shared_ptr<ll::coro::ConditionVariable> cv{nullptr};

public:
    explicit Telemetry(int pluginId, std::string const& pluginVersion);
    virtual ~Telemetry();

    static std::string const& getServiceUUID();

    virtual void initCharts();

    virtual void collect();

    bool isRunning() const;

    // collects and submits the data
    void submit();

    // initConstant and launch coro task
    void launch(ll::thread::ThreadPoolExecutor& executor);

    void shutdown();
};


} // namespace ll_bstats