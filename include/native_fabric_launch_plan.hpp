#pragma once
#include "native_fabric_visual_preparation.hpp"
#include "native_fixture_receipt.hpp"
#include "app_endpoint.hpp"
namespace mc {
// Immutable exact instance request used only by an explicitly compiled,
// endpoint-limited controlled reference candidate. This is preflight, not
// authorization or an advertised live capability.
struct NativeFabricLaunchSpec {
    NativeFabricProfile profile;
    NativeFactReceipt receipt;
    Endpoint endpoint;
    std::string packages,managed_facts;
    unsigned instance=0;uint64_t instance_generation=0;
    size_t fact_budget=0;
    std::vector<NativeModTerrainRequest> visuals;
    bool valid()const;
    bool matches_endpoint(const Endpoint& current)const{return endpoint.host==current.host&&endpoint.port==current.port&&endpoint.explicit_port==current.explicit_port;}
};
bool make_private_reference_launch_spec(const NativeFabricProfile&,const Endpoint&,unsigned instance,uint64_t generation,const std::string& packages,const std::string& managed_facts,size_t fact_budget,NativeFabricLaunchSpec&);
bool install_reviewed_reference_facts(const NativeFabricLaunchSpec&,const std::string& authorized_source,ResourceProgress&);
std::unique_ptr<NativeFabricVisualPreparation> make_native_fabric_visual_preflight(const NativeFabricLaunchSpec&);
}
