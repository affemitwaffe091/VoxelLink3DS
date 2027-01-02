#include "account_save.hpp"
#include "account_archive_init.hpp"
#include <3ds.h>
#include <atomic>
#include <cstdio>
#include <cstring>
namespace mc::account {
namespace {
// Only the installed CIA's private save archive. Never use a host title's
// archive when run as a 3DSX, or fall back to a public sdmc file.
void report(const char* stage,Result result=0){
    if(auto* f=std::fopen("sdmc:/voxellink-startup-v22.txt","a")){
        std::fprintf(f,"account storage %s %08lx\n",stage,(unsigned long)(u32)result);
        std::fclose(f);
    }
}
struct Archive {
    FS_Archive id{};
    Handle file{};
    bool opened=false;
    ~Archive(){close_file();if(opened)FSUSER_CloseArchive(id);}
    bool close_file(){
        if(!file)return true;
        auto h=file;file=0;return R_SUCCEEDED(FSFILE_Close(h));
    }
    bool open(bool create){
        u64 title=0;
        auto check=APT_GetProgramID(&title);
        if(R_FAILED(check)||title!=0x000400000a3e7d00ULL){report("title check",check);return false;}
        auto path=fsMakePath(PATH_EMPTY,"");
        auto result=FSUSER_OpenArchive(&id,ARCHIVE_SAVEDATA,path);
        if(may_initialize_archive(u32(result),create,false)){
            report("initialize fresh archive",result);
            // FS request word 4 is block size in bytes, independent of archive capacity.
            result=FSUSER_FormatSaveData(ARCHIVE_SAVEDATA,path,0x200,4,4,5,5,true);
            report("initialize",result);
            if(R_FAILED(result))return false;
            result=FSUSER_OpenArchive(&id,ARCHIVE_SAVEDATA,path);
        }
        opened=R_SUCCEEDED(result);if(!opened)report("open",result);return opened;
    }
    static FS_Path path(unsigned slot){
        switch(slot){case 0:return fsMakePath(PATH_ASCII,"/account.v1");
                     case 1:return fsMakePath(PATH_ASCII,"/account-1.v1");
                     case 2:return fsMakePath(PATH_ASCII,"/account-2.v1");
                     default:return fsMakePath(PATH_ASCII,"/invalid");}
    }
    bool access(unsigned slot,u32 mode){
        if(slot>=slot_count)return false;
        auto result=FSUSER_OpenFile(&file,id,path(slot),mode,0);
        if(R_FAILED(result))report(mode==FS_OPEN_READ?"lookup":"create",result);
        return R_SUCCEEDED(result);
    }
    bool commit(){return close_file()&&R_SUCCEEDED(FSUSER_ControlArchive(id,ARCHIVE_ACTION_COMMIT_SAVE_DATA,nullptr,0,nullptr,0));}
};
struct Header { u32 magic; s32 minutes; u32 length; };
constexpr u32 tag=0x31414c56;
std::atomic<bool> present{false},error{false};
std::atomic<int> offset{0};
std::atomic<unsigned> selected{0};
std::atomic<bool> selection_uncertain{false};
struct LabelLock{LightLock mutex{};LabelLock(){LightLock_Init(&mutex);}};
LabelLock label_lock;
struct Guard{Guard(){LightLock_Lock(&label_lock.mutex);}~Guard(){LightLock_Unlock(&label_lock.mutex);}};
AccountLabels labels{};
bool header(Archive& a,Header& h,unsigned slot){
    u32 n=0;u64 size=0;
    return a.open(false)&&a.access(slot,FS_OPEN_READ)&&R_SUCCEEDED(FSFILE_GetSize(a.file,&size))&&
        R_SUCCEEDED(FSFILE_Read(a.file,&n,0,&h,sizeof h))&&n==sizeof h&&h.magic==tag&&
        h.minutes>=-840&&h.minutes<=840&&h.minutes%15==0&&h.length&&h.length<16384&&size==sizeof h+h.length;
}
FS_Path selection_path(){return fsMakePath(PATH_ASCII,"/account-slots.v1");}
enum class SelectionState{legacy,valid,uncertain};
SelectionState read_selection(unsigned& slot,AccountLabels& names){
    Archive a;u32 n=0;u64 length=0;
    if(!a.open(false))return SelectionState::uncertain;
    auto opened=FSUSER_OpenFile(&a.file,a.id,selection_path(),FS_OPEN_READ,0);
    if(R_FAILED(opened))return R_SUMMARY(opened)==RS_NOTFOUND?SelectionState::legacy:SelectionState::uncertain;
    std::array<uint8_t,selector_v2_bytes> bytes{};
    if(R_FAILED(FSFILE_GetSize(a.file,&length))||length>bytes.size()||length<12||
       R_FAILED(FSFILE_Read(a.file,&n,0,bytes.data(),u32(length)))||n!=length||
       !decode_account_selection(bytes.data(),size_t(length),slot,names))return SelectionState::uncertain;
    return SelectionState::valid;
}
bool write_selection(unsigned slot,const AccountLabels& names){
    Archive a;std::array<uint8_t,selector_v2_bytes> bytes{};u32 n=0;
    return encode_account_selection(slot,names,bytes)&&a.open(true)&&
      R_SUCCEEDED(FSUSER_OpenFile(&a.file,a.id,selection_path(),FS_OPEN_WRITE|FS_OPEN_CREATE,0))&&
      R_SUCCEEDED(FSFILE_SetSize(a.file,bytes.size()))&&R_SUCCEEDED(FSFILE_Write(a.file,&n,0,bytes.data(),bytes.size(),FS_WRITE_FLUSH))&&
      n==bytes.size()&&a.commit();
}
bool persist_labels(unsigned slot,const AccountLabels& next){
    unsigned readback=0;AccountLabels verified;
    return write_selection(slot,next)&&read_selection(readback,verified)==SelectionState::valid&&readback==slot&&verified==next;
}


}
bool probe(int& minutes){
    // Open only the installed title's save archive; a fresh title may create
    // it, but a damaged existing archive is never reformatted by the ordinary
    // launcher. No diagnostic file consumes the fourth slot needed by the
    // three account records plus their selector.
    {
        Archive probe;if(!probe.open(true))return false;
        constexpr u32 marker=0x31534c56;
        const auto path=fsMakePath(PATH_ASCII,"/storage.v1");
        u32 n=0,value=0;u64 size=0;
        if(R_SUCCEEDED(FSUSER_OpenFile(&probe.file,probe.id,path,FS_OPEN_READ,0))){
            // Remove only the exact old non-secret persistence probe. Retain
            // unexpected files and never touch any account record or selector.
            const bool exact=R_SUCCEEDED(FSFILE_GetSize(probe.file,&size))&&size==sizeof marker&&
                R_SUCCEEDED(FSFILE_Read(probe.file,&n,0,&value,sizeof value))&&n==sizeof value&&value==marker;
            if(probe.close_file()&&exact){
                const auto result=FSUSER_DeleteFile(probe.id,path);
                if(R_SUCCEEDED(result)&&probe.commit())report("retired old diagnostic marker");
                else report("diagnostic marker retained",result);
            }
        }
    }
    unsigned slot=0;
    AccountLabels names;
    auto selection=read_selection(slot,names);selected=slot;
    {Guard guard;labels=std::move(names);}
    selection_uncertain=selection==SelectionState::uncertain;
    // Never auto-renew a different account after a damaged selector.
    if(selection_uncertain.load()){present=false;error=true;return false;}
    Archive a;Header h{};
    if(!header(a,h,slot)){present=false;return false;}
    report("header restored");
    minutes=h.minutes;offset=minutes;present=true;return true;
}
void set_offset(int minutes){offset=minutes;}
bool saved(){return present;}
bool failed(){return error;}
bool read(char* buffer,size_t capacity,size_t& length){
    if(selection_uncertain.load())return false;
    Archive a;Header h{};u32 n=0;
    if(!header(a,h,selected.load())||h.length>=capacity||R_FAILED(FSFILE_Read(a.file,&n,sizeof h,buffer,h.length))||n!=h.length)return false;
    length=n;return true;
}
bool write_record(std::string_view value){
    if(selection_uncertain.load())return false;
    Archive a;u32 n=0;Header h{tag,offset.load(),u32(value.size())};
    bool ok=!value.empty()&&value.size()<16384&&a.open(true)&&a.access(selected.load(),FS_OPEN_WRITE|FS_OPEN_CREATE)&&
        R_SUCCEEDED(FSFILE_SetSize(a.file,sizeof h+h.length))&&
        R_SUCCEEDED(FSFILE_Write(a.file,&n,0,&h,sizeof h,0))&&n==sizeof h&&
        R_SUCCEEDED(FSFILE_Write(a.file,&n,sizeof h,value.data(),h.length,FS_WRITE_FLUSH))&&n==h.length&&a.commit();
    return ok;
}
void store(std::string_view value){
    if(!write_record(value)){error=true;report("write failed");return;}
    present=true; // sign-out must remove even a record that failed verification
    Archive a;Header h{};
    bool ok=header(a,h,selected.load())&&h.length==value.size()&&h.minutes==offset.load();
    char buf[256]{};
    for(size_t pos=0;ok&&pos<value.size();pos+=sizeof buf){
        const auto part=value.substr(pos,sizeof buf);
        u32 n=0;
        ok=R_SUCCEEDED(FSFILE_Read(a.file,&n,sizeof h+pos,buf,part.size()))&&
            n==part.size()&&std::memcmp(buf,part.data(),n)==0;
    }
    volatile char* clear=buf;
    for(size_t i=0;i<sizeof buf;++i)clear[i]=0;
    error=!ok;report(ok?"commit verified":"readback failed");
}
bool forget(){
    if(selection_uncertain.load()){error=true;return false;}
    Archive a;
    if(!a.open(false)){
        if(present.load()){error=true;return false;}
        error=false;return true; // legitimate session-only login
    }
    const auto result=FSUSER_DeleteFile(a.id,a.path(selected.load()));
    if(R_FAILED(result)&&R_SUMMARY(result)!=RS_NOTFOUND){error=true;return false;}
    if(R_SUCCEEDED(result)&&!a.commit()){error=true;return false;}
    present=false;error=false;
    {Guard guard;auto next=labels;next[selected.load()].clear();if(next!=labels){if(!persist_labels(selected.load(),next))error=true;labels=std::move(next);}}
    return true;
}
unsigned selected_slot(){return selected.load();}
bool selection_needs_confirmation(){return selection_uncertain.load();}
AccountLabels slot_labels(){Guard guard;return labels;}
void remember_profile(std::string_view verified_name){
    if(!present.load()||selection_uncertain.load()||verified_name.empty()||!valid_account_label(verified_name))return;
    Guard guard;const auto slot=selected.load();
    if(labels[slot]==verified_name)return;
    auto next=labels;next[slot]=verified_name;
    if(persist_labels(slot,next))labels=std::move(next);
    else error=true;
}
std::array<bool,slot_count> list_slots(){
    std::array<bool,slot_count> slots{};
    for(unsigned i=0;i<slot_count;++i){Archive a;Header h{};slots[i]=header(a,h,i);}
    return slots;
}
bool select_slot(unsigned slot,bool confirmed,int& minutes,bool& has_saved){
    minutes=0;has_saved=false;
    if(!confirmed||slot>=slot_count)return false;
    // Explicit user choice and caller's inactive-worker boundary are required.
    {
        Guard guard;
        if((slot!=selected.load()||selection_uncertain.load())&&!persist_labels(slot,labels)){error=true;return false;}
        selected=slot;selection_uncertain=false;
    }
    Archive a;Header h{};has_saved=header(a,h,slot);
    present=has_saved;error=false;offset=has_saved?h.minutes:0;minutes=offset.load();
    return true;
}
bool remove_slot(unsigned slot,bool confirmed){
    if(!confirmed||slot>=slot_count)return false;
    if(slot==selected.load()&&!selection_uncertain.load())return forget();
    Archive a;
    if(!a.open(false))return false;
    auto result=FSUSER_DeleteFile(a.id,a.path(slot));
    if(R_FAILED(result)||!a.commit())return false;
    Guard guard;auto next=labels;next[slot].clear();
    if(next!=labels&&!selection_uncertain.load()&&!persist_labels(selected.load(),next))error=true;
    labels=std::move(next);return true;

}

}
