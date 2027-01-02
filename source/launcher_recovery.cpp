#include "launcher_recovery.hpp"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <algorithm>
namespace mc {
namespace {
bool number(const std::string& s,uint64_t& n){
    n=0;if(s.empty())return false;
    for(char c:s){if(c<'0'||c>'9'||n>(UINT64_MAX-unsigned(c-'0'))/10)return false;n=n*10+unsigned(c-'0');}
    return true;
}
bool file_stat(const std::string& path,struct stat& s){
#ifdef __3DS__
    return stat(path.c_str(),&s)==0;
#else
    return lstat(path.c_str(),&s)==0;
#endif
}
struct Record{bool valid=false,missing=false,clean=false;uint64_t serial=0;uint32_t revision=0;};
Record load(const std::string& path){
    Record r;struct stat s{};
    if(!file_stat(path,s)){r.missing=errno==ENOENT;return r;}
    if(!S_ISREG(s.st_mode)||s.st_size<=0||s.st_size>80)return r;
    std::ifstream in(path);std::string magic,serial,revision,state,extra;
    uint64_t rev=0;
    if(!(in>>magic>>serial>>revision>>state)||in>>extra||magic!="VLR2"||!number(serial,r.serial)||!r.serial||!number(revision,rev)||!rev||rev>65535||
       (state!="clean"&&state!="running"))return r;
    r.revision=uint32_t(rev);r.clean=state=="clean";r.valid=true;return r;
}
int latest(const Record (&r)[2]){
    if(!r[0].valid)return r[1].valid?1:-1;
    return r[1].valid&&r[1].serial>r[0].serial?1:0;
}
bool write_record(const std::string& path,const std::string& bytes,bool overwrite){
    int flags=O_WRONLY|(overwrite?O_TRUNC:O_CREAT|O_EXCL);
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(path.c_str(),flags,0600);if(fd<0)return false;FILE* f=fdopen(fd,"wb");if(!f){close(fd);return false;}
    bool ok=fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&fflush(f)==0;if(fclose(f)!=0)ok=false;return ok;
}
const char* description(MaintenanceEvent e){
    switch(e){
      case MaintenanceEvent::startup:return "Application started";
      case MaintenanceEvent::previous_interrupted:return "Previous session interrupted";
      case MaintenanceEvent::normal_exit:return "Orderly application shutdown";
      case MaintenanceEvent::install_begin:return "Game resource install started";
      case MaintenanceEvent::install_ready:return "Verified native game resources ready";
      case MaintenanceEvent::install_failed:return "Resource operation did not complete";
      case MaintenanceEvent::version_refresh:return "Official version catalog updated";
      case MaintenanceEvent::version_failed:return "Version catalog refresh failed";
      case MaintenanceEvent::update_checked:return "Official release check finished";
      case MaintenanceEvent::update_staged:return "Verified CIA staged";
      case MaintenanceEvent::update_failed:return "Update operation did not complete";
      case MaintenanceEvent::instance_changed:return "Instance operation completed";
      case MaintenanceEvent::instance_failed:return "Instance operation failed";
      case MaintenanceEvent::account_selected:return "Account slot selected";
      case MaintenanceEvent::certificates_repaired:return "Reviewed trust bundle restored";
      case MaintenanceEvent::source_cache_cleared:return "Verified source cache cleared";
        case MaintenanceEvent::obsolete_catalogs_cleared:return "Obsolete generated catalogs cleanup";
        case MaintenanceEvent::update_history_checked:return "Local update history checked";
        case MaintenanceEvent::catalog_verified:return "Saved native catalog verified";
        case MaintenanceEvent::catalog_unavailable:return "Verified native catalog unavailable";
        case MaintenanceEvent::pack_projection_ready:return "Verified local pack projection ready";
        case MaintenanceEvent::pack_projection_failed:return "Pack projection not completed";
        case MaintenanceEvent::package_archives_verified:return "Package archive transfer verified";
        case MaintenanceEvent::package_archives_failed:return "Package archive transfer not completed";
        case MaintenanceEvent::package_update_applied:return "Verified package update marker transaction complete";
        case MaintenanceEvent::package_update_not_applied:return "Package update not activated";
        case MaintenanceEvent::sound_library_ready:return "Verified nonmusical effect files ready";
        case MaintenanceEvent::sound_library_failed:return "Sound library operation not completed";
        case MaintenanceEvent::online_admitted:return "Ordinary authenticated multiplayer admitted (protocol)";
        case MaintenanceEvent::connection_failed:return "Connection did not reach gameplay";
        case MaintenanceEvent::connection_cancelled:return "Connection cancelled locally";
        case MaintenanceEvent::online_disconnected:return "Ordinary multiplayer disconnected locally";
        case MaintenanceEvent::catalog_legacy_candidate:return "Legacy resource path found; validate on gameplay admission";
    }
    return nullptr;
}
constexpr size_t log_cap=8192;
void read_log(const std::string& path,std::vector<std::string>& out,size_t limit){
    struct stat s{};if(!file_stat(path,s)||!S_ISREG(s.st_mode)||s.st_size<0||s.st_size>int64_t(log_cap))return;
    std::ifstream in(path);std::string line;
    while(std::getline(in,line)){
        if(line.size()>40||line.rfind("VLM1 ",0)!=0)continue;
        auto sep=line.find(' ',5);uint64_t kind=0,value=0;
        if(sep==line.npos||!number(line.substr(5,sep-5),kind)||kind>unsigned(MaintenanceEvent::catalog_legacy_candidate)||
           !number(line.substr(sep+1),value)||value>UINT32_MAX)continue;
        const auto* label=description(MaintenanceEvent(kind));if(!label)continue;
        std::string rendered=label;
        if(value)rendered+=" ("+std::to_string(value)+")";
        if(out.size()>=limit)out.erase(out.begin());
        out.push_back(std::move(rendered));
    }
}
}
PreviousSession LauncherRecovery::begin(uint32_t revision){
    if(started_||!revision||revision>65535||path_.empty()||path_.size()>220)return PreviousSession::unavailable;
    Record r[2]={load(path_+".a"),load(path_+".b")};const auto i=latest(r);
    const auto previous=i<0?(r[0].missing&&r[1].missing?PreviousSession::fresh:PreviousSession::unavailable):
          r[i].clean?PreviousSession::clean:PreviousSession::interrupted;
    if(previous==PreviousSession::unavailable)return previous;
    serial_=i<0?0:r[i].serial;revision_=revision;
    if(!publish(false))return PreviousSession::unavailable;
    started_=true;return previous;
}
bool LauncherRecovery::publish(bool clean){
    if(serial_==UINT64_MAX)return false;
    const std::string paths[]={path_+".a",path_+".b"};Record r[2]={load(paths[0]),load(paths[1])};
    const int i=latest(r);if((i>=0&&r[i].serial!=serial_)||(i<0&&serial_))return false;
    const int target=i<0?0:1-i;
    if(!r[target].valid&&!r[target].missing){
        if(i<0)return false;
        // Preserve damaged inactive record without blocking the last valid one.
        auto retained=paths[target]+".retained-"+std::to_string(serial_+1);struct stat st{};
        if(file_stat(retained,st)||errno!=ENOENT||rename(paths[target].c_str(),retained.c_str())!=0)return false;
    }
    auto bytes="VLR2 "+std::to_string(serial_+1)+" "+std::to_string(revision_)+" "+(clean?"clean":"running")+"\n";
    if(!write_record(paths[target],bytes,r[target].valid))return false;
    const auto checked=load(paths[target]);
    if(!checked.valid||checked.serial!=serial_+1||checked.revision!=revision_||checked.clean!=clean)return false;
    ++serial_;return true;
}
bool LauncherRecovery::finish(){
    if(!started_||!publish(true))return false;
    started_=false;return true;
}
bool append_maintenance_event(const std::string& path,MaintenanceEvent event,uint32_t value){
    if(!description(event)||path.empty()||path.size()>220)return false;
    auto row="VLM1 "+std::to_string(unsigned(event))+" "+std::to_string(value)+"\n";
    struct stat s{};
    if(file_stat(path,s)){
        if(!S_ISREG(s.st_mode)||s.st_size<0||uint64_t(s.st_size)>log_cap)return false;
        if(uint64_t(s.st_size)+row.size()>log_cap){
            const auto prior=path+".previous";struct stat older{};
            if(file_stat(prior,older)){
                if(!S_ISREG(older.st_mode)||older.st_size<0||older.st_size>int64_t(log_cap)||unlink(prior.c_str())!=0)return false;
            }else if(errno!=ENOENT)return false;
            if(rename(path.c_str(),prior.c_str())!=0)return false;
        }
    }else if(errno!=ENOENT)return false;
    int flags=O_WRONLY|O_CREAT|O_APPEND;
#ifdef O_NOFOLLOW
    flags|=O_NOFOLLOW;
#endif
    int fd=open(path.c_str(),flags,0600);if(fd<0)return false;
    bool ok=write(fd,row.data(),row.size())==ssize_t(row.size());if(close(fd)!=0)ok=false;return ok;
}
std::vector<std::string> maintenance_log(const std::string& path,size_t limit){
    std::vector<std::string> lines;
    limit=std::min<size_t>(64,limit);if(!limit)return lines;
    read_log(path+".previous",lines,limit);read_log(path,lines,limit);return lines;
}
}
