#include <set>
#include "client_session.hpp"
#include "block_entity_visuals.hpp"
#include "vanilla_registry_names.hpp"
#include "connection_dial.hpp"
#include "dns_srv.hpp"
#include "version_mapping.hpp"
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
    retire_fabric_767(true);
    transfer_={};clear_sign_editor();book_reader_={};maps_.clear();map_refusals_=0;
    suggestions_={};suggestions_ready_=false;suggestion_input_.clear();viewed_recipes_.clear();plugins_={};native_extension_.clear();server_links_={};server_dialog_={};dialog_registry_.clear();
    socket_.close();protocol_.close();gameplay_wire_.reset();lighting_.clear();block_entities_.clear();block_emission={};
    if(game_){game_->set_banner_queries(nullptr,nullptr,nullptr);game_->set_trim_queries(nullptr,nullptr,nullptr);game_->set_potion_name_query(nullptr);game_->set_cooldown_item_name_query(nullptr);game_->set_emitter(nullptr,nullptr);}
    world_=nullptr;game_=nullptr;registries_=nullptr;fixture_mode_=false;online_mode_=false;ready_sent_=false;
}
bool ClientSession::set_client_preferences(const ClientPreferences779& p){
    if(!protocol_.set_client_preferences(p))return false;
    preferences_=p;return true;
}
void ClientSession::bind_banner_queries(){
    if(!game_)return;
    game_->set_banner_queries([](void* context,uint32_t id,std::string& out){
        const auto* self=static_cast<ClientSession*>(context);
        const auto* entry=self->registries_?self->registries_->find_id("minecraft:banner_pattern",id):nullptr;
        if(!entry)return false;
        out=entry->name;return true;
    },[](void* context,const std::string& name,std::vector<uint32_t>& out){
        const auto* self=static_cast<ClientSession*>(context);
        const auto& tags=self->protocol_.registry_tags();
        auto registry=tags.find("minecraft:banner_pattern");if(registry==tags.end())return false;
        auto tag=registry->second.find(name);if(tag==registry->second.end()||tag->second.size()>256)return false;
        out=tag->second;return true;
    },this);
    game_->set_potion_name_query([](void* context,uint32_t id,std::string& out){
        const auto* self=static_cast<ClientSession*>(context);const auto* row=self->registries_?self->registries_->find_id("minecraft:potion",id):nullptr;
        if(row){out=row->name;return true;}
        if(self->protocol_.selected_protocol()!=778&&self->protocol_.selected_protocol()!=779)return false;
        const auto name=canonical_potion_name_779(id);if(name.empty())return false;
        out.assign(name);return true;
    },this);
    game_->set_cooldown_item_name_query([](void* context,uint32_t id,std::string& out){
        const auto* self=static_cast<ClientSession*>(context);if(self->protocol_.selected_protocol()!=778&&self->protocol_.selected_protocol()!=779)return false;
        const auto name=canonical_item_name_779(id);if(name.empty())return false;
        out.assign(name);return true;
    },this);
    game_->set_trim_queries([](void* context,uint32_t id,std::string& out){
        const auto* self=static_cast<ClientSession*>(context);const auto* row=self->registries_?self->registries_->find_id("minecraft:trim_material",id):nullptr;
        if(!row)return false;
        out=row->name;return true;
    },[](void* context,uint32_t id,std::string& out){
        const auto* self=static_cast<ClientSession*>(context);const auto* row=self->registries_?self->registries_->find_id("minecraft:trim_pattern",id):nullptr;
        if(!row)return false;
        out=row->name;return true;
    },this);
}
void ClientSession::fail_callback(const char* err){if(!callback_failed_)error_=err;callback_failed_=true;}
bool ClientSession::prepare_status(const Endpoint& e,bool ping){
    close();protocol_=Protocol{};error_.clear();callback_failed_=false;sound_refusals_=0;particle_refusals_=0;
    columns_.clear();columns_received_=columns_retired_=peak_columns_=0;
    unchanged_sections_=unchanged_blocks_=lighting_refusals_=block_entity_refusals_=0;
    if(!protocol_.begin_status(e.host,e.port,ping)){error_="invalid status request";close();return false;}
    return true;
}
bool ClientSession::begin_status(const Endpoint& e,int timeout_ms,bool ping){
    if(!prepare_status(e,ping))return false;
    Endpoint transport=e;if(!e.explicit_port&&resolve_minecraft_srv(e,transport)==SrvResult::refused){error_="DNS SRV declares service unavailable";close();return false;}
    if(!socket_.connect(transport.host,transport.port,timeout_ms)){error_=socket_.error();close();return false;}
    return true;
}
bool ClientSession::begin_status_preconnected(const Endpoint& endpoint,ConnectionDialJob& job,uint64_t generation,bool ping){
    if(!job.matches(endpoint,generation)){error_="No matching completed connection";return false;}
    if(!job.ready()){error_=job.error().empty()?"Connection not ready":job.error();return false;}
    if(!prepare_status(endpoint,ping))return false;
    if(!job.adopt(socket_,endpoint,generation)){error_="Connection expired before adoption";close();return false;}
    return true;
}
bool ClientSession::begin_fixture(World& w,Gameplay& g,ModRegistry& r){
    if(!protocol_.verified_fixture()){error_="explicit private synthetic fixture required";return false;}
    if(w.section_count()!=0||r.entry_count()!=0){error_="fixture requires empty world and registry";return false;}
    socket_.close();Protocol verified=std::move(protocol_);protocol_=Protocol{};error_.clear();callback_failed_=false;
    if(!protocol_.begin_fixture_login(verified)||!socket_.connect_fixture(verified)){
        error_=protocol_.error().empty()?socket_.error():protocol_.error();close();return false;
    }
    return attach_gameplay(w,g,r,true);
}
bool ClientSession::prepare_online(const Endpoint& endpoint,OnlineJoin779& provider,const World& w,const ModRegistry& r,bool local,uint32_t requested_protocol){
    if(!local||w.section_count()!=0||r.entry_count()!=0){error_="explicit online connection requires empty world and registry";return false;}
    // A matched status probe selects the actual advertised adapter. Explicit
    // requested versions must agree with the matched advertisement; never
    // use an unrelated or stale endpoint's result.
    uint32_t selected=requested_protocol?requested_protocol:protocol_version;
    if(protocol_.status_endpoint_matches(endpoint.host,endpoint.port)){
        ServerStatus info;
        if(!protocol_.server_status(info)||!version_capability(uint32_t(info.protocol)).playable()||
           (requested_protocol&&requested_protocol!=uint32_t(info.protocol))){error_="No matching native Java protocol adapter";return false;}
        selected=uint32_t(info.protocol);
    }
    bool playable=version_capability(selected).playable();
#if defined(VOXELLINK_ADAPTER_QA) && !defined(__3DS__)
    playable|=(selected==767||selected==777||selected==774)&&endpoint.host=="127.0.0.1";
#endif
    if(!playable){error_="Unsupported native Java protocol adapter";return false;}
    close();protocol_=Protocol{};error_.clear();callback_failed_=false;sound_refusals_=0;particle_refusals_=0;
    columns_.clear();columns_received_=columns_retired_=peak_columns_=0;
    unchanged_sections_=unchanged_blocks_=lighting_refusals_=block_entity_refusals_=0;
    if(!protocol_.set_client_preferences(preferences_)){error_="Invalid client preferences";close();return false;}
    if(!protocol_.begin_online_login(endpoint.host,endpoint.port,provider,local,selected)){error_=protocol_.error();close();return false;}
    return true;
}
bool ClientSession::begin_online(const Endpoint& endpoint,OnlineJoin779& provider,World& w,Gameplay& g,ModRegistry& r,bool local,int timeout,uint32_t requested_protocol){
    if(!prepare_online(endpoint,provider,w,r,local,requested_protocol))return false;
    Endpoint transport=endpoint;if(!endpoint.explicit_port&&resolve_minecraft_srv(endpoint,transport)==SrvResult::refused){error_="DNS SRV declares service unavailable";close();return false;}
    if(!socket_.connect_online(protocol_,timeout,transport.host,transport.port)){error_=protocol_.error().empty()?socket_.error():protocol_.error();close();return false;}
    return attach_gameplay(w,g,r,false);
}
bool ClientSession::begin_online_preconnected(const Endpoint& endpoint,ConnectionDialJob& job,uint64_t generation,OnlineJoin779& provider,World& w,Gameplay& g,ModRegistry& r,bool local,uint32_t requested_protocol){
    if(!job.matches(endpoint,generation)){error_="No matching completed connection";return false;}
    if(!job.ready()){error_=job.error().empty()?"Connection not ready":job.error();return false;}
    if(!prepare_online(endpoint,provider,w,r,local,requested_protocol))return false;
    if(!job.adopt(socket_,endpoint,generation)||!socket_.activate_online(protocol_)){error_=socket_.error().empty()?"Connection expired before adoption":socket_.error();close();return false;}
    return attach_gameplay(w,g,r,false);
}
bool ClientSession::attach_gameplay(World& w,Gameplay& g,ModRegistry& r,bool fixture){
    if(pack_connection_generation_==UINT64_MAX){error_="connection generation exhausted";close();return false;}
    ++pack_connection_generation_;
    if(!gameplay_wire_.set_protocol(protocol_.selected_protocol())){error_="Unsupported gameplay adapter";close();return false;}
    native_extension_.begin(pack_connection_generation_,native_notices_enabled_&&!fixture);
    if(pack_review_enabled_&&!protocol_.enable_pack_review(pack_connection_generation_)){error_="pack review initialization failed";close();return false;}
    world_=&w;game_=&g;registries_=&r;fixture_mode_=fixture;online_mode_=!fixture;ready_sent_=false;g.reset();g.set_emitter(emit,this);bind_banner_queries();
    protocol_.validate_registry=[this](const std::string& key,const std::vector<std::string>& names){
        if(callback_failed_||!registries_)return false;
        RegistryDomain domain{};bool accepted=false;
        if((protocol_.selected_protocol()==767||protocol_.selected_protocol()==777||protocol_.selected_protocol()==774)&&registry_domain_for_name(key,domain)){
            std::vector<ModEntry> mapped;mapped.reserve(names.size());
            for(size_t i=0;i<names.size();++i){uint32_t id;if(!protocol_.registry_mapping().inbound(domain,uint32_t(i),id)){fail_callback("Unsupported static registry version mapping");return false;}mapped.push_back({id,names[i]});}
            accepted=registries_->replace(key,mapped);
        }else accepted=registries_->replace_ordered(key,names);
        if(!accepted){std::string reason="Registry limit "+key;
            if(!valid_mod_id(key))reason="Invalid registry "+key;
            else{
                std::set<std::string_view> seen;
                for(const auto& name:names){
                    if(!valid_mod_id(name)){reason="Invalid ID "+name;break;}
                    if(!seen.insert(name).second){reason="Duplicate ID "+name;break;}
                }
            }
            fail_callback(reason.c_str());return false;}return true;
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
        if(sign_editor_.revision&&section_position(sign_editor_.target.pos.x,sign_editor_.target.pos.y,sign_editor_.target.pos.z).x==x&&section_position(sign_editor_.target.pos.x,sign_editor_.target.pos.y,sign_editor_.target.pos.z).z==z)capture_sign_editor();
    };
    protocol_.on_block_entity=[this](const BlockEntity779& e){
        if(callback_failed_||!world_||!world_->has_section(section_position(e.x,e.y,e.z)))return;
        if(!block_entities_.update(e))++block_entity_refusals_;
        const auto& target=sign_editor_.target.pos;if(sign_editor_.revision&&target.x==e.x&&target.y==e.y&&target.z==e.z)capture_sign_editor();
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
    protocol_.on_transfer=[this](const std::string& host,uint16_t port){
        if(!online_mode_||fixture_mode_||!protocol_.online_authorized()||!pack_connection_generation_)return false;
        Endpoint endpoint;if(!parse_endpoint(host+":"+std::to_string(port),endpoint)||!endpoint.explicit_port)return false;
        if(transfer_.connection_generation)return transfer_.connection_generation==pack_connection_generation_&&transfer_.destination.host==endpoint.host&&transfer_.destination.port==endpoint.port;
        transfer_={std::move(endpoint),pack_connection_generation_};return true;
    };
    protocol_.on_dialog_registry=[this](const std::vector<std::pair<uint32_t,Bytes>>& rows){
        std::map<uint32_t,ServerDialog779> next;size_t total=0;
        for(const auto& row:rows){
            ServerDialog779 dialog;if(!decode_server_dialog779(row.second,dialog,decode_plain_notice779))continue;
            const size_t size=dialog.title.size()+dialog.body.size()+dialog.close_label.size()+dialog.limitation.size();
            if(next.size()>=128||size>128*1024-total)break;
            total+=size;next.emplace(row.first,std::move(dialog));
        }
        dialog_registry_=std::move(next);
    };
    protocol_.on_world_reset=[this](bool clear_registry){
        if(clear_registry&&fabric_session_){
            retire_fabric_767(false);
            if(!fabric_session_->reconfigure(connection_generation())){fail_callback("Fabric reconfiguration rejected");return;}
        }
        if(clear_registry){server_links_={};server_dialog_={};dialog_registry_.clear();native_extension_.begin(pack_connection_generation_,native_notices_enabled_&&online_mode_);maps_.clear();map_refusals_=0;viewed_recipes_.clear();}
        retire_world(clear_registry);
        if(callback_failed_||!game_)return;
        game_->reset();game_->set_emitter(emit,this);bind_banner_queries();gameplay_wire_.reset();
    };
    protocol_.on_respawn=[this](uint8_t keep){
        if(callback_failed_||!game_)return;
        if(!game_->reset_dimension(keep)||!gameplay_wire_.reset_dimension(keep)){fail_callback("respawn retention rejected");return;}
        retire_world(false);
        if(fabric_session_){
            if(!fabric_hooks_.world||!fabric_hooks_.world(fabric_hooks_.user,connection_generation(),world_generation_)){fail_callback("Native Fabric world binding rejected");return;}
            if(fabric_hooks_.recipes)fabric_hooks_.recipes(fabric_hooks_.user,gameplay_wire_.legacy_recipe_catalog(),connection_generation(),world_generation_);
        }
    };
    protocol_.on_packet=[this](State phase,uint32_t id,const Bytes& b){packet(phase,id,b);};
    return true;
}
void ClientSession::retire_world(bool clear_registry){
    if(callback_failed_||!world_||!game_)return;
    clear_sign_editor();book_reader_={};server_dialog_={};++world_generation_;
    columns_retired_+=columns_.size();columns_.clear();lighting_.clear();block_entities_.clear();
    while(!world_->sections().empty()){auto pos=world_->sections().begin()->first;world_->erase_section(pos);if(section_changed)section_changed(pos);}
    if(clear_registry){block_emission={};if(registries_)registries_->clear();}
    ready_sent_=false;
}
void ClientSession::plugin_packet(ModPhase phase,const Bytes& b){
    size_t at=0;uint32_t count=0;if(get_var(b,at,count)!=Read::ok||!count||count>256||count>b.size()-at)return;
    const std::string channel(reinterpret_cast<const char*>(b.data()+at),count);at+=count;
    if(fabric_session_){
        FabricReply767 reply;
        const auto fp=phase==ModPhase::configuration?FabricPhase767::configuration:FabricPhase767::play;
        auto outcome=fabric_session_->receive(connection_generation(),fp,channel,b.data()+at,b.size()-at,reply);
        if(outcome==FabricPayloadResult767::rejected){fail_callback("Fabric registry or native module payload rejected");return;}
        if(outcome==FabricPayloadResult767::handled){
            if(!reply.channel.empty()&&!send_fabric_reply_767(reply,fp))fail_callback("Fabric negotiated response failed");
            return;
        }
    }
    if(channel=="minecraft:brand"){
        uint32_t n=0;if(get_var(b,at,n)!=Read::ok||n>128||n!=b.size()-at){++plugins_.rejected_payloads;return;}
        plugins_.brand=printable_preview(std::string(reinterpret_cast<const char*>(b.data()+at),n),128);return;
    }
    if(channel=="minecraft:register"||channel=="minecraft:unregister"){
        // Legacy plugin register lists are NUL-delimited identifiers, not
        // capability acknowledgements. Treat them only as observations.
        std::set<std::string> update;
        while(at<b.size()){
            const auto begin=at;while(at<b.size()&&b[at])++at;
            if(at-begin>256||at==begin||update.size()>=256){++plugins_.rejected_payloads;return;}
            std::string name(reinterpret_cast<const char*>(b.data()+begin),at-begin);
            if(!valid_mod_id(name)||!update.insert(name).second){++plugins_.rejected_payloads;return;}
            if(at<b.size())++at;
        }
        auto next=plugins_.registered_channels;
        for(const auto& name:update){if(channel=="minecraft:register")next.insert(name);else next.erase(name);}
        if(next.size()>256){++plugins_.rejected_payloads;return;}
        plugins_.registered_channels=std::move(next);return;
    }
    ModDispatch outcome=ModDispatch::unsupported;
    if(channel==native_capability_channel||channel==native_notice_channel||channel=="fabric:mod_protocol/request/v1"){
        auto native=native_extension_.receive(connection_generation(),phase,b,notice_clock_ms()/50);
        outcome=native.dispatch;
        if(native.has_reply&&!send_mod_payload(native_extension_.channels(),phase,native_capability_channel,native.reply,connection_generation()))outcome=ModDispatch::rejected;
        if(channel=="fabric:mod_protocol/request/v1"&&outcome==ModDispatch::unsupported&&mod_payload)outcome=mod_payload(phase,b);
    }else if(mod_payload)outcome=mod_payload(phase,b);
    if(outcome==ModDispatch::unsupported){if(plugins_.unsupported_payloads<1000000)++plugins_.unsupported_payloads;plugins_.last_unsupported_channel=channel;}
    else if(outcome==ModDispatch::rejected){++plugins_.rejected_payloads;const std::string detail="Native mod payload rejected: "+channel;fail_callback(detail.c_str());}
}
void ClientSession::retire_fabric_767(bool disconnect){
    if(fabric_session_&&fabric_hooks_.retire)fabric_hooks_.retire(fabric_hooks_.user,connection_generation(),world_generation_,disconnect);
    if(disconnect){fabric_session_.reset();fabric_owner_.reset();fabric_hooks_={};}
}
bool ClientSession::send_fabric_reply_767(const FabricReply767& reply,FabricPhase767 phase){
    if(!fabric_session_||reply.channel.empty())return false;
    const bool sent=protocol_.send_custom_payload(phase==FabricPhase767::configuration?State::config:State::play,reply.channel,reply.bytes);
    return fabric_session_->reply_sent(connection_generation(),reply,sent);
}
bool ClientSession::send_fabric_payload_767(uint64_t generation,FabricPhase767 phase,std::string_view module,std::string_view channel,const Bytes& bytes){
    if(!fabric_session_||!online_mode_||!protocol_.online_authorized()||!active()||!fabric_session_->send_permitted(generation,phase,module,channel,bytes.size()))return false;
    return protocol_.send_custom_payload(phase==FabricPhase767::configuration?State::config:State::play,std::string(channel),bytes);
}
bool ClientSession::send_mod_payload(const ChannelRegistry& channels,ModPhase phase,const std::string& channel,const Bytes& payload,uint64_t connection){
    if(connection!=connection_generation()||!active()||!online_mode_||payload.size()>mod_max_payload)return false;
    const auto& active=channels.active();
    if(std::none_of(active.begin(),active.end(),[&](const ChannelOffer& entry){return entry.id==channel&&(entry.phases&uint8_t(phase));}))return false;
    return protocol_.send_custom_payload(phase==ModPhase::configuration?State::config:State::play,channel,payload);
}
bool ClientSession::pending_server_dialog(ServerDialog779& out)const{
    if(!active()||!server_dialog_.revision||server_dialog_.connection_generation!=connection_generation())return false;
    out=server_dialog_;return true;
}
bool ClientSession::dismiss_server_dialog(uint64_t revision,uint64_t generation,bool close_button){
    if(!active()||!revision||revision!=server_dialog_.revision||generation!=connection_generation()||generation!=server_dialog_.connection_generation)return false;
    if(close_button?!server_dialog_.close_button_allowed:!server_dialog_.escape_allowed)return false;
    server_dialog_={};return true; // no network packet, no server acceptance claim
}
void ClientSession::packet(State phase,uint32_t id,const Bytes& b){
    if(callback_failed_||!game_)return;
    if((phase==State::config&&id==1)||(phase==State::play&&id==25)){plugin_packet(phase==State::config?ModPhase::configuration:ModPhase::play,b);return;}
    if((phase==State::config&&id==18)||(phase==State::play&&id==143)){
        if(b.empty())server_dialog_={};
        return;
    }
    if((phase==State::config&&id==19)||(phase==State::play&&id==144)){
        const auto protocol=protocol_.selected_protocol();
        if(protocol!=778&&protocol!=779)return;
        ServerDialog779 next;bool decoded=false;
        if(phase==State::config)decoded=decode_server_dialog779(b,next,decode_plain_notice779);
        else{
            size_t pos=0;uint32_t token;
            if(get_var(b,pos,token)==Read::ok&&token<=INT32_MAX){
                if(!token&&b.size()-pos<=65536)decoded=decode_server_dialog779(Bytes(b.begin()+pos,b.end()),next,decode_plain_notice779);
                else if(token&&pos==b.size()){const auto it=dialog_registry_.find(token-1);if(it!=dialog_registry_.end()){next=it->second;decoded=true;}}
            }
        }
        if(!decoded){next={};next.limitation="Unsupported or malformed server dialog";}
        next.revision=++server_dialog_revision_;next.connection_generation=connection_generation();server_dialog_=std::move(next);
        return;
    }
    if((phase==State::config&&id==17)||(phase==State::play&&id==141)){
        const auto protocol=protocol_.selected_protocol();
        if(protocol!=778&&protocol!=779)return;
        ServerLinks779 next;
        if(decode_server_links779(b,next,decode_plain_notice779)){
            next.revision=++server_links_revision_;server_links_=std::move(next);
        }
        // Optional malformed or unsupported links never change game state,
        // authorize navigation, expose another server's state, or disconnect.
        return;
    }
    if(phase!=State::play)return;
    if(id==51&&fabric_session_){
        FabricReply767 reply;
        if(!fabric_session_->game_join(connection_generation(),reply)||
           (!reply.channel.empty()&&!send_fabric_reply_767(reply,FabricPhase767::play))||
           !fabric_hooks_.world||!fabric_hooks_.world(fabric_hooks_.user,connection_generation(),world_generation_)){
            fail_callback("Native Fabric join binding rejected");return;
        }
    }
    const auto& meta=protocol_.world_metadata();if(meta.local_entity_known)gameplay_wire_.set_local_entity_id(meta.local_entity_id);
    if(id==23&&protocol_.selected_protocol()==767){
        size_t at=0;uint32_t raw,ticks,local;
        if(get_var(b,at,raw)!=Read::ok||get_var(b,at,ticks)!=Read::ok||ticks>INT32_MAX||at!=b.size()||
           !protocol_.registry_mapping().inbound(RegistryDomain::item,raw,local))return;
        const auto* entry=registries_?registries_->find_id("minecraft:item",local):nullptr;
        std::string_view group=entry?std::string_view(entry->name):canonical_item_name_779(local);
        if(!group.empty())game_->server_item_cooldown(std::string(group),int32_t(ticks));
        return;
    }
    if(id==53){MapUpdate779 update;if(!decode_map_update779(b,update,decode_plain_notice779,protocol_.selected_protocol())||!maps_.apply(update))++map_refusals_;return;}
    if(id==60){
        if(protocol_.selected_protocol()!=778&&protocol_.selected_protocol()!=779)return;
        if(b.size()!=1||b[0]>1||!protocol_.dimension_joined()||!pack_connection_generation_)return;
        PendingBookRead779 next;next.revision=++book_revision_;next.connection_generation=pack_connection_generation_;next.world_generation=world_generation_;next.hand=b[0];
        const size_t slot=next.hand?45:36+size_t(game_->selected_slot());
        if(game_->player_inventory_slot_known(slot)){
            const auto& item=game_->player_inventory()[slot];
            if(item.item==1397&&item.count>0&&item.book&&item.book->written&&item.book->bounded())next.book=item.book;
        }
        book_reader_=std::move(next);return;
    }
    if(id==62){
        SignEditPosition779 target;if(!decode_sign_editor779(b,target,protocol_.selected_protocol()))return;
        if(!world_||!protocol_.dimension_joined()||!pack_connection_generation_||target.pos.y<protocol_.min_section_y()*16||target.pos.y>=protocol_.max_section_y_exclusive()*16)return;
        clear_sign_editor();sign_editor_.target=target;sign_editor_.revision=++sign_revision_;
        sign_editor_.connection_generation=pack_connection_generation_;sign_editor_.world_generation=world_generation_;
        sign_deadline_=notice_clock_ms()+240000;capture_sign_editor();return;
    }
    if(id==16){
        CommandSuggestions779 next;
        if(decode_suggestions779(b,next)&&next.id==suggestion_id_&&!suggestion_input_.empty()){
            suggestions_=std::move(next);suggestions_ready_=true;
        }
        return;
    }
    if(id==8){
        BlockEvent779 event;if(!decode_block_event779(b,event,protocol_.selected_protocol(),protocol_.registry_mapping())){fail_callback("invalid block event");return;}
        const auto section=section_position(event.pos.x,event.pos.y,event.pos.z);
        if(world_&&world_->has_section(section)&&section.y>=protocol_.min_section_y()&&section.y<protocol_.max_section_y_exclusive()&&block_event)block_event(event);
        return;
    }
    if(id==49){
        ParticleEvent779 event;if(!decode_particle779(b,event,protocol_.selected_protocol(),protocol_.registry_mapping())){++particle_refusals_;return;}
        if(particle_event)particle_event(event);
        return;
    }
    if(id==119||id==120){
        SoundEvent779 event;if(!decode_sound779(id,b,event)){++sound_refusals_;return;}
        if(!event.inline_name&&!protocol_.registry_mapping().inbound(RegistryDomain::sound_event,event.sound_id,event.sound_id)){++sound_refusals_;return;}
        if(sound_event)sound_event(event);
        return;
    }
    if(id==122){
        StopSound779 stop;if(!decode_stop_sound779(b,stop)){++sound_refusals_;return;}
        if(stop_sound)stop_sound(stop);
        return;
    }
    if(id!=p779::client_teleport){
        if(id==72)gameplay_wire_.set_chat_roots(protocol_.chat_roots());
        gameplay_wire_.set_registry_mapping(protocol_.registry_mapping());
        const auto result=gameplay_wire_.apply(id,b,*game_);
        if(result==GameplayWireResult::handled&&(id==1||id==35||id==79||id==102||id==105||id==110)){
            const auto caps=gameplay_wire_.mount_capabilities(*game_);
            game_->set_mount_capabilities(game_->vehicle_id(),caps.vehicle==game_->vehicle_id()&&caps.jump,
                caps.vehicle==game_->vehicle_id()&&caps.inventory,caps.vehicle==game_->vehicle_id()?caps.kind:0);
        }
        if(protocol_.selected_protocol()==767&&id==137){
            viewed_recipes_.clear();
            if(fabric_session_&&fabric_hooks_.recipes)fabric_hooks_.recipes(fabric_hooks_.user,gameplay_wire_.legacy_recipe_catalog(),connection_generation(),world_generation_);
        }
        if(id==76&&result==GameplayWireResult::handled)viewed_recipes_.clear();
        if(id==77&&result==GameplayWireResult::handled){
            for(auto it=viewed_recipes_.begin();it!=viewed_recipes_.end();)if(!game_->server_recipe_by_id(*it))it=viewed_recipes_.erase(it);else ++it;
        }
        if(id==67){ChatSignature779 sig{};if(gameplay_wire_.received_chat_signature(sig))
            protocol_.acknowledge_chat(sig,gameplay_wire_.chat_visible());}
        if(result==GameplayWireResult::malformed||result==GameplayWireResult::limit){
            // Report only numeric packet metadata, never a private payload.
            const auto reason=result==GameplayWireResult::malformed?"malformed":"state limit";
            const auto detail="Gameplay "+std::to_string(id)+" "+reason+" ("+std::to_string(b.size())+" B)";
            fail_callback(detail.c_str());
        }
        if(result==GameplayWireResult::unsupported&&(id==19||id==21||id==99||id==111)&&inventory_refusal)
            inventory_refusal(id,gameplay_wire_.last_slot_component(),b.size());
        // Unsupported optional components invalidate relevant action eligibility in adapter, never fabricate a response.
        return;
    }
    size_t pos=0;uint32_t t=0,flags=0;Vec3 where{},velocity{};float yaw=0,pitch=0;
    if(protocol_.selected_protocol()==767){
        uint8_t mask=0;if(!number<double,uint64_t>(b,pos,where.x)||!number<double,uint64_t>(b,pos,where.y)||!number<double,uint64_t>(b,pos,where.z)||
            !number<float,uint32_t>(b,pos,yaw)||!number<float,uint32_t>(b,pos,pitch)||pos>=b.size()||(mask=b[pos++])>31||
            get_var(b,pos,t)!=Read::ok||t>INT32_MAX||pos!=b.size()||!game_->server_teleport(int32_t(t),where,yaw,pitch,mask))fail_callback("invalid legacy teleport");
        return;
    }
    if(get_var(b,pos,t)!=Read::ok||t>0x7fffffffu||!number<double,uint64_t>(b,pos,where.x)||!number<double,uint64_t>(b,pos,where.y)||!number<double,uint64_t>(b,pos,where.z)||!number<double,uint64_t>(b,pos,velocity.x)||!number<double,uint64_t>(b,pos,velocity.y)||!number<double,uint64_t>(b,pos,velocity.z)||!number<float,uint32_t>(b,pos,yaw)||!number<float,uint32_t>(b,pos,pitch)||!number<uint32_t,uint32_t>(b,pos,flags)||pos!=b.size()||flags>511u){
        fail_callback("unsupported teleport velocity or flags");return;
    }
    if(!game_->server_teleport_motion(static_cast<int32_t>(t),where,velocity,yaw,pitch,uint16_t(flags)))fail_callback("teleport rejected");
}
bool ClientSession::emit(void* self,const GameplayEvent& e){return static_cast<ClientSession*>(self)->event(e);}
bool ClientSession::event(const GameplayEvent& e){
    if(callback_failed_||(!fixture_mode_&&!online_mode_)||protocol_.state()!=State::play||!protocol_.dimension_joined()||(online_mode_&&!protocol_.online_authorized()))return false;
    if(e.kind==EventKind::place_recipe&&protocol_.selected_protocol()==767){
        if(!game_||e.container!=game_->container_id()||e.value<=0||!game_->server_recipe_by_id(uint32_t(e.value)))return false;
        Bytes bytes;return gameplay_wire_.encode_legacy_place(e,bytes)&&protocol_.send_play_packet(39,bytes);
    }
    if(e.kind==EventKind::mount_jump||e.kind==EventKind::mount_inventory){
        if(!game_||e.value!=game_->vehicle_id()||gameplay_wire_.local_entity_id()<0||
           (protocol_.selected_protocol()!=778&&protocol_.selected_protocol()!=779))return false;
        const auto caps=gameplay_wire_.mount_capabilities(*game_);
        if(caps.vehicle!=e.value)return false;
        const bool jump=e.kind==EventKind::mount_jump;
        if(jump?(!caps.jump||!game_->mount_jump_available()||e.button<=0||e.button>100):(!caps.inventory||!game_->mount_inventory_available()))return false;
        Bytes bytes;put_var(bytes,uint32_t(gameplay_wire_.local_entity_id()));put_var(bytes,jump?3:5);put_var(bytes,jump?uint32_t(e.button):0);
        return protocol_.send_play_packet(42,bytes);
    }
    if(e.kind==EventKind::wake){
        const auto local=gameplay_wire_.local_entity_id();const auto* observed=gameplay_wire_.survival(local);
        if(!game_||!game_->sleeping()||local<0||!observed||!observed->metadata_reliable||!observed->visual.pose_known||observed->visual.pose!=2||
           (protocol_.selected_protocol()!=778&&protocol_.selected_protocol()!=779))return false;
        Bytes bytes;put_var(bytes,uint32_t(local));put_var(bytes,0);put_var(bytes,0);
        return protocol_.send_play_packet(42,bytes);
    }
    if(e.kind==EventKind::glide_start){
        if(!game_||!game_->can_start_glide()||gameplay_wire_.local_entity_id()<0||(protocol_.selected_protocol()!=778&&protocol_.selected_protocol()!=779))return false;
        Bytes bytes;put_var(bytes,uint32_t(gameplay_wire_.local_entity_id()));put_var(bytes,6);put_var(bytes,0);return protocol_.send_play_packet(42,bytes);
    }
    if(e.kind==EventKind::click_slot&&e.server_directed_click){
        if(!game_||e.container!=game_->container_id()||e.state!=game_->container_state()||!game_->server_directed_actionable(e.slot,e.button,e.mode))return false;
        // Exact current observed identity/count, never claim unknown patch equality.
        const auto& cursor=game_->cursor();const auto& source=game_->slots()[e.slot];
        if(cursor.item!=e.carried.item||cursor.count!=e.carried.count||source.item!=e.slot_item.item||source.count!=e.slot_item.count||
           (e.mode==0&&e.server_directed_result_take!=game_->server_directed_result_source(e.slot)))return false;
    }
    if(e.kind==EventKind::creative_set_slot&&(!game_||!game_->creative_mode()))return false;
    if(e.kind==EventKind::flight_mode&&(!game_||!game_->can_toggle_flight()||!gameplay_wire_.abilities().known||!gameplay_wire_.abilities().can_fly))return false;
    if(e.kind==EventKind::teleport_confirm){
        if(!game_)return false;
        const auto& p=game_->player(); // already resolved relative teleport flags
        return protocol_.send_teleport_confirm(static_cast<uint32_t>(e.value),p.position.x,p.position.y,p.position.z,p.yaw,p.pitch);
    }
    if(e.kind==EventKind::movement){
        const auto& p=e.player;const auto& i=e.input;
        return (p.riding?protocol_.send_rotation(p.yaw,p.pitch,p.on_ground,p.horizontal_collision):protocol_.send_move(p.position.x,p.position.y,p.position.z,p.yaw,p.pitch,p.on_ground,p.horizontal_collision))&&
            protocol_.send_player_input(i.forward>0,i.forward<0,i.strafe<0,i.strafe>0,i.jump,i.sneak,i.sprint,p.riding)&&
            protocol_.send_tick_end();
    }
    if(e.kind==EventKind::vehicle_move){
        if(!game_||!game_->vehicle_locally_controlled()||e.value!=game_->vehicle_id()||!gameplay_wire_.vehicle_authorized(*game_,e.value))return false;
        uint32_t id=0;Bytes bytes;if(!encode_gameplay779(e,id,bytes,protocol_.selected_protocol(),protocol_.registry_mapping())||!protocol_.send_play_packet(id,bytes))return false;
        return protocol_.send_play_packet(35,Bytes{uint8_t(e.button),uint8_t(e.mode)});
    }
    uint32_t id=0;Bytes bytes;
    const bool ok=encode_gameplay779(e,id,bytes,protocol_.selected_protocol(),protocol_.registry_mapping())&&protocol_.send_play_packet(id,bytes);
    if(ok&&e.kind==EventKind::flight_mode)gameplay_wire_.project_sent_flight(e.value!=0);
    if(action_sent&&(e.kind==EventKind::use_item||e.kind==EventKind::use_block||e.kind==EventKind::interact_entity||
        e.kind==EventKind::select_slot||e.kind==EventKind::click_slot||e.kind==EventKind::close_container))
        action_sent(e.kind,id,ok);
    return ok;
}
bool ClientSession::send_recipe_book_settings(uint8_t type,bool open,bool filtering,uint64_t captured){
    if(type>3||!captured||captured!=pack_connection_generation_||!online_mode_||!protocol_.online_authorized()||
       protocol_.state()!=State::play||!ready_sent_||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    Bytes payload;put_var(payload,type);payload.push_back(open?1:0);payload.push_back(filtering?1:0);
    return protocol_.send_play_packet(47,payload); // server settings remain observed-only until a real update
}
bool ClientSession::mark_recipe_viewed(uint32_t id,uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||!online_mode_||!protocol_.online_authorized()||
       protocol_.state()!=State::play||!ready_sent_||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    const auto* entry=game_->server_recipe_by_id(id);
    if(!entry||!(entry->flags&2)||viewed_recipes_.count(id)||viewed_recipes_.size()>=4096)return false;
    Bytes payload;put_var(payload,id);if(!protocol_.send_play_packet(48,payload))return false;
    viewed_recipes_.insert(id);return true; // explicit local viewing, not a fabricated server receipt
}
bool ClientSession::request_suggestions(const std::string& text,uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||(!fixture_mode_&&!online_mode_)||
        (online_mode_&&!protocol_.online_authorized())||!ready_sent_||callback_failed_||protocol_.state()!=State::play||
        !protocol_.dimension_joined()||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    if(suggestion_id_>=INT32_MAX)suggestion_id_=0;
    Bytes bytes;if(!encode_suggestion_request779(++suggestion_id_,text,bytes)||!protocol_.send_play_packet(15,bytes))return false;
    suggestions_={};suggestions_ready_=false;suggestion_input_=text;return true;
}
bool ClientSession::complete_suggestion(const std::string& input,size_t choice,std::string& out)const{
    return active()&&suggestions_ready_&&input==suggestion_input_&&apply_suggestion779(input,suggestions_,choice,out);
}
bool ClientSession::execute_chat_action(uint64_t revision,size_t index,bool explicit_confirm,uint64_t captured){
    if(!explicit_confirm||!captured||captured!=pack_connection_generation_)return false;
    for(const auto& record:gameplay_wire_.chat_actions())if(record.revision==revision&&index<record.actions.size()){
        const auto& action=record.actions[index];
        return action.kind==ChatActionKind779::run_command&&send_chat_command(action.value,captured);
    }
    return false;
}
bool ClientSession::send_chat_command(const std::string& text,uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||(!fixture_mode_&&!online_mode_)||
        (online_mode_&&!protocol_.online_authorized())||!ready_sent_||callback_failed_||protocol_.state()!=State::play||
        !protocol_.dimension_joined()||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    Bytes payload;if(!encode_chat_command779(text,payload))return false;
    if(online_mode_){
        const auto plan=gameplay_wire_.command_sign_plan(text);
        if(plan.state==CommandSignState779::unsupported)return false;
        if(plan.state==CommandSignState779::signed_argument){
            const auto stamp=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
            return stamp>0&&protocol_.send_signed_command(text,plan.name,plan.value,uint64_t(stamp));
        }
    }
    return protocol_.send_play_packet(7,payload);
}
bool ClientSession::send_signed_chat(const std::string& text,uint64_t stamp,uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||!online_mode_||!protocol_.online_authorized()||!ready_sent_||callback_failed_||protocol_.state()!=State::play||
       !protocol_.dimension_joined()||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    return protocol_.send_signed_chat(text,stamp);
}
bool ClientSession::send_controlled_chat(const std::string& text,uint64_t stamp,uint64_t salt,uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||!fixture_mode_||!ready_sent_||callback_failed_||protocol_.state()!=State::play||!game_||!game_->ready()||!protocol_.pending_packs().empty())return false;
    Bytes payload;if(!encode_owner_local_chat779(text,stamp,salt,payload))return false;
    return protocol_.send_play_packet(9,payload);
}
bool ClientSession::play_ready(){
    if((!fixture_mode_&&!online_mode_)||ready_sent_||callback_failed_||!protocol_.dimension_joined()||(online_mode_&&!protocol_.online_authorized())||!game_||!game_->ready()||!world_||!world_->section_count())return false;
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
bool ClientSession::pending_book_reader(PendingBookRead779& out)const{
    if(!book_reader_.revision||book_reader_.connection_generation!=pack_connection_generation_||book_reader_.world_generation!=world_generation_||
       protocol_.state()!=State::play||!game_||!game_->ready()||game_->dead())return false;
    out=book_reader_;return true;
}
bool ClientSession::close_book_reader(uint64_t revision,uint64_t connection,uint64_t world){
    PendingBookRead779 current;if(!pending_book_reader(current)||current.revision!=revision||current.connection_generation!=connection||current.world_generation!=world)return false;
    book_reader_={};return true;
}
void ClientSession::clear_sign_editor(){sign_editor_={};sign_tag_.clear();sign_state_=sign_type_=0;sign_deadline_=0;}
bool ClientSession::sign_editor_current()const{
    const auto& offer=sign_editor_;if(!offer.revision||offer.connection_generation!=pack_connection_generation_||offer.world_generation!=world_generation_||
       protocol_.state()!=State::play||!protocol_.dimension_joined()||!world_||!game_||!game_->ready()||game_->dead()||notice_clock_ms()>sign_deadline_)return false;
    const auto& p=offer.target.pos;const auto& player=game_->player().position;
    const double dx=player.x-(double(p.x)+.5),dy=player.y-(double(p.y)+.5),dz=player.z-(double(p.z)+.5);
    return dx*dx+dy*dy+dz*dz<=64&&world_->has_section(section_position(p.x,p.y,p.z));
}
void ClientSession::capture_sign_editor(){
    if(sign_editor_.editable||!sign_editor_.revision||!world_)return;
    const auto& p=sign_editor_.target.pos;if(!world_->has_section(section_position(p.x,p.y,p.z)))return;
    auto it=block_entities_.records().find({p.x,p.y,p.z});if(it==block_entities_.records().end())return;
    const auto& record=it->second;if((record.type!=7&&record.type!=8)||!record.tag_retained||record.tag.empty())return;
    std::array<std::string,4> lines;
    if(!decode_sign_editable(record.tag.data(),record.tag.size(),!sign_editor_.target.front,lines))return;
    Bytes check;if(!encode_sign_update779(sign_editor_.target,lines,check,protocol_.selected_protocol()))return;
    sign_state_=world_->block(p.x,p.y,p.z);sign_type_=record.type;sign_tag_=record.tag;
    sign_editor_.lines=std::move(lines);sign_editor_.editable=true;
}
bool ClientSession::pending_sign_editor(PendingSignEdit779& out)const{
    if(!sign_editor_.revision||sign_editor_.connection_generation!=pack_connection_generation_||
       sign_editor_.world_generation!=world_generation_||protocol_.state()!=State::play||notice_clock_ms()>sign_deadline_)return false;
    PendingSignEdit779 next=sign_editor_;
    if(next.editable){const auto& p=next.target.pos;auto it=block_entities_.records().find({p.x,p.y,p.z});
        if(!sign_editor_current()||world_->block(p.x,p.y,p.z)!=sign_state_||it==block_entities_.records().end()||
           it->second.type!=sign_type_||!it->second.tag_retained||it->second.tag!=sign_tag_)next.editable=false;
    }
    out=std::move(next);return true;
}
bool ClientSession::respond_sign_editor(uint64_t revision,uint64_t connection,uint64_t world,bool submit,bool explicit_confirm,const std::array<std::string,4>& lines){
    PendingSignEdit779 offer;if(!pending_sign_editor(offer)||offer.revision!=revision||offer.connection_generation!=connection||offer.world_generation!=world)return false;
    if(!submit){clear_sign_editor();return true;}
    if(!explicit_confirm||!offer.editable||!ready_sent_||(online_mode_&&!protocol_.online_authorized())||(!online_mode_&&!fixture_mode_))return false;
    Bytes payload;if(!encode_sign_update779(offer.target,lines,payload,protocol_.selected_protocol())||!protocol_.send_play_packet(62,payload))return false;
    clear_sign_editor();return true; // No local sign mutation; server block entity update is authoritative.
}
bool ClientSession::pending_conduct(PendingConductOffer& out)const{
    const auto& offer=protocol_.pending_conduct();
    if(protocol_.state()!=State::config||!offer.revision||!pack_connection_generation_)return false;
    out={offer.revision,pack_connection_generation_,offer.text};return true;
}
bool ClientSession::respond_conduct(uint64_t revision,uint64_t generation,bool accept,bool explicit_confirm){
    PendingConductOffer offer;if(!pending_conduct(offer)||offer.revision!=revision||offer.connection_generation!=generation)return false;
    if(!accept){close();error_="Server code of conduct declined";return true;}
    if(!explicit_confirm||(!online_mode_&&!fixture_mode_)||(online_mode_&&!protocol_.online_authorized()))return false;
    return protocol_.accept_conduct(revision);
}
bool ClientSession::pending_transfer(ServerTransferOffer& out)const{
    if(!transfer_.connection_generation||transfer_.connection_generation!=pack_connection_generation_)return false;
    out=transfer_;return true;
}
bool ClientSession::consume_transfer(uint64_t captured,bool confirmed,Endpoint& out){
    if(!confirmed||!captured||captured!=pack_connection_generation_||captured!=transfer_.connection_generation)return false;
    Endpoint destination=transfer_.destination;close();out=std::move(destination);return true;
}
bool ClientSession::cancel_transfer(uint64_t captured){
    if(!captured||captured!=pack_connection_generation_||captured!=transfer_.connection_generation)return false;
    transfer_={};return true;
}
bool ClientSession::pump(){
    if(!socket_.active())return false;
    const bool ok=socket_.pump(protocol_);
    if(callback_failed_){close();return false;}
    if(!ok){error_=protocol_.error().empty()?socket_.error():protocol_.error();auto offer=std::move(transfer_);close();transfer_=std::move(offer);return false;}
    return true;
}
}
