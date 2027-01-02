#include "native_gameplay_facts.hpp"
#include "resource_download.hpp"
#include <fstream>
namespace mc {
bool NativeGameplayFacts::load_verified_file(const std::string& path,const NativeCompatibilityIdentity& id,std::string_view source,uint32_t size,std::string_view sha1,std::string_view sha512,size_t budget){
    clear();error_=NativeFactError::receipt;
    if(path.empty()||!size||size>native_fact_file_cap||!id.valid()||!native_digest(source,64)||!native_digest(sha1,40)||!native_digest(sha512,128))return false;
    const std::string h1(sha1),h512(sha512);
    const ResourceArtifact receipt{"native gameplay facts",nullptr,h1.c_str(),size,h512.c_str()};
    if(!verify_resource_file(path,receipt))return false;
    std::ifstream in(path,std::ios::binary);
    if(!in)return false;
    if(!load(in,id,source,budget))return false;
    in.close();
    if(!verify_resource_file(path,receipt)){clear();error_=NativeFactError::receipt;return false;}
    receipt_verified_=true;return true;
}
}
