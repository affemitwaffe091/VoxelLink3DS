#pragma once
#include <string>
#include <array>
namespace mc {
constexpr unsigned instance_count=4;
inline const char* instance_label(unsigned index){
    switch(index){case 0:return "Default";case 1:return "Instance 1";case 2:return "Instance 2";case 3:return "Instance 3";default:return "Invalid";}
}
using InstanceNames=std::array<std::string,instance_count>;
inline InstanceNames default_instance_names(){
    InstanceNames a;for(unsigned i=0;i<instance_count;++i)a[i]=instance_label(i);return a;
}
inline bool valid_instance_name(const std::string& name){
    if(name.empty()||name.size()>28||name.front()==' '||name.back()==' ')return false;
    for(unsigned char c:name)if(c<32||c>126)return false;
    return true;
}
bool load_instance_names(const std::string& path,InstanceNames& names,bool& missing);
bool save_instance_names(const std::string& path,const InstanceNames& names);
std::string instance_settings_path(unsigned index);
std::string instance_servers_path(unsigned index);
// Selection only; no account, game assets or credentials. Existing default paths retained.
bool load_active_instance(const std::string& path,unsigned& index);
bool save_active_instance(const std::string& path,unsigned index);
}
