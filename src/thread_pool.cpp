#include "thread_pool.hpp"

ThreadPool::ThreadPool(int n) {
    if (n <= 0) n = std::thread::hardware_concurrency();
    for (int i = 0; i < n; ++i) {
        workers_.emplace_back([this]{
            while (true) {
                std::function<void()> job;
                {
                    std::unique_lock<std::mutex> lk(m_);
                    cv_.wait(lk, [this]{ return stop_.load() || !q_.empty(); });
                    if (stop_.load() && q_.empty()) return;
                    job = std::move(q_.front());
                    q_.pop();
                }
                active_.fetch_add(1);
                job();
                active_.fetch_sub(1);
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    stop_.store(true);
    cv_.notify_all();
    for (auto& t : workers_) if (t.joinable()) t.join();
}

void ThreadPool::enqueue(std::function<void()> fn) {
    {
        std::lock_guard<std::mutex> lk(m_);
        q_.push(std::move(fn));
    }
    cv_.notify_one();
}
