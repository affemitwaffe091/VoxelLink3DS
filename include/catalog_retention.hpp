#pragma once
#include <set>
#include <string>
#include <vector>
namespace mc {
// Conservative read-only cleanup protection. A shaped prior derived pack
// receipt means the original base may still be needed; no runtime pack
// admission or compatibility claim is made from this metadata alone.
bool collect_layer_base_receipts(const std::vector<std::string>& parents,std::set<std::string>& hashes);
}
