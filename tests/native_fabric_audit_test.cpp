#include "native_fabric_audit.hpp"
#include <cassert>
#include <filesystem>
int main(int argc,char** argv){
    using namespace mc;
    NativeFabricProfile profile{true,"1.21.1","0.16","0.2",{}};
    NativeFabricAudit r;
    NativeFabricAuditEntry a,b;a.metadata_valid=b.metadata_valid=true;
    a.metadata.id="fabric-api";a.metadata.version="0.2";a.metadata.nested_jars=1;
    b.metadata.id="sample_mod";b.metadata.version="1.0";
    b.metadata.requirements={{"minecraft",{"1.21.1"},false},{"fabricloader",{">=0.15"},false},{"missing_mod",{"*"},false},{"fabric-api",{"0.2"},false}};
    r.entries={a,b};assess_native_fabric_requirements(profile,r);
    assert(r.api_matches&&r.exact_conflicts==0&&r.unresolved==3);
    r.entries[1].metadata.requirements.push_back({"minecraft",{"1.21.1"},true});
    r.entries[1].metadata.requirements.push_back({"fabric-api",{"0.1"},false});
    assess_native_fabric_requirements(profile,r);assert(r.exact_conflicts==1&&r.unresolved==4);
    if(argc==2){
        NativeFabricAudit actual;ResourceProgress progress;
        assert(audit_native_fabric_profile(argv[1],profile,767,progress,actual));
        assert(actual.entries.size()==2&&actual.identity_complete&&actual.api_matches&&actual.identity.artifacts.size()==2);
        for(const auto& row:actual.entries)assert(row.metadata_valid&&!row.store_verified);
        assert(actual.unresolved==1&&actual.exact_conflicts==0);
        const auto unverified=std::string(argv[1])+"/modrinth-AbC123-DeF456.jar";
        std::filesystem::copy_file(std::string(argv[1])+"/sample_mod.jar",unverified,std::filesystem::copy_options::overwrite_existing);
        NativeFabricAudit unsafe;assert(audit_native_fabric_profile(argv[1],profile,767,progress,unsafe)&&!unsafe.identity_complete&&unsafe.entries.size()==3);
        assert(std::filesystem::remove(unverified));
        progress.cancel=true;NativeFabricAudit prior=actual;
        assert(!audit_native_fabric_profile(argv[1],profile,767,progress,actual)&&actual.identity==prior.identity);
    }
}
