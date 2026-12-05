#pragma once

#include <iosfwd>

// 由同一套驗證產生測試摘要與選用的 Decode 逐係數 CSV。
bool verify_kyber_ops(std::ostream& output, std::ostream* decode_csv = nullptr);
