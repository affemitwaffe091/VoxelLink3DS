#include "native_fact_install.hpp"
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstdio>
namespace mc {
namespace {
constexpr size_t receipt_cap=32u*1024u;
bool numeric(std::string_view s,uint32_t& out){
    if(s.empty()||(s.size()>1&&s.front()=='0'))return false;
    uint32_t n=0;for(char c:s){if(c<'0'||c>'9'||n>(UINT32_MAX-unsigned(c-'0'))/10)return false;n=n*10+unsigned(c-'0');}out=n;return true;
}
bool words(std::string_view& in,std::vector<std::string>& out,size_t count){
    const auto end=in.find('\n');if(end==in.npos)return false;
    auto line=in.substr(0,end);in.remove_prefix(end+1);out.clear();
    while(!line.empty()){
        const auto pos=line.find(' ');const auto n=pos==line.npos?line.size():pos;
        if(!n||out.size()>=count)return false;
        out.emplace_back(line.substr(0,n));if(pos==line.npos)break;
        line.remove_prefix(n+1);if(line.empty())return false;
    }
    return out.size()==count;
}
}
bool encode_native_fact_receipt(const NativeFactReceipt& r,std::string& out){
    if(!r.valid())return false;
    const auto& id=r.identity;
    std::string n="VNF1 "+std::to_string(r.format)+" "+std::to_string(r.bytes)+" "+r.source_sha256+" "+r.sha1+" "+r.sha512+"\n";
    n+=id.game_version+" "+std::to_string(id.protocol)+" "+id.fabric_loader+" "+id.fabric_api+" "+std::to_string(id.artifacts.size())+"\n";
    for(const auto& a:id.artifacts)n+=a.mod_id+" "+a.version+" "+std::to_string(a.size)+" "+a.sha1+" "+a.sha512+"\n";
    n+="END\n";if(n.size()>receipt_cap)return false;out=std::move(n);return true;
}
bool decode_native_fact_receipt(std::string_view in,NativeFactReceipt& out){
    if(in.empty()||in.size()>receipt_cap)return false;
    NativeFactReceipt n;std::vector<std::string> w;
    if(!words(in,w,6)||w[0]!="VNF1"||!numeric(w[1],n.format)||!numeric(w[2],n.bytes))return false;
    n.source_sha256=w[3];n.sha1=w[4];n.sha512=w[5];
    uint32_t count=0;if(!words(in,w,5)||!numeric(w[1],n.identity.protocol)||!numeric(w[4],count)||!count||count>native_artifact_cap)return false;
    n.identity.game_version=w[0];n.identity.fabric_loader=w[2];n.identity.fabric_api=w[3];
    for(uint32_t i=0;i<count;++i){
        NativeArtifactIdentity a;if(!words(in,w,5)||!numeric(w[2],a.size))return false;
        a.mod_id=w[0];a.version=w[1];a.sha1=w[3];a.sha512=w[4];n.identity.artifacts.push_back(std::move(a));
    }
    if(in!="END\n"||!n.valid())return false;
    out=std::move(n);return true;
}
bool native_fact_receipt_matches(const NativeFactReceipt& a,const NativeFactReceipt& b){
    return a.valid()&&b.valid()&&a.identity==b.identity&&a.format==b.format&&a.bytes==b.bytes&&a.source_sha256==b.source_sha256&&a.sha1==b.sha1&&a.sha512==b.sha512;
}
bool load_native_fact_file(const std::string& path,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,NativeGameplayFacts& out,const std::atomic<bool>* cancel,size_t resident_budget){
    out.clear();
    if(!expected.valid()||!(expected.identity==audited)||(cancel&&cancel->load()))return false;
    if(!out.load_verified_file(path,audited,expected.source_sha256,expected.bytes,expected.sha1,expected.sha512,resident_budget)||
       !out.receipt_verified()||out.format()!=expected.format||(cancel&&cancel->load())){out.clear();return false;}
    return true;
}
namespace {
int path_type(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    const int rc=stat(path.c_str(),&s);
#else
    const int rc=lstat(path.c_str(),&s);
#endif
    if(rc!=0)return errno==ENOENT?0:-1;
    return S_ISREG(s.st_mode)?1:S_ISDIR(s.st_mode)?2:-1;
}
bool read_receipt(const std::string& path,NativeFactReceipt& out){
    if(path_type(path)!=1)return false;
    std::ifstream in(path,std::ios::binary);if(!in)return false;
    std::string bytes;char chunk[1024];
    while(in){in.read(chunk,sizeof chunk);auto n=size_t(in.gcount());if(n>receipt_cap-bytes.size())return false;bytes.append(chunk,n);}
    return in.eof()&&!in.bad()&&decode_native_fact_receipt(bytes,out);
}
bool retain(const std::string& path){
    if(path_type(path)!=1)return false;
    for(unsigned i=1;i<=8;++i){const auto dest=path+".retained-"+std::to_string(i);if(path_type(dest)==0)return std::rename(path.c_str(),dest.c_str())==0;}
    return false;
}
FILE* create_stage(const std::string& path){
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    const int fd=open(path.c_str(),flags,0600);if(fd<0)return nullptr;
    auto* f=fdopen(fd,"wb");if(!f)close(fd);return f;
}
bool copy_stage(const std::string& source,const std::string& dest,uint32_t expected,ResourceProgress& progress){
    if(path_type(source)!=1||path_type(dest)!=0)return false;
    std::ifstream in(source,std::ios::binary);if(!in)return false;
    FILE* out=create_stage(dest);if(!out)return false;bool ok=true;uint32_t count=0;char bytes[8192];
    while(ok&&in){if(progress.cancel.load()){ok=false;break;}in.read(bytes,sizeof bytes);const auto n=size_t(in.gcount());
        if(n>expected-count||fwrite(bytes,1,n,out)!=n){ok=false;break;}count+=uint32_t(n);progress.bytes=count;
    }
    if(fflush(out)!=0)ok=false;
    if(fclose(out)!=0)ok=false;
    return ok&&in.eof()&&!in.bad()&&count==expected;
}
}
bool load_installed_native_facts(const std::string& root,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,NativeGameplayFacts& out,const std::atomic<bool>* cancel,size_t resident_budget){
    out.clear();NativeFactReceipt actual;
    if(path_type(root)!=2||!read_receipt(root+"/facts.vnf",actual)||!native_fact_receipt_matches(expected,actual))return false;
    return load_native_fact_file(root+"/facts.nfg",expected,audited,out,cancel,resident_budget);
}
bool install_native_fact_file(const std::string& source,const std::string& root,const NativeFactReceipt& expected,const NativeCompatibilityIdentity& audited,ResourceProgress& progress){
    progress.bytes=0;progress.total=expected.bytes;
    auto finish=[&](ResourceError error){progress.error=error;progress.state=progress.cancel.load()?ResourceState::cancelled:error==ResourceError::none?ResourceState::complete:ResourceState::failed;return error==ResourceError::none&&!progress.cancel.load();};
    NativeGameplayFacts checked;
    if(progress.cancel.load()||!expected.valid()||!(audited==expected.identity)||!load_native_fact_file(source,expected,audited,checked,&progress.cancel))return finish(ResourceError::integrity);
    checked.clear();
    const auto kind=path_type(root);if(kind!=2&&(kind!=0||mkdir(root.c_str(),0700)!=0))return finish(ResourceError::filesystem);
    const auto data=root+"/facts.nfg",receipt=root+"/facts.vnf",stage=data+".part",receipt_stage=receipt+".part";
    if(load_installed_native_facts(root,expected,audited,checked,&progress.cancel)){progress.bytes=expected.bytes;return finish(ResourceError::none);}
    checked.clear();
    auto exact_data=[&](const std::string& path){const ResourceArtifact spec{"native gameplay facts",nullptr,expected.sha1.c_str(),expected.bytes,expected.sha512.c_str()};return path_type(path)==1&&verify_resource_file(path,spec,&progress.cancel);};
    auto exact_receipt=[&](const std::string& path){NativeFactReceipt found;return read_receipt(path,found)&&native_fact_receipt_matches(expected,found);};
    auto permit=[&](const std::string& path,bool exact){const int t=path_type(path);return t==0||(t==1&&(exact||(!progress.cancel.load()&&progress.repair_invalid&&retain(path))));};
    const bool data_ok=exact_data(data),receipt_ok=exact_receipt(receipt);
    if(!permit(data,data_ok)||!permit(receipt,receipt_ok))return finish(ResourceError::existing_invalid);
    if(!data_ok){
        bool staged_ok=exact_data(stage);
        if(!permit(stage,staged_ok))return finish(ResourceError::existing_invalid);
        struct statvfs space{};
        if(!staged_ok&&statvfs(root.c_str(),&space)==0&&uint64_t(space.f_bavail)*space.f_frsize<uint64_t(expected.bytes)+32768)return finish(ResourceError::storage);
        if(!staged_ok&&(!copy_stage(source,stage,expected.bytes,progress)||!exact_data(stage)))return finish(ResourceError::integrity);
        if(progress.cancel.load()||path_type(data)!=0||std::rename(stage.c_str(),data.c_str())!=0)return finish(ResourceError::filesystem);
    }
    if(!receipt_ok){
        const bool staged_ok=exact_receipt(receipt_stage);
        if(!permit(receipt_stage,staged_ok))return finish(ResourceError::existing_invalid);
        if(!staged_ok){std::string bytes;if(!encode_native_fact_receipt(expected,bytes))return finish(ResourceError::integrity);
            FILE* f=create_stage(receipt_stage);if(!f)return finish(ResourceError::filesystem);
            bool ok=fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&fflush(f)==0;if(fclose(f)!=0)ok=false;
            if(!ok||!exact_receipt(receipt_stage))return finish(ResourceError::integrity);
        }
        if(progress.cancel.load()||path_type(receipt)!=0||std::rename(receipt_stage.c_str(),receipt.c_str())!=0)return finish(ResourceError::filesystem);
    }
    if(!load_installed_native_facts(root,expected,audited,checked,&progress.cancel))return finish(ResourceError::integrity);
    progress.bytes=expected.bytes;return finish(ResourceError::none);
}

}
