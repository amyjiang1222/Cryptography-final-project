// 對照組：用「執行期才知道」的除數，強迫編譯器產生真正的除法指令。
// 不修改專案原本的 kyber_ops.cpp，也不是論文的原始函式。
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

// volatile：編譯器每次都必須從記憶體讀除數，不能換成乘法與位移。
volatile std::uint16_t runtime_divisor = 3329;

// noinline：避免被內嵌後又被最佳化掉。
__attribute__((noinline)) std::uint16_t decode_runtime_div(std::uint16_t t) {
    return static_cast<std::uint16_t>((((t << 1) + 1664) / runtime_divisor) & 1);
}

struct Sample {
    std::uint16_t input;
    std::uint32_t expected;
};

std::uint32_t reference(std::uint16_t t) { return t >= 833u && t <= 2496u; }

std::uint64_t run_batch(std::uint16_t input, unsigned count) {
    std::uint64_t sum = 0;
    for (unsigned i = 0; i < count; ++i) sum += decode_runtime_div(input);
    return sum;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 3 && argc != 4) {
        std::cerr << "用法：runtime_div_timing CSV_PATH OPTIMIZATION [SEED]\n";
        return 1;
    }
    const unsigned seed = argc == 4 ? static_cast<unsigned>(std::stoul(argv[3])) : default_seed;
    std::array<Sample, 4> samples{};
    const std::uint16_t inputs[4] = {832, 833, 2496, 2497};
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
            csv << "decode_runtime_div," << s.input << ',' << argv[2] << ',' << batch << ','
                << iterations << ',' << ns << ',' << ns / iterations << '\n';
        }
    }
    csv.close();
    std::cout << "已寫入 " << batches * samples.size() << " 筆 decode_runtime_div 計時資料。\n";
}
