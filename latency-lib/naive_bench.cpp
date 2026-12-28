#include <iostream>
#include <chrono>
#include <vector>
#include <algorithm>
#include <cstdint>

template<typename T>
inline void do_not_optimize(T& value) {
    asm volatile("" : "+r"(value) : : "memory");
}


template<typename F>
std::vector<int64_t> measure(F&& fn, std::size_t iterations){
    std::vector<int64_t> samples;
    //samples.reserve(iterations);
    for (std::size_t i = 0; i<iterations; i++){
        auto t0 = std::chrono::steady_clock::now();
        fn();
        auto t1 = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
        samples.push_back(duration);

    }
    return samples;
}
int64_t percentile(std::vector<int64_t>& samples, double p)
{
    std::sort(samples.begin(), samples.end());
    auto index = static_cast<std::size_t>(p * (samples.size() - 1));
    return samples[index];
}

int main() {
    auto samples = measure([]{
        int64_t sum = 0;
        do_not_optimize(sum);
        for (int i = 0; i < 100; ++i){
            sum += i;
            do_not_optimize(sum);

        } 

       
        
    }, 1'000'000);
    std::cout << samples.size() << "\n";
    for (std::size_t i = 0; i< 10; i++){
        std::cout << samples[i] << "\n";
    }
    std::cout << "50th percentile: " << percentile(samples, 0.5) << "\n";
    std::cout << "90th percentile: " << percentile(samples, 0.9) << "\n";
    std::cout << "99th percentile: " << percentile(samples, 0.99) << "\n";
    std::cout << "99.9th percentile: " << percentile(samples, 0.999) << "\n";
    std::cout << "max: " << *std::max_element(samples.begin(), samples.end()) << "\n";
    return 0;
}