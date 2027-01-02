#include "skin_residency.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){SkinUuid local{},near{},duplicate{},third{},other{};local[0]=255;near[0]=2;duplicate[0]=3;third[0]=4;other[0]=1;PlayerSkinRequest a{std::string(64,'a'),false},b{std::string(64,'b'),true},c{std::string(64,'c'),false};std::vector<RankedSkinRequest> rows={{10,near,b},{3,duplicate,a},{-1,local,a},{1,other,b},{2,third,c},{7,duplicate,b}};auto plan=plan_skin_residency(rows,2);assert(plan.wanted.size()==2&&plan.desired.size()==4&&plan.desired[0].first==local&&plan.desired[1].first==other&&plan.desired[2].first==duplicate&&plan.desired[3].first==near);assert(plan.wanted.count(skin_identity(a))&&plan.wanted.count(skin_identity(b)));assert(plan_skin_residency(rows,0).desired.empty());b.slim=false;assert(skin_identity(a)!=skin_identity(b));puts("Skin residency distinct-content capacity, shared texture/shape, local and nearest fetch priority PASS");}
