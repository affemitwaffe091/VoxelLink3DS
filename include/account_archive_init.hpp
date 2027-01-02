#pragma once
#include <cstdint>
namespace mc::account {
// 0xc8a04554: FS archive not formatted (fresh title save).
// Ordinary launcher never reformats a damaged existing archive.
// Historical recovery actions are deliberately not available here.
constexpr bool may_initialize_archive(uint32_t result,bool create,bool /*historical_recovery*/){
    return create&&result==0xc8a04554u;
}
}
