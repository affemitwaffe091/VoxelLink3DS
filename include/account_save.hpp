#pragma once
#include <cstddef>
#include "account_selection.hpp"
#include <string_view>
namespace mc::account {

// Private installed-title archive only. Caller must retire/join authentication
// worker before switching slots. No token bytes are returned by list_slots.
unsigned selected_slot();
bool selection_needs_confirmation();
AccountLabels slot_labels();
void remember_profile(std::string_view verified_name);
std::array<bool,slot_count> list_slots();
bool select_slot(unsigned slot,bool locally_confirmed,int& offset,bool& has_saved);
bool remove_slot(unsigned slot,bool locally_confirmed);
bool probe(int& offset);
void set_offset(int minutes);
bool saved();
bool failed();
bool forget();
bool read(char* buffer,size_t capacity,size_t& length);
void store(std::string_view value);
}
