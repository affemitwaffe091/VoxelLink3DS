#pragma once
#include "modrinth_store.hpp"
namespace mc {
// Local receipt proves downloaded bytes match reviewed Modrinth metadata, not
// an independently signed origin attestation or native Java executability.
struct StoreVerifiedReceipt {
    std::string project,version,game,loader,sha1,sha512,filename;
    uint32_t bytes=0;bool dependencies_known=false;
    std::vector<StoreDependency> dependencies;
};
bool read_store_receipt(const std::string& root,const std::string& filename,StoreVerifiedReceipt&);
bool verify_store_receipt(const std::string& root,const std::string& filename,StoreVerifiedReceipt&);
// Caller supplies metadata obtained through authorized reviewed TLS. Does not
// trust existing filenames, validates both exact hashes, writes once atomically.
bool record_store_receipt(const std::string& root,const StoreFile&,StoreKind);
}
