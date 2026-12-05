#include "public_integer_add.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <random>

namespace {

constexpr unsigned iterations = 10000;
constexpr unsigned batches = 30;
constexpr unsigned warmup = 1000;
constexpr unsigned seed = 2025;

struct Sample {
    std::uint16_t input;
    std::uint32_t expected;
};

std::uint64_t run_batch(std::uint16_t input, unsigned count) {
    std::uint64_t sum = 0;
    for (unsigned index = 0; index < count; ++index) {
        sum += public_integer_add(input);
    }
    return sum;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "用法：timer_check CSV_PATH OPTIMIZATION\n";
        return 1;
    }

    std::array<Sample, 4> samples{{{12, 29}, {64, 81}, {256, 273}, {1024, 1041}}};
    for (const auto& sample : samples) {
        if (run_batch(sample.input, warmup) != std::uint64_t{sample.expected} * warmup) {
            std::cerr << "暖機加總錯誤，輸入：" << sample.input << '\n';
            return 1;
        }
    }

    std::ofstream csv(argv[1]);
    if (!csv) {
        std::cerr << "無法開啟 CSV：" << argv[1] << '\n';
        return 1;
    }
    csv.imbue(std::locale::classic());
    csv << "function,input,optimization,batch,iterations,total_ns,ns_per_call\n"
        << std::setprecision(std::numeric_limits<double>::max_digits10);

    using Clock = std::chrono::steady_clock;
    std::mt19937 random(seed);
    for (unsigned batch = 1; batch <= batches; ++batch) {
        std::shuffle(samples.begin(), samples.end(), random);
        for (const auto& sample : samples) {
            const auto start = Clock::now();
            const auto sum = run_batch(sample.input, iterations);
            const auto stop = Clock::now();

            // 在停錶後核對加總，讓被測運算結果影響可觀察的結束狀態。
            if (sum != std::uint64_t{sample.expected} * iterations) {
                std::cerr << "測量加總錯誤，輸入：" << sample.input << "，批次：" << batch << '\n';
                return 1;
            }
            const auto ns = std::chrono::duration<double, std::nano>(stop - start).count();
            csv << "public_integer_add," << sample.input << ',' << argv[2] << ',' << batch << ','
                << iterations << ',' << ns << ',' << ns / iterations << '\n';
        }
    }
    csv.close();
    if (!csv) {
        std::cerr << "無法完整寫入 CSV：" << argv[1] << '\n';
        return 1;
    }
    std::cout << "已寫入 " << batches * samples.size() << " 筆公開整數加法計時資料。\n";
}
