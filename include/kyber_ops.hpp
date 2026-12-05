#pragma once

#include <cstdint>

constexpr int KYBER_Q = 3329;
constexpr int KYBER_N = 256;
constexpr std::uint16_t KYBER_COEFFICIENT_MAX = KYBER_Q - 1;

// 教學用算術模型。輸入必須是已正規化的公開係數，範圍為 0 至 3328。
std::uint16_t kyber_decode(std::uint16_t t);
std::uint8_t kyber_compress4(std::uint16_t u);
