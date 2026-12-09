#include "kyber_ops.hpp"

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
#include <string>

namespace {

constexpr unsigned iterations = 10000;
constexpr unsigned batches = 30;
constexpr unsigned warmup = 1000;
constexpr unsigned default_seed = 2025;

struct Sample {
    std::uint16_t input;
    std::uint32_t expected;  // 用整數商與餘數獨立算出，不呼叫被測函式
};

std::uint32_t reference(std::uint16_t input) {
    constexpr std::uint32_t scale = 16;
    const std::uint32_t scaled = std::uint32_t{input} * scale;
    const std::uint32_t quotient = scaled / KYBER_Q;
    const std::uint32_t remainder = scaled % KYBER_Q;
    return (quotient + (2 * remainder >= KYBER_Q)) % scale;
}

std::uint64_t run_batch(std::uint16_t input, unsigned count) {
    std::uint64_t sum = 0;
    for (unsigned i = 0; i < count; ++i) sum += kyber_compress4(input);
    return sum;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        std::cerr << "用法：kyber_compress_timing CSV_PATH OPTIMIZATION [SEED]\n";
        return 1;
    }
    const unsigned seed = argc == 4 ? static_cast<unsigned>(std::stoul(argv[3])) : default_seed;
    std::array<Sample, 4> samples{};
    const std::uint16_t inputs[4] = {104, 105, 3224, 3225};
    for (int i = 0; i < 4; ++i) samples[i] = {inputs[i], reference(inputs[i])};

    for (const auto& s : samples)
        if (run_batch(s.input, warmup) != std::uint64_t{s.expected} * warmup) {
            std::cerr << "暖機加總錯誤，輸入：" << s.input << '\n';
            return 1;
        }

    std::ofstream csv(argv[1]);
    if (!csv) { std::cerr << "無法開啟 CSV：" << argv[1] << '\n'; return 1; }
    csv.imbue(std::locale::classic());
    csv << "function,input,optimization,batch,iterations,total_ns,ns_per_call\n"
        << std::setprecision(std::numeric_limits<double>::max_digits10);

    using Clock = std::chrono::steady_clock;
    std::mt19937 random(seed);
    for (unsigned batch = 1; batch <= batches; ++batch) {
        std::shuffle(samples.begin(), samples.end(), random);
        for (const auto& s : samples) {
            const auto start = Clock::now();
            const auto sum = run_batch(s.input, iterations);
            const auto stop = Clock::now();
            if (sum != std::uint64_t{s.expected} * iterations) {
                std::cerr << "測量加總錯誤，輸入：" << s.input << "，批次：" << batch << '\n';
                return 1;
            }
            const auto ns = std::chrono::duration<double, std::nano>(stop - start).count();
            csv << "kyber_compress4," << s.input << ',' << argv[2] << ',' << batch << ','
                << iterations << ',' << ns << ',' << ns / iterations << '\n';
        }
    }
    csv.close();
    std::cout << "已寫入 " << batches * samples.size() << " 筆 kyber_compress4 計時資料。\n";
}
