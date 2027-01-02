#include "native_fabric_launch_plan.hpp"
#include <cassert>
int main(){
    using namespace mc;
    NativeFabricProfile profile{true,"1.21.1","0.15.11","0.116.19+1.21.1",{"fabric-api","voxel_fixture"}};
    Endpoint endpoint{"127.0.0.1",25589,true};
    NativeFabricLaunchSpec spec;
#ifdef VOXELLINK_PRIVATE_FABRIC_FIXTURE
    assert(make_private_reference_launch_spec(profile,endpoint,1,7,"packages","facts",8u*1024u*1024u,spec)&&spec.valid()&&spec.matches_endpoint(endpoint));
    assert(spec.visuals.size()==1&&spec.visuals[0].mod_id=="voxel_fixture"&&spec.receipt.format==4);
    auto wrong=endpoint;wrong.port=44934;assert(!make_private_reference_launch_spec(profile,wrong,1,7,"packages","facts",8u*1024u*1024u,spec));
    auto missing=profile;missing.modules.pop_back();assert(!make_private_reference_launch_spec(missing,endpoint,1,7,"packages","facts",8u*1024u*1024u,spec));
    auto preflight=make_native_fabric_visual_preflight(spec);assert(preflight&&!preflight->ready()&&preflight->facts_job.instance_generation==7);
#else
    assert(!make_private_reference_launch_spec(profile,endpoint,1,7,"packages","facts",8u*1024u*1024u,spec));
#endif
}
