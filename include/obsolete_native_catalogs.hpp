#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace mc {
struct ObsoleteNativeCatalogs {unsigned count=0;uint64_t bytes=0;unsigned protected_count=0;uint64_t protected_bytes=0;};
// Reports only exactly shaped, complete versioned generated directories older
// than the currently validated native catalog. No legacy assets, partial or
// retained repair archives, source jars, or additional unidentified files.
ObsoleteNativeCatalogs inspect_obsolete_native_catalogs(const std::string& version_root,const std::vector<std::string>& projection_parents={},bool scope_known=true);
// Revalidate every receipt and exact file set after explicit confirmation.
// A failed validation refuses cleanup of that directory, never expands scope.
bool clear_obsolete_native_catalogs(const std::string& version_root,bool confirmed,ObsoleteNativeCatalogs& removed,const std::vector<std::string>& projection_parents={});
}
