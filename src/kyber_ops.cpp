#include "kyber_ops.hpp"

std::uint16_t kyber_decode(std::uint16_t t) {
    // t 是公開的測試係數。先乘以 2，再加上 Q / 2（1664）以實現就近取整。
    // 除以 Q 得到整數商，& 1 保留最低位元。
    // 在真正的實作中，被除數可能與秘密有關，部分硬體的除法耗時也會隨輸入改變。
    return static_cast<std::uint16_t>((((t << 1) + KYBER_Q / 2) / KYBER_Q) & 1);
}

std::uint8_t kyber_compress4(std::uint16_t u) {
    // poly_compress 的四位元算術模型。先乘以 16，再以同樣方式取整。
    // & 15 保留最低四位元，亦即對 16 取餘數。
    return static_cast<std::uint8_t>((((u << 4) + KYBER_Q / 2) / KYBER_Q) & 15);
}
