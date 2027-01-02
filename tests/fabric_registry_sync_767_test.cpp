#include "fabric_registry_sync_767.hpp"
#include <cassert>
#include <vector>
#include <string>
using namespace mc;
static void var(std::vector<uint8_t>& b,uint32_t n){do{uint8_t v=n&127;n>>=7;b.push_back(v|(n?128:0));}while(n);}
static void str(std::vector<uint8_t>& b,std::string_view s){var(b,s.size());b.insert(b.end(),s.begin(),s.end());}
static std::vector<uint8_t> sample(bool duplicate=false){
 std::vector<uint8_t> b;var(b,1);str(b,"");var(b,2);
 str(b,"block");var(b,2);str(b,"example");var(b,1);var(b,128);var(b,2);str(b,"block_a");str(b,"block_b");
 str(b,"");var(b,1);var(b,uint32_t(duplicate? -1:-129));var(b,2);str(b,"air");str(b,"stone");
 str(b,"item");var(b,1);str(b,"example");var(b,1);var(b,300);var(b,1);str(b,"thing");return b;
}
static bool entry(void*,std::string_view reg,std::string_view name,uint32_t& out){
 if(reg=="minecraft:block"){if(name=="minecraft:air")out=1;else if(name=="minecraft:stone")out=2;else if(name=="example:block_a")out=1000;else if(name=="example:block_b")out=1001;else return false;return true;}
 if(reg=="minecraft:item"&&name=="example:thing"){out=2000;return true;}return false;
}
static bool states(void*,std::string_view reg,std::string_view name,std::vector<uint32_t>& out){
 uint32_t i;if(!entry(nullptr,reg,name,i))return false;
 if(name=="example:block_a")out={800,802,801};else if(name=="example:block_b")out={900,901};else out={i};return true;
}
int main(){
 auto b=sample();FabricRegistrySync767 s;s.begin(9);assert(s.receive(8,b.data(),b.size())==FabricFragment767::stale);
 for(size_t i=0;i<b.size();i++)assert(s.receive(9,b.data()+i,1)==FabricFragment767::more);
 assert(s.receive(9,nullptr,0)==FabricFragment767::complete);assert(s.tables().size()==2&&s.tables()[0].entries[0].name=="minecraft:air"&&s.tables()[0].entries[2].raw==128);
 NativeRegistryRemap767 m;NativeRegistryFacts767 f{nullptr,entry,states};assert(!m.install(8,s,f));assert(m.install(9,s,f));uint32_t x=42;
 assert(m.state_inbound(9,"minecraft:block",3,x)&&x==802);
 assert(m.state_outbound(9,"minecraft:block",801,x)&&x==4);
 assert(m.outbound(9,"minecraft:item",2000,x)&&x==300);
 assert(!m.inbound(9,"minecraft:block",3,x)&&x==300);
 assert(!m.outbound(8,"minecraft:item",2000,x)&&x==300);
 assert(!m.outbound(9,"minecraft:block",999,x));
 assert(s.receive(9,nullptr,0)==FabricFragment767::rejected);
 for(size_t i=0;i<b.size();i++){s.begin(10);if(i)assert(s.receive(10,b.data(),i)==FabricFragment767::more);assert(s.receive(10,nullptr,0)==FabricFragment767::rejected);assert(s.tables().empty());}
 auto dup=sample(true);s.begin(11);assert(s.receive(11,dup.data(),dup.size())==FabricFragment767::more);assert(s.receive(11,nullptr,0)==FabricFragment767::rejected);
 b.push_back(0);s.begin(12);assert(s.receive(12,b.data(),b.size())==FabricFragment767::more);assert(s.receive(12,nullptr,0)==FabricFragment767::rejected);
 s.begin(13);assert(s.receive(13,nullptr,FabricRegistrySync767::fragment_max+1)==FabricFragment767::rejected);
 b=sample();s.begin(14);assert(s.receive(14,b.data(),b.size())==FabricFragment767::more);assert(s.receive(14,nullptr,0)==FabricFragment767::complete);
 NativeRegistryFacts767 incomplete{nullptr,entry,nullptr};assert(!m.install(14,s,incomplete));assert(m.ready(9)&&!m.ready(14));
 auto view=m.view(9);assert(view.inbound(RegistryDomain::item,300,x)&&x==2000);
 assert(!view.inbound(RegistryDomain::item,1,x)); // no static fallback for mapped registry
 assert(view.inbound(RegistryDomain::attribute,0,x)); // unmapped registry uses exact baseline
 m.clear();assert(!m.ready(9));assert(!view.inbound(RegistryDomain::attribute,0,x));assert(m.install(14,s,f));
}
