#pragma once
#include "native_compatibility_identity.hpp"
#include "native_gameplay_facts.hpp"
#include "resource_download.hpp"
namespace mc {
// The expected receipt is independent reviewed metadata, not trusted merely
// because read from an arbitrary NFG or because a mod JAR is present.
struct NativeFactReceipt {
    NativeCompatibilityIdentity identity;
    uint32_t format=0,bytes=0;
    std::string source_sha256,sha1,sha512;
    bool valid()const{return identity.valid()&&(format>=1&&format<=4)&&bytes>0&&bytes<=native_fact_file_cap&&native_digest(source_sha256,64)&&native_digest(sha1,40)&&native_digest(sha512,128);}
};
bool encode_native_fact_receipt(const NativeFactReceipt&,std::string&);
bool decode_native_fact_receipt(std::string_view,NativeFactReceipt&);
bool native_fact_receipt_matches(const NativeFactReceipt&,const NativeFactReceipt&);
// CPU worker only, exact independent receipt and active audited identity.
// On any failure old facts are cleared, not retained as current compatibility.
// Local authorized development/reference import. Exact reviewed metadata is
// independent of both source and destination; no remote code or Java execution.
// Existing invalid files are preserved unless explicit repair is selected.
bool install_native_fact_file(const std::string& source,const std::string& managed_root,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,ResourceProgress&);
bool load_installed_native_facts(const std::string& managed_root,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,NativeGameplayFacts&,const std::atomic<bool>* cancel=nullptr,size_t resident_budget=native_fact_resident_cap);
bool load_native_fact_file(const std::string& path,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,NativeGameplayFacts& out,const std::atomic<bool>* cancel=nullptr,size_t resident_budget=native_fact_resident_cap);
}
