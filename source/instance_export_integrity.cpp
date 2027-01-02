#include "instance_export_integrity.hpp"
#include <algorithm>
#include <fstream>
#include <array>
#include <sys/stat.h>
#ifdef __3DS__
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
namespace mc { namespace {
constexpr uint64_t max_bytes=instance_transfer_cap;
bool relative_valid(const std::string& s){
    if(s.empty()||s.size()>512||s.front()=='/'||s.back()=='/'||s.find_first_of("\\:\t\r\n")!=s.npos)return false;
    size_t i=0;unsigned depth=0;
    while(i<s.size()){
        size_t end=s.find('/',i);if(end==s.npos)end=s.size();
        auto component=s.substr(i,end-i);
        if(component.empty()||component=="."||component==".."||component.size()>190||++depth>6)return false;
        for(unsigned char c:component)if(c<32||c==127)return false;
        i=end+1;
    }
    return true;
}
bool hash_string(const std::string& s){
    return s.size()==64&&s.find_first_not_of("0123456789abcdef")==s.npos;
}
bool parse_num(const std::string& s,uint64_t& n){
    n=0;if(s.empty())return false;
    for(char c:s){if(c<'0'||c>'9'||n>(UINT64_MAX-unsigned(c-'0'))/10)return false;n=n*10+unsigned(c-'0');}
    return true;
}
bool sha_file(const std::string& path,uint64_t size,std::string& out){
    std::ifstream in(path,std::ios::binary);if(!in)return false;
    std::array<unsigned char,8192> bytes{};unsigned char result[32];uint64_t total=0;
#ifdef __3DS__
    mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);bool ok=mbedtls_sha256_starts_ret(&ctx,0)==0;
    auto add=[&](size_t n){return mbedtls_sha256_update_ret(&ctx,bytes.data(),n)==0;};
#else
    EVP_MD_CTX* ctx=EVP_MD_CTX_new();bool ok=ctx&&EVP_DigestInit_ex(ctx,EVP_sha256(),nullptr)==1;
    auto add=[&](size_t n){return EVP_DigestUpdate(ctx,bytes.data(),n)==1;};
#endif
    while(ok&&in){
        in.read(reinterpret_cast<char*>(bytes.data()),bytes.size());auto n=size_t(in.gcount());
        if(n>size-total){ok=false;break;}total+=n;
        if(n&&!add(n)){ok=false;break;}
    }
    ok=ok&&in.eof()&&!in.bad()&&total==size;
#ifdef __3DS__
    ok=ok&&mbedtls_sha256_finish_ret(&ctx,result)==0;mbedtls_sha256_free(&ctx);
#else
    unsigned n=0;ok=ok&&EVP_DigestFinal_ex(ctx,result,&n)==1&&n==32;EVP_MD_CTX_free(ctx);
#endif
    if(!ok)return false;
    static constexpr char hex[]="0123456789abcdef";out.clear();out.reserve(64);
    for(auto byte:result){out.push_back(hex[byte>>4]);out.push_back(hex[byte&15]);}
    return true;
}
}
bool export_file_digests(const std::string& root,const std::vector<std::string>& files,const std::string& excluded,std::vector<ExportFileDigest>& out,bool hash){
    if(root.empty()||files.size()>512)return false;
    const auto prefix=root+"/";std::vector<ExportFileDigest> next;uint64_t total=0;
    for(const auto& path:files){
        if(path.rfind(prefix,0)!=0)return false;
        auto rel=path.substr(prefix.size());
        if(rel==excluded)continue;
        if(!relative_valid(rel))return false;
        struct stat st{};
#ifdef __3DS__
        if(stat(path.c_str(),&st)!=0)return false;
#else
        if(lstat(path.c_str(),&st)!=0)return false;
#endif
        if(!S_ISREG(st.st_mode)||st.st_size<0||uint64_t(st.st_size)>max_bytes-total)return false;
        ExportFileDigest row{std::move(rel),{},uint64_t(st.st_size)};
        total+=row.bytes;if(hash&&!sha_file(path,row.bytes,row.sha256))return false;
        next.push_back(std::move(row));
    }
    std::sort(next.begin(),next.end(),[](auto& a,auto& b){return a.relative<b.relative;});
    for(size_t i=1;i<next.size();++i)if(next[i-1].relative==next[i].relative)return false;
    out=std::move(next);return true;
}
bool encode_export_digest_rows(const std::vector<ExportFileDigest>& rows,std::string& out){
    if(rows.size()>512)return false;
    std::string next=std::to_string(rows.size())+"\n";uint64_t total=0;std::string prior;
    for(const auto& row:rows){
        if(!relative_valid(row.relative)||!hash_string(row.sha256)||row.bytes>max_bytes-total||(!prior.empty()&&row.relative<=prior))return false;
        total+=row.bytes;prior=row.relative;next+=row.sha256+"\t"+std::to_string(row.bytes)+"\t"+row.relative+"\n";
        if(next.size()>export_manifest_cap-512)return false;
    }
    next+="END\n";out=std::move(next);return true;
}
bool decode_export_digest_rows(std::istream& in,std::vector<ExportFileDigest>& out){
    std::string line,prior;uint64_t count=0,total=0;
    if(!std::getline(in,line)||!parse_num(line,count)||count>512)return false;
    std::vector<ExportFileDigest> next;next.reserve(size_t(count));
    for(uint64_t i=0;i<count;++i){
        if(!std::getline(in,line)||line.size()>650)return false;
        const auto first=line.find('\t'),second=line.find('\t',first==line.npos?first:first+1);
        if(first!=64||second==line.npos)return false;
        ExportFileDigest row{line.substr(second+1),line.substr(0,first),0};
        if(!parse_num(line.substr(first+1,second-first-1),row.bytes)||!hash_string(row.sha256)||!relative_valid(row.relative)||
           row.bytes>max_bytes-total||(!prior.empty()&&row.relative<=prior))return false;
        total+=row.bytes;prior=row.relative;next.push_back(std::move(row));
    }
    if(!std::getline(in,line)||line!="END"||in.peek()!=EOF)return false;
    out=std::move(next);return true;
}
bool match_export_file_digests(const std::vector<ExportFileDigest>& expected,const std::vector<ExportFileDigest>& observed,bool hash){
    if(expected.size()!=observed.size())return false;
    for(size_t i=0;i<expected.size();++i)
        if(expected[i].relative!=observed[i].relative||expected[i].bytes!=observed[i].bytes||(hash&&expected[i].sha256!=observed[i].sha256))return false;
    return true;
}
}
