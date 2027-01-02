#include "native_compatibility_identity.hpp"
#include <cassert>
int main(){
    using namespace mc;
    NativeArtifactIdentity a{"fabric-api","0.1+1.21.1",100,std::string(40,'a'),std::string(128,'b')};
    NativeArtifactIdentity b{"sample_mod","1.0",140u*1024u*1024u,std::string(40,'c'),std::string(128,'d')};
    NativeCompatibilityIdentity i{"1.21.1","0.16.0","0.1+1.21.1",767,{a,b}};
    NativeFabricProfile p{true,"1.21.1","0.16.0","0.1+1.21.1",{"sample_mod"}};
    assert(i.valid()&&i.matches_profile(p));auto changed=i;changed.artifacts[1].sha1[0]='e';assert(changed.valid()&&!(changed==i));
    changed=i;std::swap(changed.artifacts[0],changed.artifacts[1]);assert(!changed.valid());
    changed=i;changed.artifacts.push_back(b);assert(!changed.valid());
    changed=i;changed.artifacts[1].size=193u*1024u*1024u;assert(!changed.valid());
    changed=i;changed.artifacts[1].sha512[0]='F';assert(!changed.valid());
    p.loader_version="0.16.1";assert(!i.matches_profile(p));
}
