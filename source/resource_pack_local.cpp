#include "resource_pack_local.hpp"
#include <algorithm>
#include <limits>
#include <zlib.h>
#ifdef __3DS__
#include <mbedtls/sha1.h>
#include <mbedtls/sha256.h>
#else
#include <openssl/evp.h>
#endif
namespace mc {
namespace {
bool hash_ok(const std::string& s){return s.size()==40&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});}
bool cancelled(const std::atomic<bool>* cancel){return cancel&&cancel->load(std::memory_order_relaxed);}
std::string hash_text(const unsigned char* bytes,size_t size){const char* hex="0123456789abcdef";std::string result;for(size_t i=0;i<size;++i){auto c=bytes[i];result+=hex[c>>4];result+=hex[c&15];}return result;}
bool archive_digests(const std::vector<uint8_t>& b,const std::string& expected,std::string& sha1,std::string& sha256,const std::atomic<bool>* cancel){
    if(cancelled(cancel))return false;
    unsigned char a[20]{},d[32]{};
#ifdef __3DS__
    mbedtls_sha1_context h1;mbedtls_sha256_context h2;mbedtls_sha1_init(&h1);mbedtls_sha256_init(&h2);
    bool ok=mbedtls_sha1_starts_ret(&h1)==0&&mbedtls_sha256_starts_ret(&h2,0)==0;
    for(size_t p=0;ok&&p<b.size();){if(cancelled(cancel)){ok=false;break;}size_t n=std::min<size_t>(64*1024,b.size()-p);ok=mbedtls_sha1_update_ret(&h1,b.data()+p,n)==0&&mbedtls_sha256_update_ret(&h2,b.data()+p,n)==0;p+=n;}
    ok=ok&&!cancelled(cancel)&&mbedtls_sha1_finish_ret(&h1,a)==0&&mbedtls_sha256_finish_ret(&h2,d)==0;mbedtls_sha1_free(&h1);mbedtls_sha256_free(&h2);
#else
    EVP_MD_CTX* h1=EVP_MD_CTX_new();EVP_MD_CTX* h2=EVP_MD_CTX_new();bool ok=h1&&h2&&EVP_DigestInit_ex(h1,EVP_sha1(),nullptr)==1&&EVP_DigestInit_ex(h2,EVP_sha256(),nullptr)==1;
    for(size_t p=0;ok&&p<b.size();){if(cancelled(cancel)){ok=false;break;}size_t n=std::min<size_t>(64*1024,b.size()-p);ok=EVP_DigestUpdate(h1,b.data()+p,n)==1&&EVP_DigestUpdate(h2,b.data()+p,n)==1;p+=n;}
    unsigned n1=0,n2=0;ok=ok&&!cancelled(cancel)&&EVP_DigestFinal_ex(h1,a,&n1)==1&&n1==20&&EVP_DigestFinal_ex(h2,d,&n2)==1&&n2==32;EVP_MD_CTX_free(h1);EVP_MD_CTX_free(h2);
#endif
    if(!ok||cancelled(cancel))return false;
    auto first=hash_text(a,sizeof a);if(!expected.empty()&&first!=expected)return false;sha1=std::move(first);sha256=hash_text(d,sizeof d);return true;
}
uint16_t u16(const std::vector<uint8_t>& b,size_t p){return uint16_t(b[p]|(uint16_t(b[p+1])<<8));}
uint32_t u32(const std::vector<uint8_t>& b,size_t p){return uint32_t(u16(b,p))|(uint32_t(u16(b,p+2))<<16);}
bool safe_name(const std::string& s){
    if(s.empty()||s.size()>240||s[0]=='/')return false;
    size_t start=0;
    for(size_t i=0;i<=s.size();++i){
        if(i==s.size()||s[i]=='/'){
            if(i==s.size()&&i==start&&i>0)return true; // directory only
            if(i==start||s.substr(start,i-start)=="."||s.substr(start,i-start)=="..")return false;
            start=i+1;
        }else if(!((s[i]>='a'&&s[i]<='z')||(s[i]>='0'&&s[i]<='9')||s[i]=='_'||s[i]=='-'||s[i]=='.'))return false;
    }return true;
}
bool ends(const std::string& s,const char* suffix){std::string_view a(s),b(suffix);return a.size()>=b.size()&&a.substr(a.size()-b.size())==b;}
bool supported(const std::string& s){
    if(s=="pack.mcmeta")return true;
    if(s.rfind("assets/",0)!=0)return false;
    auto split=s.find('/',7);if(split==s.npos||split==7)return false;
    auto path=s.substr(split+1);
    return path=="sounds.json"||(path.rfind("sounds/",0)==0&&ends(path,".ogg"))||
        (path.rfind("textures/",0)==0&&(ends(path,".png")||ends(path,".png.mcmeta")))||
        ((path.rfind("models/",0)==0||path.rfind("blockstates/",0)==0||path.rfind("items/",0)==0||path.rfind("font/",0)==0||path.rfind("particles/",0)==0||path.rfind("atlases/",0)==0)&&ends(path,".json"));
}
}
bool ResourcePackConsent::present(const ResourcePackOffer& o){
    clear();
    if(!o.session_generation||!hash_ok(o.sha1)||o.url.size()>2048||o.url.rfind("https://",0)!=0||
       std::any_of(o.url.begin(),o.url.end(),[](unsigned char c){return c<33||c>126;}))return false;
    offer_=o;pending_=true;return true;
}
bool ResourcePackConsent::decide(const std::array<uint8_t,16>& id,uint64_t generation,bool allow){
    if(!pending_||offer_.id!=id||offer_.session_generation!=generation)return false;
    pending_=false;approved_=allow;return true;
}
bool ResourcePackConsent::permits(const std::array<uint8_t,16>& id,uint64_t generation,const std::string& sha1)const{
    return approved_&&offer_.id==id&&offer_.session_generation==generation&&offer_.sha1==sha1;
}
bool LocalResourcePack::load(std::istream& in,const std::string& expected,bool authorized){return load(in,expected,authorized,nullptr);}
bool LocalResourcePack::load(std::istream& in,const std::string& expected,bool authorized,const std::atomic<bool>* cancel){
    clear();if(!authorized||cancelled(cancel)||(!expected.empty()&&!hash_ok(expected)))return false;
    std::vector<uint8_t> bytes;char chunk[4096];
    while(!cancelled(cancel)&&(in.read(chunk,sizeof(chunk))||in.gcount())){
        if(cancelled(cancel))return false;
        size_t n=size_t(in.gcount());if(n>archive_cap-bytes.size())return false;
        bytes.insert(bytes.end(),chunk,chunk+n);
    }
    std::string computed,strong;if(cancelled(cancel)||!in.eof()||in.bad()||bytes.size()<22||!archive_digests(bytes,expected,computed,strong,cancel))return false;
    // Ordinary ZIP comments and streaming data descriptors are supported;
    // multidisk and ZIP64 remain outside the bounded archive format.
    const size_t earliest=bytes.size()>65557?bytes.size()-65557:0;
    size_t end=bytes.size()-22;
    for(;;){
        if(cancelled(cancel))return false;
        if(u32(bytes,end)==0x06054b50&&u16(bytes,end+20)==bytes.size()-end-22)break;
        if(end==earliest)return false;
        --end;
    }
    if(u16(bytes,end+4)||u16(bytes,end+6))return false;
    size_t count=u16(bytes,end+10),off=u32(bytes,end+16),size=u32(bytes,end+12);
    if(!count||count>16384||u16(bytes,end+8)!=count||off>end||size!=end-off)return false;
    std::map<std::string,Entry,std::less<>> next;
    std::map<std::string,bool,std::less<>> names;
    std::vector<std::pair<size_t,size_t>> intervals;
    size_t pos=off,total=0,ignored=0;
    for(size_t i=0;i<count;++i){
        if(cancelled(cancel)||end-pos<46||u32(bytes,pos)!=0x02014b50)return false;
        uint16_t flags=u16(bytes,pos+8),method=u16(bytes,pos+10),nl=u16(bytes,pos+28),xl=u16(bytes,pos+30),cl=u16(bytes,pos+32);
        uint32_t crc=u32(bytes,pos+16),packed=u32(bytes,pos+20),raw=u32(bytes,pos+24),local=u32(bytes,pos+42);
        if(flags&~0x808|| (method!=0&&method!=8)||u16(bytes,pos+34)||raw>entry_cap||packed>archive_cap||
           (method==0&&packed!=raw)||raw>64u*1024u*1024u-total||size_t(nl)+xl+cl>end-pos-46)return false;
        total+=raw;
        std::string name(reinterpret_cast<const char*>(bytes.data()+pos+46),nl);
        const uint32_t mode=u32(bytes,pos+38)>>16;
        if(!safe_name(name)||!names.emplace(name,true).second||((mode&0170000)==0120000))return false;
        if(local>off||off-local<30||u32(bytes,local)!=0x04034b50||u16(bytes,local+6)!=flags||u16(bytes,local+8)!=method||
            u16(bytes,local+26)!=nl)return false;
        const bool descriptor=(flags&8)!=0;
        auto matches=[&](size_t field,uint32_t expected_value){
            const auto v=u32(bytes,local+field);return v==expected_value||(descriptor&&v==0);
        };
        if(!matches(14,crc)||!matches(18,packed)||!matches(22,raw))return false;
        const size_t data=size_t(local)+30+nl+u16(bytes,local+28);
        if(data>off||packed>off-data||!std::equal(name.begin(),name.end(),bytes.begin()+local+30))return false;
        size_t member_end=data+packed;
        if(descriptor){
            auto valid_at=[&](size_t at){
                return at<=off&&off-at>=12&&u32(bytes,at)==crc&&u32(bytes,at+4)==packed&&u32(bytes,at+8)==raw;
            };
            // Signed and unsigned 32-bit descriptors. Include descriptor in
            // the interval so it cannot overlap a different local member.
            if(off-member_end>=16&&u32(bytes,member_end)==0x08074b50&&valid_at(member_end+4))member_end+=16;
            else if(valid_at(member_end))member_end+=12;
            else return false;
        }
        intervals.emplace_back(local,member_end);if(name.back()=='/'&&(raw||packed))return false;
        if(supported(name))next.emplace(name,Entry{uint32_t(data),packed,raw,crc,method});
        else if(name.back()!='/'&&name!="pack.png")++ignored;
        pos+=46+size_t(nl)+xl+cl;
    }
    if(pos!=end||!next.count("pack.mcmeta"))return false;
    std::sort(intervals.begin(),intervals.end());
    for(size_t i=1;i<intervals.size();++i)if(intervals[i].first<intervals[i-1].second)return false;
    if(cancelled(cancel))return false;
    archive_.swap(bytes);entries_.swap(next);verified_sha1_=computed;verified_sha256_=std::move(strong);ignored_=ignored;return true;
}
std::vector<std::string> LocalResourcePack::paths()const{
    std::vector<std::string> result;result.reserve(entries_.size());for(const auto& row:entries_)result.push_back(row.first);return result;
}
bool LocalResourcePack::read_asset(const std::string& name,std::vector<uint8_t>& out,size_t cap)const{
    auto it=entries_.find(name);if(it==entries_.end())return false;
    const auto& e=it->second;if(e.size>cap||cap>entry_cap)return false;std::vector<uint8_t> result(e.size?e.size:1);
    const auto* src=archive_.data()+e.offset;
    if(e.method==0)std::copy(src,src+e.packed,result.begin());
    else{
        z_stream z{};z.next_in=const_cast<Bytef*>(src);z.avail_in=e.packed;z.next_out=result.data();z.avail_out=result.size();
        if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)return false;
        const int rc=inflate(&z,Z_FINISH);bool ok=rc==Z_STREAM_END&&z.total_in==e.packed&&z.total_out==e.size;inflateEnd(&z);
        if(!ok)return false;
    }
    if(crc32(0,result.data(),e.size)!=e.crc)return false;
    result.resize(e.size);out.swap(result);return true;
}
}
