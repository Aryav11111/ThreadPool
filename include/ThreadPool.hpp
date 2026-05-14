#pragma once

#include <condition_variable>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <vector>

class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> jobs;

    std::mutex mtx;
    std::condition_variable cv;
    bool shutdown = false;

public:
    explicit ThreadPool(size_t numThreads) {
        if (numThreads == 0) {
            throw std::invalid_argument("ThreadPool must have at least one thread");
        }

        for (size_t i = 0; i < numThreads; i++) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> job;

                    {
                        std::unique_lock<std::mutex> lock(mtx);

                        cv.wait(lock, [this] {
                            return shutdown || !jobs.empty();
                        });

                        if (shutdown && jobs.empty()) {
                            return;
                        }

                        job = std::move(jobs.front());
                        jobs.pop();
                    }

                    job();
                }
            });
        }
    }

    template <typename Func>
    auto submit(Func f) -> std::future<decltype(f())> {
        using ReturnType = decltype(f());

        auto task = std::make_shared<std::packaged_task<ReturnType()>>(std::move(f));
        std::future<ReturnType> result = task->get_future();

        {
            std::lock_guard<std::mutex> lock(mtx);

            if (shutdown) {
                throw std::runtime_error("Cannot submit job after shutdown");
            }

            jobs.push([task] {
                (*task)();
            });
        }

        cv.notify_one();
        return result;
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            shutdown = true;
        }

        cv.notify_all();

        for (std::thread& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
};