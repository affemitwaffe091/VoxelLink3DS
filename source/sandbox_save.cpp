#include "sandbox_save.hpp"
#include <array>
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <zlib.h>
namespace mc {
namespace {
constexpr size_t header=4+8+6*4,body=18*1024,record=header+body+4;
constexpr int32_t scale=1000;
using Bytes=std::vector<uint8_t>;
void push(Bytes& b,uint64_t v,unsigned n){for(unsigned i=0;i<n;++i)b.push_back(uint8_t(v>>(i*8)));}
uint64_t get(const Bytes& b,size_t at,unsigned n){uint64_t v=0;for(unsigned i=0;i<n;++i)v|=uint64_t(b[at+i])<<(i*8);return v;}
int32_t signed_value(uint32_t v){return v<=INT32_MAX?int32_t(v):int32_t(int64_t(v)-0x100000000ll);}
bool pose_ok(const SandboxPose& p){
    return std::isfinite(p.pos.x)&&std::isfinite(p.pos.y)&&std::isfinite(p.pos.z)&&std::isfinite(p.yaw)&&std::isfinite(p.pitch)&&
        p.pos.x>=-16&&p.pos.x<=31.999&&p.pos.z>=-16&&p.pos.z<=31.999&&p.pos.y>=0&&p.pos.y<=64&&p.yaw>=-360&&p.yaw<=360&&p.pitch>=-90&&p.pitch<=90&&p.slot<9;
}
bool unpack_pose(const Bytes& b,SandboxPose& p){
    p.pos={signed_value(uint32_t(get(b,12,4)))/double(scale),signed_value(uint32_t(get(b,16,4)))/double(scale),signed_value(uint32_t(get(b,20,4)))/double(scale)};
    p.yaw=float(signed_value(uint32_t(get(b,24,4))))/scale;
    p.pitch=float(signed_value(uint32_t(get(b,28,4))))/scale;
    p.slot=unsigned(get(b,32,4));return pose_ok(p);
}
bool decode(const Bytes& b,World* world,SandboxPose* pose){
    if(b.size()!=record||std::memcmp(b.data(),"VSB1",4)||!get(b,4,8)||get(b,record-4,4)!=crc32(0,b.data(),record-4))return false;
    SandboxPose p;if(!unpack_pose(b,p))return false;
    if(world){
        World next{24u*1024u*1024u,16384};std::vector<BlockState> states(SECTION_VOLUME);
        size_t off=header;
        for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)for(int y=0;y<2;++y){
            for(size_t i=0;i<SECTION_VOLUME;++i)states[i]=(b[off+i/4]>>((i%4)*2))&3u;
            if(!next.put_section({x,y,z},states.data()))return false;
            off+=1024;
        }
        *world=std::move(next);
    }
    if(pose)*pose=p;
    return true;
}
bool encode(const World& world,const SandboxPose& source,uint64_t generation,Bytes& out){
    if(!generation||world.section_count()!=18||source.slot>=9)return false;
    SandboxPose p=source;
    if(!pose_ok(p)){p={};p.slot=source.slot;}
    Bytes b;b.reserve(record);b.insert(b.end(),{'V','S','B','1'});push(b,generation,8);
    auto fixed=[&](double v){push(b,uint32_t(int32_t(std::round(v*scale))),4);};
    fixed(p.pos.x);fixed(p.pos.y);fixed(p.pos.z);fixed(p.yaw);fixed(p.pitch);push(b,p.slot,4);
    // Rounding at an edge may cross the exclusive bound. Revalidate.
    SandboxPose check;
    if(!unpack_pose(b,check))return false;
    for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)for(int y=0;y<2;++y){
        auto* section=world.section({x,y,z});if(!section)return false;
        for(size_t i=0;i<SECTION_VOLUME;i+=4){
            uint8_t packed=0;
            for(unsigned k=0;k<4;++k){auto v=section->at(i+k);if(v>3)return false;packed|=uint8_t(v<<(2*k));}
            b.push_back(packed);
        }
    }
    push(b,crc32(0,b.data(),b.size()),4);out.swap(b);return true;
}
enum class State {absent,valid,invalid};
struct Slot {State state=State::invalid;Bytes b;uint64_t gen=0;};
Slot read_slot(const std::string& path){
    Slot s;struct stat st{};
#ifdef __3DS__
    int rc=stat(path.c_str(),&st);
#else
    int rc=lstat(path.c_str(),&st);
#endif
    if(rc!=0){if(errno==ENOENT)s.state=State::absent;return s;}
    if(!S_ISREG(st.st_mode)||st.st_size!=static_cast<off_t>(record))return s;
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return s;
    s.b.resize(record);bool ok=std::fread(s.b.data(),1,record,f)==record&&std::fgetc(f)==EOF&&!std::ferror(f);
    std::fclose(f);if(!ok||!decode(s.b,nullptr,nullptr)){s.b.clear();return s;}
    s.gen=get(s.b,4,8);s.state=State::valid;return s;
}
int latest(const Slot (&s)[2]){
    if(s[0].state!=State::valid)return s[1].state==State::valid?1:-1;
    return s[1].state==State::valid&&s[1].gen>s[0].gen?1:0;
}
bool path_ok(const std::string& p){return !p.empty()&&p.size()<=220&&p.find('\0')==p.npos;}
}
std::string sandbox_path(unsigned i){return i<4?"sdmc:/voxellink-sandbox-"+std::to_string(i):std::string{};}
SandboxLoad load_sandbox(const std::string& path,World& world,SandboxPose& pose){
    if(!path_ok(path))return SandboxLoad::invalid;
    Slot s[2]={read_slot(path+".a"),read_slot(path+".b")};int i=latest(s);
    if(i<0)return s[0].state==State::absent&&s[1].state==State::absent?SandboxLoad::missing:SandboxLoad::invalid;
    return decode(s[i].b,&world,&pose)?SandboxLoad::valid:SandboxLoad::invalid;
}
bool save_sandbox(const std::string& path,const World& world,const SandboxPose& pose){
    if(!path_ok(path))return false;
    const std::string names[]={path+".a",path+".b"};
    Slot s[2]={read_slot(names[0]),read_slot(names[1])};int i=latest(s);
    if(i<0&&(s[0].state!=State::absent||s[1].state!=State::absent))return false;
    uint64_t gen=i<0?1:s[i].gen+1;
    Bytes b;if(!encode(world,pose,gen,b))return false;
    if(i>=0&&std::equal(b.begin()+12,b.end()-4,s[i].b.begin()+12))return true;
    const int target=i<0?0:1-i;
    if(s[target].state==State::invalid)return false;
    int flags=O_WRONLY|(s[target].state==State::absent?(O_CREAT|O_EXCL):O_TRUNC);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(names[target].c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=std::fwrite(b.data(),1,b.size(),f)==b.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    const auto verified=read_slot(names[target]);return ok&&verified.state==State::valid&&verified.b==b;
}
}
