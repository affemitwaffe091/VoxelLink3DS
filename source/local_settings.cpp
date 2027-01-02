#include "local_settings.hpp"
#include <cstdio>
#include <cerrno>
#include <fstream>
#include <limits>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
namespace mc {
bool read_local_settings(std::istream& in,LocalSettings& out){
    std::string data;for(;;){int ch=in.get();if(ch<0)break;if(data.size()>=8192||(ch!=10&&(ch<32||ch>126)))return false;data.push_back(char(ch));}
    if(!in.eof()||in.bad()||(data.rfind("VLS1\n",0)!=0&&data.rfind("VLS2\n",0)!=0&&data.rfind("VLS3\n",0)!=0&&data.rfind("VLS4\n",0)!=0&&data.rfind("VLS5\n",0)!=0&&data.rfind("VLS6\n",0)!=0&&data.rfind("VLS7\n",0)!=0))return false;
    const bool v2=data[3]>='2',v3=data[3]=='3',v4=data[3]>='4',v5=data[3]>='5',v6=data[3]>='6',v7=data[3]=='7';
    if((!v6&&data.size()>1024)||(v6&&!v7&&data.size()>2048))return false;
    size_t a=data.find('\n',5);if(a==data.npos)return false;
    auto input=data.substr(5,a-5);size_t b=data.find('\n',a+1);
    if(b==data.npos)return false;
    unsigned mods=0;std::vector<std::string> packs;OnlinePreferences online;NativeFabricProfile fabric;std::vector<NativeUiBinding> bindings;
    if(v2){
        auto end=data.find('\n',b+1);
        if(end==data.npos)return false;
        auto field=data.substr(b+1,end-b-1);
        if(field.rfind("mods ",0)!=0||field.size()<6||field.size()>7)return false;
        for(size_t i=5;i<field.size();++i){char c=field[i];if(c<'0'||c>'9')return false;mods=mods*10+unsigned(c-'0');}
        if((mods&~native_mod_mask)||(data[3]=='2'&&(mods&32u)))return false;
        if(v3){
            auto tail=data.find('\n',end+1);if(tail==data.npos||data.substr(tail+1)!="END\n")return false;
            auto line=data.substr(end+1,tail-end-1);if(line.rfind("pack ",0)!=0)return false;
            auto pack=line.substr(5);if(!valid_resource_selection(pack))return false;
            if(!pack.empty())packs.push_back(std::move(pack));
        }else if(v4){
            size_t pos=end+1;auto line_end=data.find('\n',pos);
            if(line_end==data.npos)return false;
            const auto field=data.substr(pos,line_end-pos);
            if(field.size()!=7||field.rfind("packs ",0)!=0||field[6]<'0'||field[6]>'4')return false;
            const unsigned count=unsigned(field[6]-'0');pos=line_end+1;
            for(unsigned i=0;i<count;++i){
                line_end=data.find('\n',pos);if(line_end==data.npos)return false;
                const auto row=data.substr(pos,line_end-pos);
                if(row.rfind("pack ",0)!=0||row.size()<=5)return false;
                packs.push_back(row.substr(5));pos=line_end+1;
            }
            if(v5){
                line_end=data.find('\n',pos);if(line_end==data.npos)return false;
                const auto row=data.substr(pos,line_end-pos);
                if(row.rfind("online ",0)!=0)return false;
                unsigned values[8]{};size_t off=7;
                for(size_t i=0;i<8;++i){
                    size_t end=row.find(' ',off);if(end==row.npos)end=row.size();
                    if(end==off||end-off>3||(i<7?end==row.size():end!=row.size()))return false;
                    for(size_t k=off;k<end;++k){char c=row[k];if(c<'0'||c>'9')return false;values[i]=10*values[i]+unsigned(c-'0');}
                    if(values[i]>255)return false;
                    off=end+1;
                }
                if(values[5]>1||values[6]>1||values[7]>1)return false;
                online={uint8_t(values[0]),uint8_t(values[1]),uint8_t(values[2]),uint8_t(values[3]),uint8_t(values[4]),values[5]!=0,values[6]!=0,values[7]!=0};
                if(!online.valid())return false;
                pos=line_end+1;
            }
            if(v7){
                const auto marker=data.find("VLNUI1 ",pos);
                if(marker==data.npos||marker<=pos||data[marker-1]!='\n'||!parse_native_fabric_profile(data.substr(pos,marker-pos)+"END\n",fabric)||
                   !parse_native_ui_bindings(std::string_view(data).substr(marker),bindings)||bindings.empty())return false;
            }else if(v6){if(!parse_native_fabric_profile(std::string_view(data).substr(pos),fabric))return false;}
            else if(data.substr(pos)!="END\n")return false;
            if(!valid_resource_stack(packs))return false;
        }else if(data.substr(end+1)!="END\n")return false;
    }else if(data.substr(b+1)!="END\n")return false;
    auto vol=data.substr(a+1,b-a-1);if(vol.rfind("volume ",0)!=0||vol.size()<8||vol.size()>10)return false;
    unsigned value=0;for(size_t i=7;i<vol.size();++i){char c=vol[i];if(c<'0'||c>'9')return false;value=value*10+unsigned(c-'0');}
    LocalSettings next;if(value>100||!parse_input_profile(input,next.input))return false;
    next.volume=value;next.mods.enabled=mods;next.online=online;next.fabric=std::move(fabric);next.native_ui_bindings=std::move(bindings);if(!set_resource_packs(next,std::move(packs)))return false;out=next;return true;
}
std::string serialize_local_settings(const LocalSettings& v){
    auto input=serialize_input_profile(v.input);if(input.empty()||v.volume>100||!v.mods.valid()||!valid_resource_settings(v)||!v.online.valid()||!v.fabric.valid()||!valid_native_ui_bindings(v.native_ui_bindings))return {};
    const auto packs=effective_resource_packs(v);
    const bool native_ui=!v.native_ui_bindings.empty(),fabric=native_ui||!v.fabric.defaults(),extended=fabric||!v.online.defaults();
    std::string out=std::string(native_ui?"VLS7\n":fabric?"VLS6\n":extended?"VLS5\n":"VLS4\n")+input+"volume "+std::to_string(v.volume)+"\nmods "+std::to_string(v.mods.enabled)+"\npacks "+std::to_string(packs.size())+"\n";
    for(const auto& name:packs)out+="pack "+name+"\n";
    const auto& p=v.online;
    // Keep default-only records readable by the prior ordinary launcher.
    // VLS5 is needed only for a real non-default online preference.
    if(extended)out+="online "+std::to_string(p.server_distance)+" "+std::to_string(p.chat_visibility)+" "+std::to_string(p.skin_parts)+" "+
        std::to_string(p.main_hand)+" "+std::to_string(p.particles)+" "+std::to_string(unsigned(p.chat_colors))+" "+
        std::to_string(unsigned(p.text_filtering))+" "+std::to_string(unsigned(p.allows_listing))+"\n";
    if(fabric)out+=serialize_native_fabric_profile(v.fabric);
    if(native_ui){const auto encoded=serialize_native_ui_bindings(v.native_ui_bindings);if(encoded.empty())return {};out+=encoded;}
    else out+="END\n";
    return out.size()<=(native_ui?8192u:fabric?2048u:1024u)?out:std::string{};
}
namespace {
bool path_ok(const std::string& path){return !path.empty()&&path.size()<=236&&path.find('\0')==path.npos;}
enum class SlotState { absent, valid, invalid };
struct Slot {SlotState state=SlotState::invalid;uint64_t generation=0;LocalSettings settings{};};
SlotState path_state(const std::string& path){
    struct stat s{};
#ifdef __3DS__
    // sdmc FAT has no symlinks; use the SDK filesystem's normal stat path.
    const int rc=stat(path.c_str(),&s);
#else
    const int rc=lstat(path.c_str(),&s);
#endif
    if(rc!=0)return errno==ENOENT?SlotState::absent:SlotState::invalid;
    return S_ISREG(s.st_mode)?SlotState::valid:SlotState::invalid;
}
Slot read_slot(const std::string& path){
    Slot slot;slot.state=path_state(path);
    if(slot.state!=SlotState::valid)return slot;
    slot.state=SlotState::invalid;
    std::ifstream in(path,std::ios::binary);
    // Strict VLSJ1 header plus canonical VLS1 body. Read at most 26 header bytes.
    std::string line;
    for(unsigned i=0;i<27;++i){int c=in.get();if(c=='\n')break;if(c<0||i==26)return slot;line+=char(c);}
    constexpr char prefix[]="VLSJ1 ";
    if(line.rfind(prefix,0)!=0||line.size()<7||line.size()>26)return slot;
    uint64_t gen=0;
    for(size_t i=6;i<line.size();++i){char c=line[i];if(c<'0'||c>'9'||gen>(UINT64_MAX-unsigned(c-'0'))/10)return slot;gen=gen*10+unsigned(c-'0');}
    if(!gen||!read_local_settings(in,slot.settings))return slot;
    slot.state=SlotState::valid;slot.generation=gen;return slot;
}
bool legacy(const std::string& path,LocalSettings& settings){
    if(path_state(path)!=SlotState::valid)return false;
    std::ifstream in(path,std::ios::binary);return read_local_settings(in,settings);
}
int latest(const Slot (&slots)[2]){
    if(slots[0].state!=SlotState::valid)return slots[1].state==SlotState::valid?1:-1;
    if(slots[1].state!=SlotState::valid)return 0;
    return slots[1].generation>slots[0].generation?1:0;
}
}
bool load_local_settings(const std::string& path,LocalSettings& out){
    if(!path_ok(path))return false;
    Slot slots[2]={read_slot(path+".a"),read_slot(path+".b")};const int current=latest(slots);
    if(current>=0){out=slots[current].settings;return true;}
    return legacy(path,out);
}
bool save_local_settings(const std::string& path,const LocalSettings& settings){
    if(!path_ok(path))return false;
    auto bytes=serialize_local_settings(settings);if(bytes.empty())return false;
    const std::string names[2]={path+".a",path+".b"};
    Slot slots[2]={read_slot(names[0]),read_slot(names[1])};const int current=latest(slots);
    LocalSettings previous;
    if(current>=0){
        if(serialize_local_settings(slots[current].settings)==bytes)return true;
    }else{
        const auto state=path_state(path);
        if(state==SlotState::invalid||(state==SlotState::valid&&!legacy(path,previous)))return false;
        if(state==SlotState::valid&&serialize_local_settings(previous)==bytes)return true;
    }
    const int next=current<0?(slots[0].state==SlotState::absent?0:1):1-current;
    // Do not truncate files we cannot identify as an owned journal record.
    if(slots[next].state==SlotState::invalid)return false;
    uint64_t generation=current<0?1:slots[current].generation+1;
    if(!generation)return false;
    bytes="VLSJ1 "+std::to_string(generation)+"\n"+bytes;
    // No rename over existing FAT destination and no deletion of user config.
    // The active slot remains untouched even if this inactive write tears.
    int flags=O_WRONLY|(slots[next].state==SlotState::absent?(O_CREAT|O_EXCL):O_TRUNC);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    const int fd=open(names[next].c_str(),flags,0600);if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fflush(f)==0;
    if(std::fclose(f)!=0)ok=false;
    const auto verified=read_slot(names[next]);
    return ok&&verified.state==SlotState::valid&&verified.generation==generation&&serialize_local_settings(verified.settings)==serialize_local_settings(settings);
}
}
