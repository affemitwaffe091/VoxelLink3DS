#pragma once
#include "app_endpoint.hpp"
namespace mc {
enum class TransferPromptKey {none,accept,decline,toggle_mapping,touch};
enum class TransferPromptChoice {none,approve,decline};
// UI-only reviewed offer. Never executes a connection, supplies credentials,
// forwards cookies, changes server profiles or infers server compatibility.
struct TransferPromptUi {
    Endpoint destination{};
    uint64_t generation=0;
    bool visible=false,standard_world=false;
    TransferPromptChoice choice=TransferPromptChoice::none;
    void close(){*this={};}
    bool sync(const Endpoint& endpoint,uint64_t conn){
        if(!conn||endpoint.host.empty()||!endpoint.port||!endpoint.explicit_port){close();return false;}
        if(!visible||generation!=conn||destination.host!=endpoint.host||destination.port!=endpoint.port){
            close();destination=endpoint;generation=conn;visible=true;
        }
        return true;
    }
    void input(TransferPromptKey key,int x=-1,int y=-1){
        if(!visible)return;
        if(key==TransferPromptKey::decline||(key==TransferPromptKey::touch&&y>=200&&x<154)){choice=TransferPromptChoice::decline;return;}
        if(choice!=TransferPromptChoice::none)return;
        if(key==TransferPromptKey::toggle_mapping||(key==TransferPromptKey::touch&&y>=133&&y<174)){standard_world=!standard_world;return;}
        if(key==TransferPromptKey::accept||(key==TransferPromptKey::touch&&y>=200&&x>=154))choice=TransferPromptChoice::approve;
    }
};
}
