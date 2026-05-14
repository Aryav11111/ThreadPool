#include <iostream>
#include "../include/ThreadPool.hpp"

int main() {
    ThreadPool pool(4);

    auto f1 = pool.submit([] {
        return 25;
    });

    auto f2 = pool.submit([] {
        return 13;
    });

    for (int i = 0; i < 10; i++) {
        pool.submit([i] {
            std::cout << "Job " << i << " running\n";
        });
    }

    std::cout << "Result 1: " << f1.get() << "\n";
    std::cout << "Result 2: " << f2.get() << "\n";

    return 0;
}