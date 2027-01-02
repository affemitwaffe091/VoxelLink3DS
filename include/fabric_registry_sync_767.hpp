#pragma once
#include "version_mapping.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
struct FabricEntry767 { uint32_t raw; std::string name; };
struct FabricTable767 { std::string registry; std::vector<FabricEntry767> entries; };
enum class FabricFragment767 { stale,more,complete,rejected };
// Exact Fabric API 1.21.1 DirectRegistryPacketHandler framing. No acknowledgment is
// created here: completed data still needs complete native remap/codec qualification.
class FabricRegistrySync767 {
public:
 static constexpr size_t fragment_max=1u<<20, total_max=4u<<20, entry_max=65536, table_max=256;
 void begin(uint64_t generation);
 FabricFragment767 receive(uint64_t generation,const uint8_t* data,size_t size);
 const std::vector<FabricTable767>& tables()const{return tables_;}
 bool completed()const{return complete_;}
 bool completed(uint64_t generation)const{return generation&&generation_==generation&&complete_;}
 void clear();
private:
 uint64_t generation_=0; bool complete_=false, rejected_=false;
 unsigned fragments_=0; std::vector<uint8_t> bytes_; std::vector<FabricTable767> tables_;
};
struct NativeRegistryFacts767 {
 // Only callbacks for a validated instance's exact manifest/dependency/archive identities.
 void* context=nullptr;
 bool (*entry)(void*,std::string_view,std::string_view,uint32_t&)=nullptr;
 // State order MUST be canonical local state-manager order, not JSON model order.
 bool (*states)(void*,std::string_view,std::string_view,std::vector<uint32_t>&)=nullptr;
};
class NativeRegistryRemap767 {
public:
 bool install(uint64_t generation,const FabricRegistrySync767&,const NativeRegistryFacts767&);
 void clear();
 bool inbound(uint64_t,std::string_view registry,uint32_t raw,uint32_t& local)const;
 bool outbound(uint64_t,std::string_view registry,uint32_t local,uint32_t& raw)const;
 bool state_inbound(uint64_t,std::string_view registry,uint32_t raw,uint32_t& local)const;
 bool state_outbound(uint64_t,std::string_view registry,uint32_t local,uint32_t& raw)const;
 bool ready(uint64_t generation)const{return generation&&generation_==generation;}
 bool has_registry(uint64_t,std::string_view)const;
 RegistryMappingView view(uint64_t)const;
private:
 struct Pair{uint32_t key,value;};
 struct Map {std::string registry;std::vector<Pair> inbound,outbound,state_in,state_out;};
 uint64_t generation_=0;std::vector<Map> maps_;
 bool lookup(uint64_t,std::string_view,uint32_t,uint32_t&,bool,bool)const;
};
}
