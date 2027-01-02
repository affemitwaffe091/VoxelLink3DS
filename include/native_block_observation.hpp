#pragma once
#include "native_gameplay_facts.hpp"
#include "native_module_registry.hpp"
#include "world.hpp"
namespace mc {
// Compiled module declares the exact semantic property associated with its
// reviewed clientbound payload. The actual packet decoder supplies the value;
// this cache never applies a block change or predicts a server outcome.
enum class NativePropertyReceipt:uint8_t {missing,pending,confirmed};
struct NativePropertyObservation {BlockPos pos{};std::string value;uint64_t revision=0;};
class NativeBlockPropertyCache {
    struct Spec {std::string module,block,property;uint32_t id=0;bool active=false;};
    struct Row {size_t spec=0;NativePropertyObservation data;};
    std::vector<Spec> specs_;
    std::vector<Row> rows_;
    NativeGameplayFacts* facts_=nullptr;const NativeModuleRegistry* modules_=nullptr;
    NativeCompatibilityIdentity identity_{};std::string source_;
    uint64_t connection_=0,world_=0,revision_=0;
    bool live()const;
    const Spec* spec(std::string_view,std::string_view,std::string_view,size_t* index=nullptr)const;
public:
    bool add_compiled(std::string_view module,std::string_view block,std::string_view property);
    bool activate(NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view source,const NativeModuleRegistry&,uint64_t connection,uint64_t world);
    bool advance_world(uint64_t connection,uint64_t world);
    void retire();
    bool observe(std::string_view module,std::string_view block,std::string_view property,BlockPos,std::string_view value,uint64_t connection,uint64_t world);
    NativePropertyReceipt read(const World&,std::string_view module,std::string_view block,std::string_view property,BlockPos,uint64_t connection,uint64_t world,NativePropertyObservation&)const;
};
}
