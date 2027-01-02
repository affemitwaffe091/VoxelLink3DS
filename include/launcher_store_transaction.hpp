#pragma once
#include "mod_library.hpp"
#include <string>
#include <vector>
namespace mc {
// Durable marker recovery only. No package bytes deleted, no Java execution.
// A pending transaction records exact normalized archive names, prior presence
// and enablement before acquisition. Recovery restores prior markers and
// disables newly introduced files. New downloads/updates remain blocked if
// recovery cannot prove the exact journal or write every required marker.
bool begin_store_transaction(const std::string& root,const std::vector<LocalPackage>& before,
    const std::vector<std::string>& planned_names,const std::vector<std::string>& affected_projects);
bool recover_store_transaction(const std::string& root);
bool finish_store_transaction(const std::string& root);
}
