#include "client_session.hpp"
#include <array>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <limits>
namespace mc {
namespace {
// Standard network bits interpreted as floating values, with finite validation.
template<class T,class U> bool number(const Bytes& b,size_t& pos,T& out){
    static_assert(sizeof(T)==sizeof(U));
    if(pos>b.size()||b.size()-pos<sizeof(U))return false;
    U bits=0;for(size_t i=0;i<sizeof(U);++i)bits=(bits<<8)|b[pos++];
    std::memcpy(&out,&bits,sizeof(out));return true;
}
}
void ClientSession::close(){
    socket_.close();protocol_.close();gameplay_wire_.reset();
    if(game_)game_->set_emitter(nullptr,nullptr);
    world_=nullptr;game_=nullptr;registries_=nullptr;fixture_mode_=false;ready_sent_=false;
}
void ClientSession::fail_callback(const char* err){if(!callback_failed_)error_=err;callback_failed_=true;}
bool ClientSession::begin_status(const Endpoint& e,int timeout_ms){
    close();protocol_=Protocol{};error_.clear();callback_failed_=false;
    columns_.clear();columns_received_=columns_retired_=peak_columns_=0;
    unchanged_sections_=unchanged_blocks_=0;
    if(!protocol_.begin_status(e.host,e.port)){error_="invalid status request";close();return false;}
    if(!socket_.connect(e.host,e.port,timeout_ms)){error_=socket_.error();close();return false;}
    return true;
}
bool ClientSession::begin_fixture(World& w,Gameplay& g,ModRegistry& r){
    if(!protocol_.verified_fixture()){error_="explicit private synthetic fixture required";return false;}
    if(w.section_count()!=0||r.entry_count()!=0){error_="fixture requires empty world and registry";return false;}
    socket_.close();Protocol verified=std::move(protocol_);protocol_=Protocol{};error_.clear();callback_failed_=false;
    if(!protocol_.begin_fixture_login(verified)||!socket_.connect_fixture(verified)){
        error_=protocol_.error().empty()?socket_.error():protocol_.error();close();return false;
    }
    world_=&w;game_=&g;registries_=&r;fixture_mode_=true;ready_sent_=false;g.reset();g.set_emitter(emit,this);
    protocol_.validate_registry=[this](const std::string& key,const std::vector<std::string>& names){
        if(callback_failed_||!registries_||!registries_->replace_ordered(key,names)){fail_callback("registry budget or identity rejected");return false;}return true;
    };
    protocol_.on_section=[this](int32_t x,int32_t y,int32_t z,const uint32_t* states,size_t count){
        if(callback_failed_)return;
        SectionPos pos{x,y,z};
        if(world_&&states&&count==SECTION_VOLUME){
            if(const auto* old=world_->section(pos)){
                size_t i=0;while(i<count&&old->at(i)==states[i])++i;
                if(i==count){++unchanged_sections_;return;}
            }
        }
        if(!world_||!world_->put_section(pos,states,count)){fail_callback("world section budget or shape rejected");return;}
        if(section_changed)section_changed(pos);
    };
    protocol_.on_column=[this](int32_t x,int32_t z,size_t count){
        if(callback_failed_||!world_||count!=protocol_.sections_per_column())return;
        columns_.emplace(x,z);++columns_received_;peak_columns_=std::max(peak_columns_,columns_.size());
    };
    protocol_.on_forget=[this](int32_t x,int32_t z){
        if(callback_failed_||!world_)return;
        std::vector<SectionPos> removed;
        const auto& sections=world_->sections();
        const auto min=std::numeric_limits<int32_t>::min();
        // SectionPos sorts X first. Inspect only this X slab, never the entire streamed world.
        for(auto it=sections.lower_bound({x,min,min});it!=sections.end()&&it->first.x==x;++it)
            if(it->first.z==z)removed.push_back(it->first);
        for(auto pos:removed){world_->erase_section(pos);if(section_changed)section_changed(pos);}
        columns_retired_+=columns_.erase({x,z});
    };
    protocol_.on_block=[this](int32_t x,int32_t y,int32_t z,uint32_t state){
        if(callback_failed_||!world_)return;
        auto pos=section_position(x,y,z);
        // Ignore unloaded sections; never manufacture a partial section from one update.
        if(!world_->has_section(pos))return;
        if(world_->block(x,y,z)==state){++unchanged_blocks_;return;}
        if(!world_->set_block(x,y,z,state)){fail_callback("world update budget rejected");return;}
        if(block_changed)block_changed(x,y,z);
        else if(section_changed)section_changed(pos);
    };
    protocol_.on_world_reset=[this](bool clear_registry){
        if(callback_failed_||!world_||!game_)return;
        columns_retired_+=columns_.size();columns_.clear();
        while(!world_->sections().empty()){auto pos=world_->sections().begin()->first;world_->erase_section(pos);if(section_changed)section_changed(pos);}
        if(clear_registry&&registries_)registries_->clear();
        game_->reset();game_->set_emitter(emit,this);gameplay_wire_.reset();ready_sent_=false;
    };
    protocol_.on_packet=[this](State phase,uint32_t id,const Bytes& b){packet(phase,id,b);};
    return true;
}
void ClientSession::packet(State phase,uint32_t id,const Bytes& b){
    if(callback_failed_||!game_||phase!=State::play)return;
    if(id!=p779::client_teleport){
        const auto result=gameplay_wire_.apply(id,b,*game_);
        if(result==GameplayWireResult::malformed||result==GameplayWireResult::limit)fail_callback("invalid gameplay payload or state budget");
        // Unsupported optional components invalidate relevant action eligibility in adapter, never fabricate a response.
        return;
    }
    size_t pos=0;uint32_t t=0,flags=0;Vec3 where{},velocity{};float yaw=0,pitch=0;
    if(get_var(b,pos,t)!=Read::ok||t>0x7fffffffu||!number<double,uint64_t>(b,pos,where.x)||!number<double,uint64_t>(b,pos,where.y)||!number<double,uint64_t>(b,pos,where.z)||!number<double,uint64_t>(b,pos,velocity.x)||!number<double,uint64_t>(b,pos,velocity.y)||!number<double,uint64_t>(b,pos,velocity.z)||!number<float,uint32_t>(b,pos,yaw)||!number<float,uint32_t>(b,pos,pitch)||!number<uint32_t,uint32_t>(b,pos,flags)||pos!=b.size()||flags>31u||velocity.x!=0||velocity.y!=0||velocity.z!=0){
        fail_callback("unsupported teleport velocity or flags");return;
    }
    if(!game_->server_teleport(static_cast<int32_t>(t),where,yaw,pitch,uint8_t(flags)))fail_callback("teleport rejected");
}
bool ClientSession::emit(void* self,const GameplayEvent& e){return static_cast<ClientSession*>(self)->event(e);}
bool ClientSession::event(const GameplayEvent& e){
    if(callback_failed_||!fixture_mode_||protocol_.state()!=State::play)return false;
    if(e.kind==EventKind::teleport_confirm)return protocol_.send_teleport_confirm(static_cast<uint32_t>(e.value));
    if(e.kind==EventKind::movement){
        const auto& p=e.player;const auto& i=e.input;
        return protocol_.send_move(p.position.x,p.position.y,p.position.z,p.yaw,p.pitch,p.on_ground,p.horizontal_collision)&&
            protocol_.send_player_input(i.forward>0,i.forward<0,i.strafe<0,i.strafe>0,i.jump,i.sneak,i.sprint);
    }
    uint32_t id=0;Bytes bytes;
    return encode_gameplay779(e,id,bytes)&&protocol_.send_play_packet(id,bytes);
}
bool ClientSession::fixture_ready(){
    if(!fixture_mode_||ready_sent_||callback_failed_||!game_||!game_->ready()||!world_||!world_->section_count())return false;
    ready_sent_=protocol_.send_player_loaded();return ready_sent_;
}
StreamCoverage ClientSession::stream_coverage(int32_t cx,int32_t cz,unsigned radius)const {
    StreamCoverage result{};
    result.advertised_radius=protocol_.advertised_radius();result.sections_per_column=protocol_.sections_per_column();
    result.total_columns=columns_.size();result.columns_received=columns_received_;result.columns_retired=columns_retired_;result.peak_columns=peak_columns_;
    if(radius>8||cx<-1875000||cx>1875000||cz<-1875000||cz>1875000)return result;
    result.expected_columns=size_t(2*radius+1)*(2*radius+1);
    for(int32_t z=cz-int32_t(radius);z<=cz+int32_t(radius);++z)
        for(int32_t x=cx-int32_t(radius);x<=cx+int32_t(radius);++x)
            result.loaded_columns+=columns_.count({x,z});
    result.missing_columns=result.expected_columns-result.loaded_columns;
    result.outside_columns=result.total_columns-result.loaded_columns;
    result.expected_sections=result.expected_columns*result.sections_per_column;
    result.loaded_sections=result.loaded_columns*result.sections_per_column;
    return result;
}
bool ClientSession::pump(){
    if(!socket_.active())return false;
    const bool ok=socket_.pump(protocol_);
    if(callback_failed_){close();return false;}
    if(!ok){error_=protocol_.error().empty()?socket_.error():protocol_.error();close();return false;}
    return true;
}
}
