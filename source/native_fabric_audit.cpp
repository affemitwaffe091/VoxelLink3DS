#include "native_fabric_audit.hpp"
#include "mod_library.hpp"
#include "store_receipt.hpp"
#include <algorithm>
#include <sys/stat.h>
namespace mc {
namespace {
bool jar(const std::string& s){return s.size()>4&&s.substr(s.size()-4)==".jar";}
bool exact_marker(const std::string& s,std::string& version){
    if(s=="*"){version.clear();return true;}
    const auto v=s.size()>1&&s.front()=='='?s.substr(1):s;
    if(!native_fabric_version_token(v,128)||v.find(".x")!=v.npos||v.find(".X")!=v.npos)return false;
    version=v;return true;
}
}
void assess_native_fabric_requirements(const NativeFabricProfile& profile,NativeFabricAudit& report){
    report.api_matches=false;report.unresolved=0;report.exact_conflicts=0;
    for(const auto& e:report.entries){
        if(!e.metadata_valid)continue;
        if(e.metadata.id=="fabric-api"&&e.metadata.version==profile.api_version)report.api_matches=true;
        if(e.metadata.nested_jars)++report.unresolved; // parent hash known; nested runtime facts still required
        for(const auto& req:e.metadata.requirements){
            std::string actual;
            if(req.id=="minecraft")actual=profile.target_game;
            else if(req.id=="fabricloader")actual=profile.loader_version;
            else{
                for(const auto& other:report.entries)if(other.metadata_valid&&other.metadata.id==req.id){actual=other.metadata.version;break;}
            }
            if(actual.empty()){if(!req.negative)++report.unresolved;continue;}
            bool matched=false,unknown=false;
            for(const auto& expression:req.versions){
                std::string version;if(!exact_marker(expression,version)){unknown=true;continue;}
                if(version.empty()||actual==version)matched=true;
            }
            if(req.negative){if(matched)++report.exact_conflicts;else if(unknown)++report.unresolved;}
            else if(!matched)++report.unresolved; // unequal text may still be semver-equivalent; no false rejection
        }
    }
}
bool audit_native_fabric_profile(const std::string& root,const NativeFabricProfile& profile,uint32_t protocol,ResourceProgress& progress,NativeFabricAudit& out,NativeFabricArchiveVisitor visitor,void* context){
    if(!profile.complete_selection()||!protocol||progress.cancel.load())return false;
    std::vector<LocalPackage> packages;if(!scan_packages(root,packages,false))return false;
    NativeFabricAudit n;n.identity={profile.target_game,profile.loader_version,profile.api_version,protocol,{}};
    uint64_t bytes=0;
    for(const auto& p:packages){
        if(progress.cancel.load())return false;
        if(!p.enabled){++n.disabled;continue;}
        if(!jar(p.filename)){
            if(p.kind!=PackageKind::resource)++n.non_fabric;
            continue;
        }
        struct stat st{};const auto path=root+"/"+p.filename;
#ifdef __3DS__
        const auto rc=stat(path.c_str(),&st);
#else
        const auto rc=lstat(path.c_str(),&st);
#endif
        NativeFabricAuditEntry row;row.filename=p.filename;
        if(rc!=0||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>native_mod_archive_cap||uint64_t(st.st_size)>512u*1024u*1024u-bytes)return false;
        bytes+=uint64_t(st.st_size);
        NativeModResourceArchive archive;StoreVerifiedReceipt receipt;
        const bool has_receipt=read_store_receipt(root,p.filename,receipt);
        // Existing invalid receipt must not silently become local trust.
        if(has_receipt){
            row.store_verified=archive.open(path,true,{receipt.bytes,receipt.sha1,receipt.sha512},progress);
            row.version_target_matches=receipt.game==profile.target_game&&receipt.loader=="fabric";
            if(!row.store_verified){n.entries.push_back(std::move(row));continue;}
        }else if(!p.store_project.empty()||p.store_receipt_present||!archive.open_local(path,true,progress)){n.entries.push_back(std::move(row));continue;}
        if(archive.fabric_metadata(row.metadata,&progress.cancel)){
            const auto* id=archive.identity();
            if(id){row.artifact={row.metadata.id,row.metadata.version,id->bytes,id->sha1,id->sha512};row.metadata_valid=row.artifact.valid();}
        }
        if(row.metadata_valid){
            if(visitor&&!visitor(context,row,archive,progress))return false;
            n.identity.artifacts.push_back(row.artifact);
        }
        n.entries.push_back(std::move(row));
    }
    if(progress.cancel.load())return false;
    std::sort(n.identity.artifacts.begin(),n.identity.artifacts.end(),[](const auto& a,const auto& b){return a.mod_id<b.mod_id;});
    assess_native_fabric_requirements(profile,n);
    n.identity_complete=n.identity.valid()&&n.identity.artifacts.size()==n.entries.size()&&n.non_fabric==0&&n.api_matches;
    out=std::move(n);return true;
}
}
