#include "instance_slots.hpp"
#include <cstdint>
#include <cstdio>
#include <cerrno>
#include <fstream>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace mc {
std::string instance_settings_path(unsigned i){
    if(i>=instance_count)return {};
    return i?"sdmc:/voxellink-instance-"+std::to_string(i)+"-settings.vls":"sdmc:/voxellink-settings.vls";
}
std::string instance_servers_path(unsigned i){
    if(i>=instance_count)return {};
    return i?"sdmc:/voxellink-instance-"+std::to_string(i)+"-servers.vlp":"sdmc:/voxellink-servers.vlp";
}
namespace {
enum class State{absent,valid,invalid};
struct Slot{State state=State::invalid;uint64_t gen=0;unsigned index=0;};
bool path_ok(const std::string& path){return !path.empty()&&path.size()<=236&&path.find('\0')==path.npos;}
Slot read(const std::string& path){
    Slot s;struct stat st{};
#ifdef __3DS__
    int rc=stat(path.c_str(),&st);
#else
    int rc=lstat(path.c_str(),&st);
#endif
    if(rc!=0){if(errno==ENOENT)s.state=State::absent;return s;}
    if(!S_ISREG(st.st_mode))return s;
    std::ifstream in(path,std::ios::binary);
    std::string buf;for(int ch;(ch=in.get())>=0;){if(buf.size()>=32)return s;buf+=char(ch);}
    if(!in.eof()||in.bad()||buf.size()<9||buf.rfind("VLI1 ",0)!=0||buf.back()!='\n')return s;
    auto space=buf.find(' ',5);
    if(space==buf.npos||space==5||space+3!=buf.size())return s;
    const char idx=buf[space+1];if(idx<'0'||unsigned(idx-'0')>=instance_count)return s;
    uint64_t gen=0;
    for(size_t i=5;i<space;++i){
        char ch=buf[i];if(ch<'0'||ch>'9'||gen>(UINT64_MAX-unsigned(ch-'0'))/10)return s;
        gen=gen*10+unsigned(ch-'0');
    }
    if(!gen)return s;
    s.state=State::valid;s.gen=gen;s.index=unsigned(idx-'0');return s;
}
int latest(const Slot (&s)[2]){
    if(s[0].state!=State::valid)return s[1].state==State::valid?1:-1;
    return s[1].state==State::valid&&s[1].gen>s[0].gen?1:0;
}
}
bool load_active_instance(const std::string& path,unsigned& index){
    if(!path_ok(path))return false;
    Slot s[2]={read(path+".a"),read(path+".b")};int active=latest(s);
    if(active<0)return false;
    index=s[active].index;return true;
}
bool save_active_instance(const std::string& path,unsigned index){
    if(!path_ok(path)||index>=instance_count)return false;
    const std::string names[]={path+".a",path+".b"};
    Slot s[2]={read(names[0]),read(names[1])};int active=latest(s);
    if(active>=0&&s[active].index==index)return true;
    int next=active<0?(s[0].state==State::absent?0:1):1-active;
    if(s[next].state==State::invalid)return false;
    uint64_t gen=active<0?1:s[active].gen+1;if(!gen)return false;
    auto bytes="VLI1 "+std::to_string(gen)+" "+std::to_string(index)+"\n";
    int flags=O_WRONLY|(s[next].state==State::absent?(O_CREAT|O_EXCL):O_TRUNC);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(names[next].c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    Slot r=read(names[next]);return ok&&r.state==State::valid&&r.gen==gen&&r.index==index;
}

namespace {
struct NameSlot{State state=State::invalid;uint64_t gen=0;InstanceNames names;};
NameSlot read_names(const std::string& path){
    NameSlot s;struct stat st{};
#ifdef __3DS__
    int rc=stat(path.c_str(),&st);
#else
    int rc=lstat(path.c_str(),&st);
#endif
    if(rc!=0){if(errno==ENOENT)s.state=State::absent;return s;}
    if(!S_ISREG(st.st_mode))return s;
    std::ifstream in(path,std::ios::binary);
    std::string buf;for(int ch;(ch=in.get())>=0;){if(buf.size()>=160)return s;buf+=char(ch);}
    if(!in.eof()||in.bad()||buf.rfind("VLN1 ",0)!=0)return s;
    auto end=buf.find('\n',5);if(end==buf.npos||end==5)return s;
    uint64_t gen=0;
    for(size_t i=5;i<end;++i){char ch=buf[i];if(ch<'0'||ch>'9'||gen>(UINT64_MAX-unsigned(ch-'0'))/10)return s;gen=gen*10+unsigned(ch-'0');}
    if(!gen)return s;
    size_t pos=end+1;
    for(auto& n:s.names){end=buf.find('\n',pos);if(end==buf.npos)return s;n=buf.substr(pos,end-pos);if(!valid_instance_name(n))return s;pos=end+1;}
    if(buf.substr(pos)!="END\n")return s;
    s.gen=gen;s.state=State::valid;return s;
}
int latest_names(const NameSlot (&s)[2]){
    if(s[0].state!=State::valid)return s[1].state==State::valid?1:-1;
    return s[1].state==State::valid&&s[1].gen>s[0].gen?1:0;
}
}
bool load_instance_names(const std::string& path,InstanceNames& names,bool& missing){
    missing=false;if(!path_ok(path))return false;
    NameSlot s[2]={read_names(path+".a"),read_names(path+".b")};int active=latest_names(s);
    if(active<0){missing=s[0].state==State::absent&&s[1].state==State::absent;return false;}
    names=s[active].names;return true;
}
bool save_instance_names(const std::string& path,const InstanceNames& names){
    if(!path_ok(path))return false;
    for(const auto& n:names)if(!valid_instance_name(n))return false;
    const std::string paths[]={path+".a",path+".b"};
    NameSlot s[2]={read_names(paths[0]),read_names(paths[1])};int active=latest_names(s);
    if(active>=0&&s[active].names==names)return true;
    if(active<0&&(s[0].state==State::invalid||s[1].state==State::invalid))return false;
    int next=active<0?0:1-active;if(s[next].state==State::invalid)return false;
    uint64_t gen=active<0?1:s[active].gen+1;if(!gen)return false;
    std::string bytes="VLN1 "+std::to_string(gen)+"\n";
    for(const auto& n:names)bytes+=n+"\n";
    bytes+="END\n";
    int flags=O_WRONLY|(s[next].state==State::absent?(O_CREAT|O_EXCL):O_TRUNC);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(paths[next].c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    NameSlot r=read_names(paths[next]);return ok&&r.state==State::valid&&r.gen==gen&&r.names==names;
}
}
