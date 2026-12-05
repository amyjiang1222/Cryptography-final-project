#include "kyber_ops.hpp"
#include "verification.hpp"

#include <charconv>
#include <fstream>
#include <iostream>
#include <locale>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

std::uint16_t read_input(std::string_view text) {
    if (!text.empty()) {
        std::uint16_t value{};
        const auto end = text.data() + text.size();
        const auto parsed = std::from_chars(text.data(), end, value);
        if (parsed.ec == std::errc{} && parsed.ptr == end && value <= KYBER_COEFFICIENT_MAX) {
            return value;
        }
    }
    throw std::invalid_argument("輸入係數必須是 0 至 3328 的整數。");
}

void explain() {
    std::cout << "KyberSlash1 Decode 是主要研究對象，KyberSlash2 Compress4 是延伸對象。\n"
              << "使用公開、已正規化的係數驗證兩個算術模型。\n";
}

void print_help() {
    explain();
    std::cout << "kyberslash                         互動選單\n"
              << "kyberslash --help                  說明\n"
              << "kyberslash --decode N              計算 Decode (0–3328)\n"
              << "kyberslash --compress4 N           計算 Compress4 (0–3328)\n"
              << "kyberslash --verify                驗證全部合法係數\n"
              << "kyberslash --verify --csv PATH     匯出 Decode 逐係數驗證結果\n";
}

int verify_to_csv(const char* path) {
    std::ofstream csv(path);
    if (!csv) {
        std::cerr << "無法開啟 CSV：" << path << '\n';
        return 1;
    }
    csv.imbue(std::locale::classic());
    const bool passed = verify_kyber_ops(std::cout, &csv);
    csv.close();
    if (!csv) {
        std::cerr << "無法完整寫入 CSV：" << path << '\n';
        return 1;
    }
    std::cout << "已寫入 Decode 驗證結果：" << path << '\n';
    return passed ? 0 : 1;
}

void print_operation(bool decode, std::uint16_t input) {
    std::cout << (decode ? "Decode" : "Compress4") << '(' << input << ") = "
              << (decode ? unsigned{kyber_decode(input)} : unsigned{kyber_compress4(input)}) << '\n';
}

bool read_menu_line(std::string& text) {
    if (!std::getline(std::cin, text)) {
        return false;
    }
    // Windows 傳給 WSL 的管線可能使用 CRLF。
    if (!text.empty() && text.back() == '\r') {
        text.pop_back();
    }
    return true;
}

int menu() {
    std::string choice;
    while (true) {
        std::cout << "\nKyberSlash 研究專案\n"
                  << "1 說明\n2 計算 Decode\n3 計算 Compress4\n4 功能測試\n"
                  << "0 離開\n選項：" << std::flush;
        if (!read_menu_line(choice) || choice == "0") {
            return 0;
        }
        try {
            if (choice == "1") {
                explain();
            } else if (choice == "2" || choice == "3") {
                std::cout << "係數 (0–3328)：" << std::flush;
                std::string input;
                if (!read_menu_line(input)) {
                    return 0;
                }
                print_operation(choice == "2", read_input(input));
            } else if (choice == "4") {
                if (!verify_kyber_ops(std::cout)) {
                    return 1;
                }
            } else {
                std::cerr << "請輸入 0–4。\n";
            }
        } catch (const std::invalid_argument& error) {
            std::cerr << "錯誤：" << error.what() << '\n';
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 1) {
            return menu();
        }
        const std::string_view command = argv[1];
        if (command == "--help" && argc == 2) {
            print_help();
        } else if ((command == "--decode" || command == "--compress4") && argc == 3) {
            print_operation(command == "--decode", read_input(argv[2]));
        } else if (command == "--verify" && argc == 2) {
            return verify_kyber_ops(std::cout) ? 0 : 1;
        } else if (command == "--verify" && argc == 4 && std::string_view(argv[2]) == "--csv") {
            return verify_to_csv(argv[3]);
        } else {
            throw std::invalid_argument("無效的命令或參數數量。請使用 --help。");
        }
        return 0;
    } catch (const std::invalid_argument& error) {
        std::cerr << "錯誤：" << error.what() << '\n';
        return 1;
    }
}
