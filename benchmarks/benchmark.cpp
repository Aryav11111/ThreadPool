#include <iostream>
#include <vector>
#include <chrono>
#include "../include/ThreadPool.hpp"

long long work(int n) {
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        sum += i % 7;
        sum *= 3;
        sum %= 1000000007;
    }
    return sum;
}

double run(int threads) {
    ThreadPool pool(threads);
    std::vector<std::future<long long>> results;

    int jobs = 100;
    int work_size = 5000000;

    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < jobs; i++) {
        results.push_back(pool.submit([work_size] {
            return work(work_size);
        }));
    }

    for (auto& f : results) {
        f.get();
    }

    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(end - start).count();
}

int main() {
    std::vector<int> thread_counts = {1, 2, 4, 8};
    double baseline = 0;

    for (int t : thread_counts) {
        double time = run(t);

        if (t == 1) baseline = time;

        std::cout << t << " threads: " << time
                  << " sec, speedup: " << baseline / time << "x\n";
    }
}