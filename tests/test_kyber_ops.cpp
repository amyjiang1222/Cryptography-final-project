#include "verification.hpp"

#include <iostream>

int main() {
    return verify_kyber_ops(std::cout) ? 0 : 1;
}
