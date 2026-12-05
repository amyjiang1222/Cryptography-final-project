#pragma once

#include <cstdint>

namespace toy {

// Return floor(input / 97) for any public uint32_t input.
std::uint32_t baseline(std::uint32_t input);
std::uint32_t alternative(std::uint32_t input);

}  // namespace toy
