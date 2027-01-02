#include "skin_residency.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
std::string skin_identity(const PlayerSkinRequest& request){return request.hash+(request.slim?"s":"w");}
SkinResidencyPlan plan_skin_residency(std::vector<RankedSkinRequest> requests,unsigned slots,unsigned players){
 SkinResidencyPlan out;if(!slots||slots>12||!players||players>32||requests.size()>128)return out;
 requests.erase(std::remove_if(requests.begin(),requests.end(),[](const auto& r){const auto& h=r.request.hash;return !std::isfinite(r.distance)||h.size()<60||h.size()>64||!std::all_of(h.begin(),h.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});}),requests.end());
 std::stable_sort(requests.begin(),requests.end(),[](const auto& a,const auto& b){return a.distance==b.distance?a.uuid<b.uuid:a.distance<b.distance;});
 std::set<SkinUuid> seen;out.desired.reserve(std::min<size_t>(players,requests.size()));
 for(auto& row:requests){if(out.desired.size()>=players)break;if(!seen.insert(row.uuid).second)continue;auto key=skin_identity(row.request);
  if(!out.wanted.count(key)&&out.wanted.size()>=slots)continue;
  out.wanted.insert(std::move(key));out.desired.emplace_back(row.uuid,std::move(row.request));}
 return out;
}
}
