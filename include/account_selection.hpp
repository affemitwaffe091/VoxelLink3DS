#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
namespace mc::account {
constexpr unsigned slot_count=3;
using AccountLabels=std::array<std::string,slot_count>;
constexpr size_t selector_v2_bytes=4+4+slot_count*17+4;
bool valid_account_label(std::string_view);
bool encode_account_selection(unsigned slot,const AccountLabels&,std::array<uint8_t,selector_v2_bytes>&);
bool decode_account_selection(const uint8_t*,size_t,unsigned& slot,AccountLabels&);
}
