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
// Reuse section_position floor division, including negative positions.
void BlockEntityStore779::erase(int32_t x,int32_t y,int32_t z){
    auto it=records_.find({x,y,z});if(it==records_.end())return;
    bytes_-=charge(it->second);records_.erase(it);++revision_;
}
void BlockEntityStore779::erase_column(int32_t x,int32_t z){
    if(x<-1875000||x>1875000||z<-1875000||z>1875000)return;
    const auto min=std::numeric_limits<int32_t>::min();
    auto it=records_.lower_bound({x*16,min,min});
    bool changed=false;
    while(it!=records_.end()&&std::get<0>(it->first)<x*16+16){
        if(section_position(it->second.x,it->second.y,it->second.z).z==z){
            bytes_-=charge(it->second);it=records_.erase(it);changed=true;
        }else ++it;
    }if(changed)++revision_;
}
void BlockEntityStore779::clear(){
    if(!records_.empty())++revision_;
    records_.clear();bytes_=0;
}
bool BlockEntityStore779::update(const BlockEntity779& e){
    auto key=Key{e.x,e.y,e.z};auto prior=records_.find(key);
    size_t old=prior!=records_.end()?charge(prior->second):0,size=charge(e);
    if(e.tag.size()>65536||size>max_bytes_||bytes_-old>max_bytes_-size||
       (prior==records_.end()&&records_.size()>=max_records_)){
        erase(e.x,e.y,e.z);return false;
    }
    if(prior!=records_.end()&&prior->second.type==e.type&&prior->second.tag_retained==e.tag_retained&&prior->second.tag==e.tag)return true;
    records_.insert_or_assign(key,e);bytes_=bytes_-old+size;++revision_;return true;
}
bool BlockEntityStore779::replace_column(int32_t x,int32_t z,const std::vector<BlockEntity779>& entries,bool complete){
    // Refuse an incomplete column rather than displaying stale/partial metadata.
    erase_column(x,z);if(!complete||entries.size()>max_records_-records_.size())return false;
    size_t add=0;std::set<Key> seen;
    for(const auto& e:entries){
        auto pos=section_position(e.x,e.y,e.z);auto size=charge(e);
        if(pos.x!=x||pos.z!=z||e.tag.size()>65536||size>max_bytes_||add>max_bytes_-size||!seen.emplace(e.x,e.y,e.z).second)return false;
        add+=size;
    }
    if(add>max_bytes_-bytes_)return false;
    for(const auto& e:entries)records_.emplace(Key{e.x,e.y,e.z},e);
    bytes_+=add;if(!entries.empty())++revision_;return true;
}
void ClientSession::close(){
    socket_.close();protocol_.close();gameplay_wire_.reset();lighting_.clear();block_entities_.clear();block_emission={};
    if(game_)game_->set_emitter(nullptr,nullptr);
    world_=nullptr;game_=nullptr;registries_=nullptr;fixture_mode_=false;ready_sent_=false;
}
void ClientSession::fail_callback(const char* err){if(!callback_failed_)error_=err;callback_failed_=true;}
bool ClientSession::begin_status(const Endpoint& e,int timeout_ms){
    close();protocol_=Protocol{};error_.clear();callback_failed_=false;
    columns_.clear();columns_received_=columns_retired_=peak_columns_=0;
    unchanged_sections_=unchanged_blocks_=lighting_refusals_=block_entity_refusals_=0;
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
    protocol_.on_light=[this](int32_t x,int32_t z,int32_t base_y,const std::vector<SectionLightPatch>& patch){
        if(callback_failed_)return;
        std::vector<SectionPos> changed;
        if(!lighting_.apply_column(x,z,base_y,patch,changed)){
            ++lighting_refusals_;
            // Packet was fully validated before callback. Drop affected old
            // metadata on bounded-cache refusal rather than render stale light.
            lighting_.erase_column(x,z,&changed);
        }
        for(auto pos:changed)if(light_changed)light_changed(pos);
    };
    protocol_.on_biomes=[this](SectionPos pos,const SectionBiomes& values){
        if(callback_failed_||!world_||!world_->has_section(pos))return;
        bool changed=false;
        if(!lighting_.set_biomes(pos,values,changed)){++lighting_refusals_;if(lighting_.erase_biomes(pos)&&light_changed)light_changed(pos);return;}
        if(changed&&light_changed)light_changed(pos);
    };
    protocol_.on_block_entities=[this](int32_t x,int32_t z,const std::vector<BlockEntity779>& values,bool complete){
        if(callback_failed_||!world_)return;
        if(!block_entities_.replace_column(x,z,values,complete))++block_entity_refusals_;
    };
    protocol_.on_block_entity=[this](const BlockEntity779& e){
        if(callback_failed_||!world_||!world_->has_section(section_position(e.x,e.y,e.z)))return;
        if(!block_entities_.update(e))++block_entity_refusals_;
    };
    protocol_.on_column=[this](int32_t x,int32_t z,size_t count){
        if(callback_failed_||!world_||count!=protocol_.sections_per_column())return;
        columns_.emplace(x,z);++columns_received_;peak_columns_=std::max(peak_columns_,columns_.size());
    };
    protocol_.on_forget=[this](int32_t x,int32_t z){
        if(callback_failed_||!world_)return;
        std::vector<SectionPos> removed;
        lighting_.erase_column(x,z);block_entities_.erase_column(x,z);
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
        const auto old=world_->block(x,y,z);
        if(old==state){++unchanged_blocks_;return;}
        if(!world_->set_block(x,y,z,state)){fail_callback("world update budget rejected");return;}
        uint8_t before=0,after=0;
        if(block_emission&&block_emission(old,before)&&block_emission(state,after)&&before<=15&&after<=15&&before!=after){
            std::vector<SectionPos> stale;
            if(lighting_.invalidate_block_light(x,y,z,std::max(before,after),stale))
                for(auto changed:stale)if(light_changed)light_changed(changed);
        }
        // Cannot infer a retained block entity type from an arbitrary state ID.
        // Retire stale metadata until the next authoritative block-entity update.
        block_entities_.erase(x,y,z);

        if(block_changed)block_changed(x,y,z);
        else if(section_changed)section_changed(pos);
    };
    protocol_.on_world_reset=[this](bool clear_registry){
        retire_world(clear_registry);
        if(callback_failed_||!game_)return;
        game_->reset();game_->set_emitter(emit,this);gameplay_wire_.reset();
    };
    protocol_.on_respawn=[this](uint8_t keep){
        if(callback_failed_||!game_)return;
        if(!game_->reset_dimension(keep)||!gameplay_wire_.reset_dimension(keep)){fail_callback("respawn retention rejected");return;}
        retire_world(false);

    };
    protocol_.on_packet=[this](State phase,uint32_t id,const Bytes& b){packet(phase,id,b);};
    return true;
}
void ClientSession::retire_world(bool clear_registry){
    if(callback_failed_||!world_||!game_)return;
    ++world_generation_;
    columns_retired_+=columns_.size();columns_.clear();lighting_.clear();block_entities_.clear();
    while(!world_->sections().empty()){auto pos=world_->sections().begin()->first;world_->erase_section(pos);if(section_changed)section_changed(pos);}
    if(clear_registry){block_emission={};if(registries_)registries_->clear();}
    ready_sent_=false;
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
    if(get_var(b,pos,t)!=Read::ok||t>0x7fffffffu||!number<double,uint64_t>(b,pos,where.x)||!number<double,uint64_t>(b,pos,where.y)||!number<double,uint64_t>(b,pos,where.z)||!number<double,uint64_t>(b,pos,velocity.x)||!number<double,uint64_t>(b,pos,velocity.y)||!number<double,uint64_t>(b,pos,velocity.z)||!number<float,uint32_t>(b,pos,yaw)||!number<float,uint32_t>(b,pos,pitch)||!number<uint32_t,uint32_t>(b,pos,flags)||pos!=b.size()||flags>511u){
        fail_callback("unsupported teleport velocity or flags");return;
    }
    if(!game_->server_teleport_motion(static_cast<int32_t>(t),where,velocity,yaw,pitch,uint16_t(flags)))fail_callback("teleport rejected");
}
bool ClientSession::emit(void* self,const GameplayEvent& e){return static_cast<ClientSession*>(self)->event(e);}
bool ClientSession::event(const GameplayEvent& e){
    if(callback_failed_||!fixture_mode_||protocol_.state()!=State::play)return false;
    if(e.kind==EventKind::teleport_confirm){
        if(!game_)return false;
        const auto& p=game_->player(); // already resolved relative teleport flags
        return protocol_.send_teleport_confirm(static_cast<uint32_t>(e.value),p.position.x,p.position.y,p.position.z,p.yaw,p.pitch);
    }
    if(e.kind==EventKind::movement){
        const auto& p=e.player;const auto& i=e.input;
        return protocol_.send_move(p.position.x,p.position.y,p.position.z,p.yaw,p.pitch,p.on_ground,p.horizontal_collision)&&
            protocol_.send_player_input(i.forward>0,i.forward<0,i.strafe<0,i.strafe>0,i.jump,i.sneak,i.sprint)&&
            protocol_.send_tick_end();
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
