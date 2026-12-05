#include "verification.hpp"

#include "kyber_ops.hpp"

#include <ostream>

namespace {

struct Example {
    std::uint16_t input;
    unsigned expected;
};

struct TestCounts {
    unsigned total = 0;
    unsigned failed = 0;

    void check(std::ostream& output, const char* operation, unsigned input,
               unsigned expected, unsigned actual) {
        ++total;
        if (expected != actual) {
            ++failed;
            output << operation << ": input=" << input << " expected=" << expected
                   << " actual=" << actual << '\n';
        }
    }

    void print(std::ostream& output, const char* label) const {
        output << label << "｜總數 " << total << "，成功 " << total - failed
               << "，失敗 " << failed << '\n';
    }
};

unsigned reference_decode(unsigned input) {
    // Decode 的連續區間僅在 833 至 2496 回傳 1。
    return input >= 833u && input <= 2496u;
}

unsigned reference_compress4(unsigned input) {
    // 將有理數化成商與餘數，再以兩倍餘數判斷是否要進位。
    constexpr unsigned scale = 16;
    const auto scaled = static_cast<std::uint32_t>(input) * scale;
    const auto quotient = scaled / KYBER_Q;
    const auto remainder = scaled % KYBER_Q;
    return (quotient + (2 * remainder >= KYBER_Q)) % scale;
}

}  // namespace

bool verify_kyber_ops(std::ostream& output, std::ostream* decode_csv) {
    constexpr Example decode_cases[] = {
        {0, 0}, {100, 0}, {832, 0}, {833, 1}, {1000, 1},
        {1665, 1}, {2496, 1}, {2497, 0}, {3300, 0}, {3328, 0},
    };
    constexpr Example compress_cases[] = {
        {0, 0}, {104, 0}, {105, 1}, {3121, 15}, {3224, 15}, {3225, 0}, {3328, 0},
    };

    TestCounts decode;
    TestCounts compress4;
    for (auto [input, expected] : decode_cases) {
        decode.check(output, "Decode boundary", input, expected, kyber_decode(input));
    }
    for (auto [input, expected] : compress_cases) {
        compress4.check(output, "Compress4 boundary", input, expected, kyber_compress4(input));
    }
    if (decode_csv) {
        *decode_csv << "coefficient,expected,actual,passed\n";
    }
    for (std::uint16_t input = 0; input <= KYBER_COEFFICIENT_MAX; ++input) {
        // 參考值落在合法輸出範圍，因此等價檢查也涵蓋輸出範圍。
        const auto expected = reference_decode(input);
        const auto actual = kyber_decode(input);
        decode.check(output, "Decode", input, expected, actual);
        if (decode_csv) {
            *decode_csv << input << ',' << expected << ',' << actual << ','
                        << (expected == actual ? "true" : "false") << '\n';
        }
        compress4.check(output, "Compress4", input, reference_compress4(input), kyber_compress4(input));
    }
    const TestCounts combined{decode.total + compress4.total, decode.failed + compress4.failed};
    decode.print(output, "Decode");
    compress4.print(output, "Compress4");
    combined.print(output, "算術測試合計");
    return combined.failed == 0;
}
