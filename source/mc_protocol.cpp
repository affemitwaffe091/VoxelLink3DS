#include "mc_protocol.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <zlib.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <poll.h>
#include <chrono>
#include <sys/socket.h>
#include <unistd.h>
namespace mc {
namespace {
constexpr size_t buffer_limit=2*max_frame+16;
struct R {
    const uint8_t *d; size_t n,p=0;
    explicit R(const Bytes& b):d(b.data()),n(b.size()){}
    R(const uint8_t*a,size_t len):d(a),n(len){}
    size_t left()const{return n-p;}
    bool skip(size_t k){if(k>left())return false;p+=k;return true;}
    bool byte(uint8_t&v){if(!left())return false;v=d[p++];return true;}
    bool be(unsigned k,uint64_t&v){
        if(k>8||k>left())return false;
        v=0;for(unsigned i=0;i<k;i++)v=(v<<8)|d[p++];return true;
    }
    bool var(uint32_t& v){
        uint32_t x=0;for(unsigned i=0;i<5;i++){uint8_t b;if(!byte(b)||(i==4&&(b&0xf0)))return false;x|=uint32_t(b&127)<<(7*i);if(!(b&128)){v=x;return true;}}return false;
    }
    bool count(uint32_t& v,uint32_t cap){return var(v)&&v<=cap;}
    bool str(std::string& s,uint32_t limit=32767){uint32_t k;if(!count(k,limit)||k>left())return false;s.assign(reinterpret_cast<const char*>(d+p),k);p+=k;return true;}
    bool nbtstr(std::string& s){uint64_t k;if(!be(2,k)||k>left())return false;s.assign(reinterpret_cast<const char*>(d+p),size_t(k));p+=size_t(k);return true;}
    bool boolean(bool& val){uint8_t x;if(!byte(x)||x>1)return false;val=x!=0;return true;}
    bool done()const{return p==n;}
};
void be(Bytes& b,uint64_t v,unsigned k){for(unsigned i=k;i>0;--i)b.push_back(uint8_t(v>>(8*(i-1))));}
template<class T> void fp(Bytes& b,T v){static_assert(sizeof(T)==4||sizeof(T)==8,"float");if constexpr(sizeof(T)==4){uint32_t w=0;std::memcpy(&w,&v,4);be(b,w,4);}else{uint64_t w=0;std::memcpy(&w,&v,8);be(b,w,8);}}
bool nbt_payload(R& r,uint8_t t,unsigned depth,size_t& budget,int32_t* min_y=nullptr,int32_t* height=nullptr) {
    if(depth>32||!budget--)return false;
    if(t>=1&&t<=6){const unsigned sizes[]={0,1,2,4,8,4,8};return r.skip(sizes[t]);}
    uint64_t k=0;
    if(t==7||t==11||t==12){if(!r.be(4,k)||k>0x7fffffffu)return false;size_t width=t==7?1:t==11?4:8;return k<=r.left()/width&&r.skip(size_t(k)*width);}
    if(t==8){return r.be(2,k)&&r.skip(size_t(k));}
    if(t==9){uint8_t sub;if(!r.byte(sub)||!r.be(4,k)||k>budget||sub>12||(!sub&&k))return false;
        for(uint64_t i=0;i<k;i++)if(!nbt_payload(r,sub,depth+1,budget))return false;
        return true;
    }
    if(t==10){while(true){uint8_t sub;if(!r.byte(sub)||sub>12)return false;if(!sub)return true;std::string name;if(!r.nbtstr(name))return false;
        if(depth==0&&sub==3&&(name=="min_y"||name=="height")&&min_y&&height){
            uint64_t v;if(!r.be(4,v))return false;int32_t q;uint32_t w=uint32_t(v);std::memcpy(&q,&w,4);if(name=="min_y")*min_y=q;else *height=q;if(!budget--)return false;
        }else if(!nbt_payload(r,sub,depth+1,budget))return false;
    }}
    return false;
}
bool nbt(R&r,int32_t*min_y=nullptr,int32_t*height=nullptr){uint8_t tag;if(!r.byte(tag)||tag>12)return false;if(tag==0)return true;size_t budget=131072;return nbt_payload(r,tag,0,budget,min_y,height);}
bool valid_name(const std::string&s){if(s.empty()||s.size()>16)return false;for(unsigned char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return false;return true;}
bool local_host(const std::string&s){return s=="127.0.0.1"||s=="localhost";}
bool private_numeric_host(const std::string& s){
    in_addr a{};
    if(s.empty()||s.size()>15||inet_pton(AF_INET,s.c_str(),&a)!=1)return false;
    const uint32_t v=ntohl(a.s_addr);
    return (v>>24)==127||(v>>24)==10||(v>>20)==0xac1||(v>>16)==0xc0a8;
}
constexpr const char fixture_status[]="{\"version\":{\"name\":\"Synthetic 26.4.1 fixture\",\"protocol\":779},\"players\":{\"max\":1,\"online\":0},\"description\":{\"text\":\"Loopback test only\"}}";
bool palette(R&r,unsigned minbits,unsigned maxind,std::vector<uint32_t>* out){
    constexpr size_t count=4096;
    uint8_t bits;if(!r.byte(bits)||bits>31)return false;
    if(out)out->resize(count);
    if(!bits){
        uint32_t id;if(!r.count(id,0x7fffffff))return false;
        if(out)std::fill(out->begin(),out->end(),id);
        return true;
    }
    std::vector<uint32_t> lookup;
    if(bits<=maxind){bits=uint8_t(std::max<unsigned>(bits,minbits));uint32_t size;
        if(!r.count(size,1u<<bits)||!size)return false;
        lookup.resize(size);for(auto& x:lookup)if(!r.count(x,0x7fffffff))return false;
    }
    const size_t perword=64/bits, words=(count+perword-1)/perword;
    if(words>r.left()/8)return false;
    // A discarded direct palette has no table indexes to validate. For
    // indirect palettes still inspect every actual value for bounds.
    if(!out&&lookup.empty())return r.skip(words*8);
    const uint64_t mask=(uint64_t(1)<<bits)-1;
    size_t pos=0;for(size_t i=0;i<words;i++){uint64_t w;if(!r.be(8,w))return false;
        for(size_t j=0;j<perword&&pos<count;j++,pos++){
            uint32_t v=uint32_t((w>>(j*bits))&mask);
            if(!lookup.empty()){if(v>=lookup.size())return false;v=lookup[v];}
            if(out)(*out)[pos]=v;
        }
    }
    return true;
}
bool decode_body(const uint8_t* d,size_t n,int threshold,uint32_t&id,Bytes&payload){
    R r(d,n); Bytes inflated;
    if(threshold>=0){
        uint32_t size;if(!r.count(size,max_frame))return false;
        if(size){
            if(size<uint32_t(threshold)||!r.left())return false;
            inflated.resize(size);
            z_stream z{};z.next_in=const_cast<Bytef*>(r.d+r.p);z.avail_in=uInt(r.left());z.next_out=inflated.data();z.avail_out=uInt(size);
            if(inflateInit(&z)!=Z_OK)return false;
            int rc=inflate(&z,Z_FINISH);bool exact=rc==Z_STREAM_END&&z.total_out==size&&z.avail_in==0;inflateEnd(&z);
            if(!exact)return false;
            r=R(inflated);
        }else if(r.left()>=size_t(threshold))return false;
    }
    if(!r.count(id,0x7fffffff))return false;
    payload.assign(r.d+r.p,r.d+r.n);return true;
}
}
bool Protocol::fail(const char*msg){phase_=State::failed;error_=msg;tx_.clear();
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    crypto_=Crypto779{};encrypted_=false;
#endif
    return false;}
void Protocol::close(){phase_=State::closed;rx_.clear();tx_.clear();
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    crypto_=Crypto779{};encrypted_=false;
#endif
}
bool Protocol::queue(uint32_t id,const Bytes& payload){
    if(id>0x7fffffff||payload.size()>max_frame-5)return fail("send size");
    Bytes body;put_var(body,id);body.insert(body.end(),payload.begin(),payload.end());
    Bytes wire;
    if(threshold_>=0){
        if(body.size()>=size_t(threshold_)){
            put_var(wire,uint32_t(body.size()));
            uLongf cap=compressBound(uLong(body.size()));
            size_t prefix=wire.size();wire.resize(prefix+cap);
            if(compress2(wire.data()+prefix,&cap,body.data(),uLong(body.size()),Z_DEFAULT_COMPRESSION)!=Z_OK)return fail("compression");
            wire.resize(prefix+cap);
        }else{wire.push_back(0);wire.insert(wire.end(),body.begin(),body.end());}
    }else wire=std::move(body);
    if(wire.empty()||wire.size()>max_frame||tx_.size()+wire.size()+5>buffer_limit)return fail("send limit");
    Bytes encoded;put_var(encoded,uint32_t(wire.size()));encoded.insert(encoded.end(),wire.begin(),wire.end());
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    if(encrypted_&&!crypto_.encrypt(encoded))return fail("transport encrypt");
#endif
    tx_.insert(tx_.end(),encoded.begin(),encoded.end());return true;
}
bool Protocol::begin_status(const std::string& host,uint16_t port){
    if(phase_!=State::idle||!port)return false;
    auto b=status_handshake(protocol_version,host,port);
    if(b.empty())return fail("invalid host");
    tx_=std::move(b);endpoint_host_=host;endpoint_port_=port;phase_=State::status;return true;
}
bool Protocol::begin_local_login(const std::string& host,uint16_t port,const std::string& name,const std::array<uint8_t,16>&uuid){
    if(phase_!=State::idle||!local_host(host)||!port||!valid_name(name))return fail("local fixture login only; approved online auth required");
    return begin_fixture_wire(host,port,name,uuid);
}
bool Protocol::verified_fixture() const {
    return phase_==State::status_done&&endpoint_port_&&private_numeric_host(endpoint_host_)&&status_==fixture_status;
}
bool Protocol::begin_fixture_login(const Protocol& status){
    if(phase_!=State::idle||!status.verified_fixture())return fail("explicit verified synthetic fixture required");
    std::array<uint8_t,16> id{};id[15]=1;
    return begin_fixture_wire(status.endpoint_host_,status.endpoint_port_,"VoxelFixture",id);
}
bool Protocol::begin_fixture_wire(const std::string& host,uint16_t port,const std::string& name,const std::array<uint8_t,16>& uuid){
    endpoint_host_=host;endpoint_port_=port;fixture_session_=true;fixture_username_=name;fixture_uuid_=uuid;
    Bytes b;put_var(b,protocol_version);if(!put_string(b,host,255))return false;be(b,port,2);put_var(b,2);
    phase_=State::login;if(!queue(0,b))return false;b.clear();put_string(b,name,16);b.insert(b.end(),uuid.begin(),uuid.end());return queue(0,b);
}
Bytes Protocol::take_outbound(){Bytes out;out.swap(tx_);return out;}
bool Protocol::feed(const uint8_t* data,size_t n){size_t processed=0;return feed_bounded(data,n,size_t(-1),processed);}
bool Protocol::feed_bounded(const uint8_t* data,size_t n,size_t packet_budget,size_t& processed,bool yield_after_chunk){
    processed=0;
    if((n&&!data)||phase_==State::failed||phase_==State::closed||phase_==State::idle)return false;
    if(n>buffer_limit-rx_.size())return fail("receive limit");
    if(n){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        if(encrypted_){Bytes plain(data,data+n);if(!crypto_.decrypt(plain))return fail("transport decrypt");rx_.insert(rx_.end(),plain.begin(),plain.end());}
        else
#endif
        rx_.insert(rx_.end(),data,data+n);
    }
    size_t pos=0;
    while(pos<rx_.size()&&processed<packet_budget){
        size_t body=pos;uint32_t len;Read rr=get_var(rx_,body,len);
        if(rr==Read::incomplete)break;
        if(rr!=Read::ok||!len||len>max_frame)return fail("invalid frame size");
        if(len>rx_.size()-body)break;
        uint32_t id;Bytes payload;
        if(!decode_body(rx_.data()+body,len,threshold_,id,payload))return fail("invalid packet/compression");
        pos=body+len;
        #ifdef VOXELLINK_TRANSPORT_CRYPTO
        const bool before=encrypted_;
#endif
        const bool chunk=phase_==State::play&&id==47;
        if(!handle(id,payload))return false;
        ++processed;
#ifdef VOXELLINK_TRANSPORT_CRYPTO
        if(!before&&encrypted_&&pos<rx_.size()){
            Bytes plain(rx_.begin()+pos,rx_.end());if(!crypto_.decrypt(plain))return fail("transport decrypt transition");
            std::copy(plain.begin(),plain.end(),rx_.begin()+pos);
        }
#endif
        if(yield_after_chunk&&chunk)break;
    }
    if(pos)rx_.erase(rx_.begin(),rx_.begin()+pos);
    return true;
}
bool Protocol::apply_options(uint8_t options){
    #ifdef VOXELLINK_TRANSPORT_CRYPTO
    if(options&~3u)return fail("unsupported login option");
    if(options&1){if(!crypto_.ready()||encrypted_)return fail("missing or duplicate encryption setup");encrypted_=true;}
#else
    if(options&~2u)return fail("encryption/authentication or unsupported login option");
#endif
    if(options&2){if(pending_threshold_<0)return fail("missing compression setup");threshold_=pending_threshold_;pending_threshold_=-1;}
    return true;
}
bool Protocol::config_hello(){
    Bytes info;put_string(info,"en_us",16);info.push_back(8);put_var(info,0);info.push_back(1);info.push_back(0x7f);put_var(info,1);info.push_back(1);info.push_back(0);put_var(info,2);
    if(!queue(0,info))return false;
    Bytes brand;put_string(brand,"minecraft:brand",128);put_string(brand,"VoxelLink3DS",128);
    if(!queue(2,brand))return false;
    Bytes mods;put_string(mods,"minecraft:mod_list",128);put_var(mods,0);return queue(2,mods);
}
bool Protocol::decode_registry(const Bytes& b){
    R r(b);std::string registry;uint32_t count;
    if(!r.str(registry,512)||!r.count(count,65536))return false;
    std::vector<std::string> names;names.reserve(count);
    std::vector<Dimension> dims;if(registry=="minecraft:dimension_type")dims.reserve(count);
    for(uint32_t i=0;i<count;i++){std::string key;bool data;if(!r.str(key,512)||!r.boolean(data))return false;names.push_back(std::move(key));
        Dimension d;if(data&&!nbt(r,&d.min_y,&d.height))return false;
        if(registry=="minecraft:dimension_type")dims.push_back(d);}
    if(!r.done())return false;
    if(validate_registry&&!validate_registry(registry,names))return false;
    if(registry=="minecraft:dimension_type")dimensions_=std::move(dims);
    if(on_registry)on_registry(registry,names);
    return true;
}
bool Protocol::decode_join(const Bytes& b){
    R r(b);uint64_t value;bool flag;uint32_t count;std::string name;
    if(!r.be(4,value)||!r.boolean(flag)||!r.count(count,1024))return false;
    for(uint32_t i=0;i<count;i++)if(!r.str(name,512))return false;
    uint32_t radius;
    if(!r.count(count,0x7fffffff)||!r.count(radius,0x7fffffff)||!r.count(count,0x7fffffff))return false;
    for(int i=0;i<3;i++)if(!r.boolean(flag))return false;
    uint32_t dim;if(!r.count(dim,65535)||dim>=dimensions_.size()||!r.str(name,512))return false;
    Dimension d=dimensions_[dim];
    if(d.min_y%16||d.height<=0||d.height%16||d.height>1024||d.min_y<-4096||d.min_y>4096)return false;
    // Remaining CommonPlayerSpawnInfo fields 779: game type, previous optional VarInt,
    // flat flag, optional death location, portal cooldown, sea level, online/secure-chat flags.
    if(!r.count(count,4)||!r.count(count,5)||!r.boolean(flag)||!r.boolean(flag))return false;
    if(flag&&(!r.str(name,512)||!r.skip(8)))return false;
    bool online,secure;
    if(!r.var(count)||!r.var(count)||!r.boolean(online)||!r.boolean(secure)||!r.done()||online||secure)return false;
    active_dimension_=d;advertised_radius_=radius;joined_=true;return true;
}
namespace {
int32_t signed_field(uint64_t value,unsigned width){
    const uint64_t mask=(uint64_t(1)<<width)-1;
    value&=mask;
    return value&(uint64_t(1)<<(width-1))?int32_t(int64_t(value)-int64_t(uint64_t(1)<<width)):int32_t(value);
}
bool varlong(R&r,uint64_t& v){
    v=0;
    for(unsigned i=0;i<10;i++){uint8_t b;if(!r.byte(b)||(i==9&&(b&0xfe)))return false;v|=uint64_t(b&127)<<(7*i);if(!(b&128))return true;}
    return false;
}
}
bool Protocol::decode_updates(uint32_t id,const Bytes& b){
    if(!joined_)return false;
    R r(b);uint64_t packed;uint32_t count;
    if(id==39){
        uint64_t x,z;if(!r.be(4,z)||!r.be(4,x)||!r.done())return false;
        int32_t sx;int32_t sz;uint32_t xx=uint32_t(x),zz=uint32_t(z);std::memcpy(&sx,&xx,4);std::memcpy(&sz,&zz,4);
        if(sx<-1875000||sx>1875000||sz<-1875000||sz>1875000)return false;
        if(on_forget)on_forget(sx,sz);
        return true;
    }
    if(!r.be(8,packed))return false;
    auto valid=[&](int32_t x,int32_t y,int32_t z){return x>=-30000000&&x<=30000000&&z>=-30000000&&z<=30000000&&y>=active_dimension_.min_y&&y<active_dimension_.min_y+active_dimension_.height;};
    if(id==9){
        int32_t x=signed_field(packed>>38,26),y=signed_field(packed,12),z=signed_field(packed>>12,26);
        if(!valid(x,y,z)||!r.count(count,0x7fffffff)||!r.done())return false;
        if(on_block)on_block(x,y,z,count);
        return true;
    }
    // Section position packs signed X/Z/Y into 22/22/20 bits; update low 12 bits are local X/Z/Y.
    int32_t sx=signed_field(packed>>42,22),sz=signed_field(packed>>20,22),sy=signed_field(packed,20);
    if(!r.count(count,4096)||!count||sx<-1875000||sx>1875000||sz<-1875000||sz>1875000||sy<active_dimension_.min_y/16||sy>=(active_dimension_.min_y+active_dimension_.height)/16)return false;
    struct Update{int32_t x,y,z;uint32_t state;};std::vector<Update> updates;updates.reserve(count);
    for(uint32_t i=0;i<count;i++){uint64_t v;if(!varlong(r,v)||(v>>12)>0x7fffffff)return false;Update u{sx*16+int32_t((v>>8)&15),sy*16+int32_t(v&15),sz*16+int32_t((v>>4)&15),uint32_t(v>>12)};if(!valid(u.x,u.y,u.z))return false;updates.push_back(u);}
    if(!r.done())return false;
    if(on_block)for(auto u:updates)on_block(u.x,u.y,u.z,u.state);
    return true;
}
bool Protocol::decode_respawn(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t dim,n;std::string name;bool flag;
    if(!r.count(dim,65535)||dim>=dimensions_.size()||!r.str(name,512))return false;
    Dimension d=dimensions_[dim];
    if(d.min_y%16||d.height<=0||d.height%16||d.height>1024||d.min_y<-4096||d.min_y>4096)return false;
    if(!r.count(n,4)||!r.count(n,5)||!r.boolean(flag)||!r.boolean(flag))return false;
    if(flag&&(!r.str(name,512)||!r.skip(8)))return false;
    uint8_t keep;if(!r.var(n)||!r.var(n)||!r.byte(keep)||keep!=0||!r.done())return false;
    // Only no-retained-player-data transitions are implemented. Require a new teleport before movement.
    if(on_world_reset)on_world_reset(false);
    active_dimension_=d;return true;
}
// Bit masks are byte arrays in 779, with low-order bit first. Validate
// section range, disjoint empty/data masks and exact 2048-byte arrays.
static bool light_data(R& r,size_t sections){
    uint32_t n=0,k=0;uint8_t v=0;
    std::array<std::vector<uint8_t>,4> masks;
    for(auto& mask:masks){
        if(!r.count(n,uint32_t((sections+7)/8)))return false;
        mask.resize(n);
        for(size_t i=0;i<n;++i){if(!r.byte(v))return false;
            if(i*8+8>sections&&(v>>(sections-i*8)))return false;
            mask[i]=v;
        }
    }
    for(size_t i=0;i<2;++i){
        size_t expected=0;
        for(size_t j=0;j<masks[i].size();++j){
            v=masks[i][j];if(j<masks[i+2].size()&&(v&masks[i+2][j]))return false;
            while(v){++expected;v=uint8_t(v&(v-1));}
        }
        if(!r.count(k,uint32_t(sections))||k!=expected)return false;
        for(uint32_t j=0;j<k;++j)if(!r.count(n,2048)||n!=2048||!r.skip(n))return false;
    }
    return true;
}
bool Protocol::decode_light_update(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint32_t x,z;
    if(!r.var(x)||!r.var(z)||!light_data(r,size_t(active_dimension_.height/16)+2)||!r.done())return false;
    ++light_updates_;return true;
}
bool Protocol::decode_chunk(const Bytes& b){
    if(!joined_)return false;
    R r(b);uint64_t vx,vz;uint32_t k,n;
    if(!r.be(4,vx)||!r.be(4,vz)||!r.count(k,256))return false;
    for(uint32_t i=0;i<k;i++){if(!r.count(n,255)||!r.count(n,256)||!r.skip(size_t(n)*8))return false;}
    if(!r.count(n,max_frame)||n>r.left())return false;
    R sections(r.d+r.p,n);r.skip(n);
    const size_t num_sections=size_t(active_dimension_.height/16);
    std::vector<std::vector<uint32_t>> states(num_sections);
    for(size_t i=0;i<num_sections;i++){uint64_t blocks,fluid;if(!sections.be(2,blocks)||blocks>4096||!sections.be(2,fluid)||fluid>4096||!palette(sections,4,8,&states[i])||!palette(sections,1,8,nullptr))return false;}
    if(!sections.done()||!r.count(k,16384))return false;
    for(uint32_t i=0;i<k;i++)if(!r.skip(3)||!r.count(n,0x7fffffff)||!nbt(r))return false;
    if(!light_data(r,num_sections+2))return false;
    if(!r.done())return false;
    int32_t x,z;uint32_t xbits=uint32_t(vx),zbits=uint32_t(vz);std::memcpy(&x,&xbits,4);std::memcpy(&z,&zbits,4);
    if(x<-1875000||x>1875000||z<-1875000||z>1875000)return false;
    for(size_t i=0;i<num_sections;i++)if(on_section)on_section(x,active_dimension_.min_y/16+int32_t(i),z,states[i].data(),4096);
    sections_received_+=num_sections;
    if(on_column)on_column(x,z,num_sections);
    return true;
}
bool Protocol::set_chunk_batch_rate(float rate){
    if(!std::isfinite(rate)||rate<0.25f||rate>4.0f)return false;
    chunk_batch_rate_=rate;return true;
}
bool Protocol::handle(uint32_t id,const Bytes& b){
    State entered=phase_;
    R r(b);
    if(phase_==State::status){
        if(id!=0||!r.str(status_,max_frame)||!r.done())return fail("bad status response");
        phase_=State::status_done;
    }else if(phase_==State::login){
        if(id==0)return fail("server disconnected in login");
        if(id==1){
#ifdef VOXELLINK_TRANSPORT_CRYPTO
            uint64_t salt;std::string server_id;uint32_t k;bool auth;
            if(crypto_.ready()||!r.be(8,salt)||!r.str(server_id,64)||!r.count(k,512)||k>r.left())return fail("invalid key challenge");
            Bytes key(r.d+r.p,r.d+r.p+k);r.skip(k);
            if(!r.boolean(auth)||!r.done())return fail("invalid key challenge");
            // Only explicit controlled synthetic fixture sessions can reach this branch today.
            if(auth)return fail("approved online session authorization required");
            if(server_id!="fixture")return fail("synthetic fixture key identity required");
            KeyResponse779 response;
            if(!crypto_.prepare(key,server_id,fixture_username_,salt,false,response))return fail("key exchange failed");
            Bytes out;put_var(out,uint32_t(response.public_key_der.size()));out.insert(out.end(),response.public_key_der.begin(),response.public_key_der.end());out.insert(out.end(),response.integrity.begin(),response.integrity.end());
            if(!queue(1,out))return false;
#else
            return fail("online encryption requires approved auth provider");
#endif
        }
        else if(id==3){uint32_t n;if(!r.count(n,max_frame)||!r.done())return fail("invalid compression setup");pending_threshold_=int(n);}
        else if(id==6){uint8_t opt;if(!r.byte(opt)||!r.done())return fail("unsupported login option");if(!queue(5,{})||!apply_options(opt))return false;}
        else if(id==2){
            uint32_t n;std::string name,a;bool sign;uint8_t opt;
            if(r.left()<16||!std::equal(fixture_uuid_.begin(),fixture_uuid_.end(),r.d+r.p)||!r.skip(16)||!r.str(name,16)||name!=fixture_username_||!r.count(n,64))return fail("unexpected fixture profile");
            for(uint32_t i=0;i<n;i++)if(!r.str(a,32767)||!r.str(a,32767)||!r.boolean(sign)||(sign&&!r.str(a,32767)))return fail("invalid profile properties");
            if(!r.skip(16)||!r.byte(opt)||!r.done())return fail("unsupported login profile/options");
            if(!queue(3,{})||!apply_options(opt))return false;
            phase_=State::config;if(!config_hello())return false;
        }else if(id==4){uint32_t tid;std::string channel;if(!r.count(tid,0x7fffffff)||!r.str(channel,512))return fail("bad query");Bytes out;put_var(out,tid);out.push_back(0);if(!queue(2,out))return false;}
        else if(id==5){std::string key;if(!r.str(key,512)||!r.done())return fail("bad cookie");Bytes out;put_string(out,key,512);out.push_back(0);if(!queue(4,out))return false;}
        else return fail("unknown login packet");
    }else if(phase_==State::config){
        if(id==2)return fail("server disconnected in configuration");
        if(id==3){if(!b.empty()||!queue(3,{}))return fail("bad finish config");phase_=State::play;}
        else if(id==4||id==5){if(b.size()!=(id==4?8u:4u)||!queue(id,b))return fail("bad config keepalive/ping");}
        else if(id==7){if(!decode_registry(b))return fail("invalid registry data");}
        else if(id==15){uint32_t n;std::string s;if(!r.count(n,4096))return fail("bad known packs");for(uint32_t i=0;i<n;i++)for(int j=0;j<3;j++)if(!r.str(s,512))return fail("bad known pack");if(!r.done()||!queue(7,Bytes{0}))return fail("bad known packs");}
        else if(id==0){std::string key;if(!r.str(key,512)||!r.done())return fail("bad cookie");Bytes out;put_string(out,key,512);out.push_back(0);if(!queue(1,out))return false;}
        else if(id==9||id==12||id==20)return fail("resource pack, transfer or conduct approval unsupported");
    }else if(phase_==State::play){
        if(id==33)return fail("server disconnected in play");
        if(id==46||id==63){if(b.size()!=(id==46?8u:4u)||!queue(id==46?28:45,b))return fail("bad play keepalive/ping");}
        else if(id==12){uint32_t n;if(!r.count(n,4096)||!r.done())return fail("bad batch size");Bytes out;fp(out,chunk_batch_rate_);if(!queue(11,out))return false;}
        else if(id==51){if(!decode_join(b))return fail("invalid join/dimension");}
        else if(id==47){if(!decode_chunk(b))return fail("invalid chunk");}
        else if(id==50){if(!decode_light_update(b))return fail("invalid light update");}
        else if(id==9||id==39||id==87){if(!decode_updates(id,b))return fail("invalid world update");}
        else if(id==85){if(!decode_respawn(b))return fail("unsupported or invalid respawn");}
        else if(id==121){if(!b.empty()||!queue(16,{}))return fail("invalid reconfiguration");phase_=State::config;dimensions_.clear();joined_=false;if(on_world_reset)on_world_reset(true);}
        else if(id==83||id==133)return fail("resource pack, respawn or transfer unsupported");
    }else return fail("unexpected protocol packet");
    if(on_packet)on_packet(entered,id,b);
    return true;
}
bool Protocol::send_play_packet(uint32_t id,const Bytes& b){return phase_==State::play&&queue(id,b);}
bool Protocol::send_move(double x,double y,double z,float yaw,float pitch,bool grounded,bool collision){
    if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(yaw)||!std::isfinite(pitch)||std::abs(x)>3e7||std::abs(z)>3e7)return false;
    Bytes b;fp(b,x);fp(b,y);fp(b,z);fp(b,yaw);fp(b,pitch);b.push_back(uint8_t(grounded)|(uint8_t(collision)<<1));return send_play_packet(p779::server_move,b);
}
bool Protocol::send_teleport_confirm(uint32_t id){if(id>0x7fffffff)return false;Bytes b;put_var(b,id);return send_play_packet(p779::server_teleport,b);}
bool Protocol::send_player_loaded(){return send_play_packet(p779::server_loaded,{});}
bool Protocol::send_player_input(bool f,bool b,bool l,bool r,bool j,bool s,bool sprint){return send_play_packet(43,Bytes{uint8_t(unsigned(f)|(unsigned(b)<<1)|(unsigned(l)<<2)|(unsigned(r)<<3)|(unsigned(j)<<4)|(unsigned(s)<<5)|(unsigned(sprint)<<6))});}
SocketSession::~SocketSession(){close();}
void SocketSession::close(){if(fd_>=0){::close(fd_);fd_=-1;}pending_.clear();sent_=0;local_transport_=false;fixture_host_.clear();fixture_port_=0;}
bool SocketSession::connect_local(uint16_t port,int timeout_ms){if(!connect("127.0.0.1",port,timeout_ms))return false;local_transport_=true;fixture_host_="127.0.0.1";fixture_port_=port;return true;}
bool SocketSession::connect_fixture(const Protocol& status,int timeout_ms){
    if(!status.verified_fixture()){close();error_="verified synthetic fixture required";return false;}
    if(!connect(status.endpoint_host_,status.endpoint_port_,timeout_ms))return false;
    local_transport_=true;fixture_host_=status.endpoint_host_;fixture_port_=status.endpoint_port_;return true;
}
bool SocketSession::connect(const std::string& host,uint16_t port,int timeout_ms){
    close();error_.clear();received_=sent_bytes_=0;if(host.empty()||host.size()>255||!port||timeout_ms<=0||timeout_ms>10000){error_="invalid endpoint";return false;}
    addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo* addresses=nullptr;
    auto service=std::to_string(port);int rc=getaddrinfo(host.c_str(),service.c_str(),&hints,&addresses);
    if(rc||!addresses){error_="host resolution failed";return false;}
    // Attempt only the first resolved address, so total TCP timeout stays bounded.
    int fd=socket(addresses->ai_family,addresses->ai_socktype,addresses->ai_protocol);
    if(fd<0){freeaddrinfo(addresses);error_="socket failed";return false;}
    if(fcntl(fd,F_SETFL,O_NONBLOCK)<0){freeaddrinfo(addresses);::close(fd);error_="nonblocking setup failed";return false;}
    const auto expected=*reinterpret_cast<const sockaddr_in*>(addresses->ai_addr);
    rc=::connect(fd,addresses->ai_addr,addresses->ai_addrlen);
    const int connect_error=rc?errno:0;
    freeaddrinfo(addresses);
    auto fail_connect=[&](const std::string& stage,int result,int err) {
        error_=stage+" rc="+std::to_string(result)+" errno="+std::to_string(err);
        ::close(fd);return false;
    };
    if(rc!=0&&connect_error!=EINPROGRESS&&connect_error!=EWOULDBLOCK&&connect_error!=EALREADY&&connect_error!=EINTR)
        return fail_connect("connect failed",rc,connect_error);
    if(rc!=0) {
        using Clock=std::chrono::steady_clock;
        const auto deadline=Clock::now()+std::chrono::milliseconds(timeout_ms);
        for(;;) {
            const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-Clock::now()).count();
            if(left<=0)return fail_connect("TCP connect timeout",0,0);
            pollfd ready{fd,POLLOUT,0};
            const int polled=poll(&ready,1,static_cast<int>(left));
            const int poll_error=polled<0?errno:0;
            if(polled<0&&poll_error==EINTR)continue;
            if(polled<=0)return fail_connect(polled==0?"TCP connect timeout":"TCP poll failed",polled,poll_error);
            if(ready.revents&POLLNVAL)return fail_connect("TCP poll invalid socket",ready.revents,0);
            // Confirm actual connection and endpoint. SO_ERROR values/availability
            // differ between SOC and host stacks; don't reject an established peer
            // solely because a socket option is unavailable.
            sockaddr_in peer{};socklen_t n=sizeof(peer);
            const int peer_rc=getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&n);
            const int peer_error=peer_rc?errno:0;
            if(peer_rc==0&&n>=sizeof(sockaddr_in)&&peer.sin_family==AF_INET&&
               peer.sin_addr.s_addr==expected.sin_addr.s_addr&&peer.sin_port==expected.sin_port)break;
            if(peer_rc==0)return fail_connect("TCP peer endpoint mismatch",int(n),0);
            int err=0;socklen_t sz=sizeof(err);
            const int option_rc=getsockopt(fd,SOL_SOCKET,SO_ERROR,&err,&sz);
            const int option_error=option_rc?errno:0;
            error_="TCP peer unconfirmed events="+std::to_string(ready.revents)+
                " peer="+std::to_string(peer_rc)+"/"+std::to_string(peer_error)+
                " SO_ERROR="+std::to_string(option_rc)+"/"+std::to_string(option_error)+"/"+std::to_string(err);
            ::close(fd);return false;
        }
    }
    fd_=fd;return true;
}
bool SocketSession::pump(Protocol& protocol){
    if(fd_<0)return false;
    if(protocol.state()!=State::status&&protocol.state()!=State::status_done){
        if(!local_transport_||!protocol.fixture_session_||protocol.endpoint_port_!=fixture_port_||!(protocol.endpoint_host_==fixture_host_||(fixture_host_=="127.0.0.1"&&protocol.endpoint_host_=="localhost"))){error_="matched verified fixture transport required; approved online gameplay provider unavailable";close();return false;}
    }
    auto more=protocol.take_outbound();
    if(more.size()>buffer_limit-(pending_.size()-sent_)){error_="socket queue limit";close();return false;}
    if(sent_){pending_.erase(pending_.begin(),pending_.begin()+sent_);sent_=0;}
    pending_.insert(pending_.end(),more.begin(),more.end());
    if(!pending_.empty()){
#ifdef MSG_NOSIGNAL
        constexpr int sendflags=MSG_NOSIGNAL;
#else
        constexpr int sendflags=0;
#endif
        auto k=send(fd_,pending_.data(),pending_.size(),sendflags);
        if(k>0){sent_=size_t(k);sent_bytes_+=size_t(k);}
        else if(k<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR){error_="send failed";close();return false;}
    }
    size_t remaining=8,processed=0;
    const size_t before_sections=protocol.sections_received();
    if(!protocol.feed_bounded(nullptr,0,remaining,processed,true)){error_=protocol.error();close();return false;}
    remaining-=processed;
    if(protocol.sections_received()!=before_sections)return true;
    if(protocol.state()==State::status_done){close();return true;}
    uint8_t data[8192];
    for(int i=0;i<8&&remaining;i++){
        auto k=recv(fd_,data,sizeof(data),0);
        if(k>0){received_+=size_t(k);if(!protocol.feed_bounded(data,size_t(k),remaining,processed,true)){error_=protocol.error();close();return false;}remaining-=processed;if(protocol.sections_received()!=before_sections)return true;if(protocol.state()==State::status_done){close();return true;}}
        else if(k==0){error_="peer closed";close();return false;}
        else if(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR){error_="receive failed";close();return false;}
        else break;
    }
    return true;
}
}
