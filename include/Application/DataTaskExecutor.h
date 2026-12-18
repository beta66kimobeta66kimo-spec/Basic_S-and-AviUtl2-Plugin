#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <vector>

namespace Application
{
// Owner of a bounded reusable worker set. Tasks never receive a Registry or
// HWND; publication remains an owner-thread, revision-aware responsibility.
class DataTaskExecutor
{
public:
    enum class Priority { Background, Interactive };
    struct Limits
    {
        unsigned workers=0; // zero selects a conservative hardware-based default
        std::size_t queuedTasks=16;
        std::uint64_t memoryBytes=512ULL*1024*1024;
    };
    explicit DataTaskExecutor(Limits limits):limits_(limits)
    {
        const auto hardware=(std::max)(1u,std::thread::hardware_concurrency());
        const auto automatic=(std::min)(4u,hardware>1?hardware-1:1u);
        limits_.workers=(std::max)(1u,(std::min)(hardware,limits.workers?limits.workers:automatic));
        try {for(unsigned i=0;i<limits_.workers;++i)workers_.emplace_back([this]{Worker();});}
        catch(...) {Shutdown();throw;}
    }
    ~DataTaskExecutor(){Shutdown();}
    DataTaskExecutor(const DataTaskExecutor&)=delete;
    DataTaskExecutor& operator=(const DataTaskExecutor&)=delete;
    [[nodiscard]] bool Submit(std::function<void(std::stop_token)> work,
        std::uint64_t estimatedBytes,Priority priority=Priority::Background)
    {
        if(!work)return false;
        std::lock_guard lock(mutex_);
        if(stop_.stop_requested() || queue_.size()>=limits_.queuedTasks ||
            estimatedBytes>limits_.memoryBytes-reservedBytes_)return false;
        auto position=queue_.end();
        if(priority==Priority::Interactive)
            position=std::find_if(queue_.begin(),queue_.end(),[](const Item& item)
                {return item.priority==Priority::Background;});
        queue_.insert(position,Item{std::move(work),estimatedBytes,priority});
        reservedBytes_+=estimatedBytes;
        wake_.notify_one();return true;
    }
    void Shutdown() noexcept
    {
        {std::lock_guard lock(mutex_);stop_.request_stop();}
        wake_.notify_all();
        // Queued callbacks receive a requested stop token and must publish
        // cancellation rather than leave their completion handles unresolved.
        workers_.clear();
    }
    [[nodiscard]] unsigned WorkerCount() const noexcept{return limits_.workers;}
    [[nodiscard]] std::uint64_t ReservedBytes() const
    {std::lock_guard lock(mutex_);return reservedBytes_;}
    [[nodiscard]] std::uint64_t FailedTasks() const noexcept{return failed_.load();}
private:
    struct Item
    {
        std::function<void(std::stop_token)> work;
        std::uint64_t bytes;
        Priority priority;
    };
    void Worker() noexcept
    {
        for(;;)
        {
            Item item;
            {
                std::unique_lock lock(mutex_);
                wake_.wait(lock,[&]{return stop_.stop_requested() || !queue_.empty();});
                if(queue_.empty())return;
                item=std::move(queue_.front());queue_.pop_front();
            }
            try {item.work(stop_.get_token());} catch(...) {++failed_;}
            // Destroy captures (including input snapshots) before releasing
            // their admission reservation.
            item.work={};
            {std::lock_guard lock(mutex_);reservedBytes_-=item.bytes;}
        }
    }
    Limits limits_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Item> queue_;
    std::uint64_t reservedBytes_=0;
    std::stop_source stop_;
    std::atomic<std::uint64_t> failed_{0};
    std::vector<std::jthread> workers_;
};

// Shared application budget across workspaces; isolated tests may still
// construct an executor with explicit deterministic limits.
inline DataTaskExecutor& SharedDataTaskExecutor()
{
    static DataTaskExecutor executor(DataTaskExecutor::Limits{});
    return executor;
}
}
