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
    explicit ThreadPool(size_t n) { start(n); }
    ~ThreadPool() { stop(); }

    void enqueue(std::function<void()> job) {
        {
            std::lock_guard<std::mutex> lk(m);
            q.push(std::move(job));
        }
        cv.notify_one();
    }

    // Wait until `count` jobs (that you submitted) have finished.
    void wait_count(size_t count) {
        std::unique_lock<std::mutex> lk(done_m);
        done_cv.wait(lk, [&]{ return done_counter >= count; });
    }

    // Reset counter for next stage
    void reset_done() {
        std::lock_guard<std::mutex> lk(done_m);
        done_counter = 0;
    }

    // Called by workers after a job completes
    void mark_done() {
        {
            std::lock_guard<std::mutex> lk(done_m);
            ++done_counter;
        }
        done_cv.notify_one();
    }

private:
    void start(size_t n) {
        running = true;
        workers.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> job;
                    {
                        std::unique_lock<std::mutex> lk(m);
                        cv.wait(lk, [&]{ return !running || !q.empty(); });
                        if (!running && q.empty()) return;
                        job = std::move(q.front());
                        q.pop();
                    }
                    job();
                    mark_done();
                }
            });
        }
    }

    void stop() {
        {
            std::lock_guard<std::mutex> lk(m);
            running = false;
        }
        cv.notify_all();
        for (auto& t : workers) if (t.joinable()) t.join();
    }

    std::vector<std::thread> workers;
    std::queue<std::function<void()>> q;
    std::mutex m;
    std::condition_variable cv;
    bool running = false;

    std::mutex done_m;
    std::condition_variable done_cv;
    size_t done_counter = 0;
};