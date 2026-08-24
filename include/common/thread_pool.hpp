#ifndef DISTRIBUTED_CLOUD_STORAGE_THREAD_POOL_HPP
#define DISTRIBUTED_CLOUD_STORAGE_THREAD_POOL_HPP

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace dcs::common {

class ThreadPool {
public:
    explicit ThreadPool(std::size_t worker_count = 4);
    ~ThreadPool();

    template <typename F>
    bool enqueue(F&& task) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopping_) {
                return false;
            }
            tasks_.emplace(std::forward<F>(task));
        }
        condition_.notify_one();
        return true;
    }

    void shutdown();
    bool running() const;

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    mutable std::mutex mutex_;
    std::condition_variable condition_;
    bool stopping_;
};

}  // namespace dcs::common

#endif  // DISTRIBUTED_CLOUD_STORAGE_THREAD_POOL_HPP
