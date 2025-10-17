#pragma once
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

class ThreadPool {
public:
    explicit ThreadPool(int n);
    ~ThreadPool();

    void enqueue(std::function<void()> fn);
    int size() const { return static_cast<int>(workers_.size()); }
    int active() const { return active_.load(); }

private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> q_;
    std::mutex m_;
    std::condition_variable cv_;
    std::atomic<bool> stop_{false};
    std::atomic<int> active_{0};
};
