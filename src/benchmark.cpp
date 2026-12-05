#include "arithmetic.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>

namespace {

constexpr int batch_size = 8192;
constexpr int rounds = 20;
using Inputs = std::array<std::uint32_t, batch_size>;
using Clock = std::chrono::steady_clock;

void measure(int round, const char* group, const Inputs& inputs) {
    std::uint64_t checksum = 0;
    const auto start = Clock::now();
    for (const auto input : inputs) {
        checksum += toy::baseline(input);
    }
    const auto stop = Clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(stop - start);

    std::cout << round << ',' << group << ',' << inputs.size() << ','
              << elapsed.count() << ',' << checksum << '\n';
}

}  // namespace

int main() {
    
    // 大小整數輸入測試
    Inputs small{};
    Inputs large{};
    for (std::size_t i = 0; i < small.size(); ++i) {
        small[i] = static_cast<std::uint32_t>(i + 1);
        large[i] = small[i] + 1'000'000'000u;
    }

    std::cout << "round,group,count,total_ns,checksum\n";
    for (int round = 1; round <= rounds; ++round) {
        if (round % 2 == 1) {
            measure(round, "small", small);
            measure(round, "large", large);
        } else {
            measure(round, "large", large);
            measure(round, "small", small);
        }
    }
}
