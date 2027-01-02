#pragma once
#include "fabric_channels_767.hpp"
#include "fabric_registry_sync_767.hpp"
#include <vector>
#include <string>
namespace mc {
enum class FabricPayloadResult767:uint8_t{ignored,handled,rejected};
struct FabricModuleChannel767 {
 std::string module;
 FabricChannel767 channel;
 size_t max_payload=0;
 void* user=nullptr;
 bool (*decode)(void*,FabricPhase767,const uint8_t*,size_t)=nullptr;
};
struct FabricAdmission767 {
 // Only native owner-thread admission, not a downloaded JAR callback. Must
 // validate actual supported registry names and install native domain bindings
 // before returning success. No ACK emitted when any of these conditions fail.
 void* context=nullptr;
 bool (*commit)(void*,const FabricRegistrySync767&,const NativeRegistryRemap767&,uint64_t registry_epoch,uint64_t connection)=nullptr;
 bool (*still_valid)(void*,uint64_t connection)=nullptr;
};
struct FabricReply767 {std::string channel;std::vector<uint8_t> bytes;bool registry_ack=false;};
class FabricSession767 {
public:
 bool begin_verified(uint64_t connection,const NativeRegistryFacts767&,const FabricAdmission767&,const std::vector<FabricModuleChannel767>& validated_modules);
 bool reconfigure(uint64_t connection);
 bool game_join(uint64_t connection,FabricReply767&);
 FabricPayloadResult767 receive(uint64_t connection,FabricPhase767,std::string_view channel,const uint8_t*,size_t,FabricReply767&);
 bool reply_sent(uint64_t connection,const FabricReply767&,bool sent);
 bool configuration_ready(uint64_t connection)const;
 bool send_permitted(uint64_t,FabricPhase767,std::string_view module,std::string_view channel,size_t)const;
 bool active(uint64_t gen)const{return gen&&gen==connection_&&!failed_&&admission_.still_valid&&admission_.still_valid(admission_.context,gen);}
 RegistryMappingView mapping()const{return remap_.view(registry_epoch_);}
 uint64_t registry_epoch()const{return registry_epoch_;}
 void clear();
private:
 uint64_t connection_=0,registry_epoch_=0;FabricPhase767 phase_=FabricPhase767::configuration;
 NativeRegistryFacts767 facts_{};FabricAdmission767 admission_{};
 FabricChannels767 channels_;FabricRegistrySync767 sync_;NativeRegistryRemap767 remap_;
 std::vector<FabricChannel767> declarations_;std::vector<FabricModuleChannel767> modules_;
 bool failed_=false,ack_pending_=false,ack_sent_=false;
 FabricReply767 pending_reply_{};
 bool start_phase();
 FabricPayloadResult767 reject();
};
}
