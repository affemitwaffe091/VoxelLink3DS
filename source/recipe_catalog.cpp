#include "recipe_catalog.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
uint16_t be16(const uint8_t*p){return uint16_t(uint16_t(p[0])<<8|p[1]);}
}
bool RecipeCatalog::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>& source){
 if(!p||n<52||n>1024*1024||std::memcmp(p,"VRC1",4)||!protocol||be32(p+4)!=protocol||
     std::memcmp(p+8,source.data(),32)||std::all_of(source.begin(),source.end(),[](auto v){return v==0;}))return false;
 size_t sc=be32(p+40),rc=be32(p+44),pc=be32(p+48);
 if(!sc||sc>8192||rc>4096||!pc||pc>4096)return false;
 std::vector<std::vector<uint16_t>> sets;sets.reserve(sc+1);sets.emplace_back();
 size_t i=52,total=0;
 for(size_t s=0;s<sc;++s){
  if(n-i<2)return false;
  size_t count=be16(p+i);i+=2;if(!count||count>512||count>(n-i)/2||total+count>32768)return false;
  std::vector<uint16_t> v;v.reserve(count);
  for(size_t k=0;k<count;++k){uint16_t id=be16(p+i);i+=2;if(!id||(k&&id<=v.back()))return false;v.push_back(id);}
  sets.push_back(std::move(v));total+=count;
 }
 std::vector<std::pair<uint16_t,uint16_t>> remainder;remainder.reserve(rc);
 for(size_t k=0;k<rc;++k){
  if(n-i<4)return false;
  uint16_t id=be16(p+i),out=be16(p+i+2);i+=4;if(!id||!out||(k&&id<=remainder.back().first))return false;
  remainder.emplace_back(id,out);
 }
 if(n-i!=24*pc)return false;
 std::vector<Recipe> recipes;recipes.reserve(pc);std::vector<uint16_t> small;
 for(size_t k=0;k<pc;++k){
  Recipe v{};v.out=be16(p+i);v.amount=be16(p+i+2);v.width=p[i+4];v.height=p[i+5];
  if(!v.out||!v.amount||v.amount>99||v.width>3||v.height>3||((!v.width)!=(!v.height)))return false;
  size_t used=0;for(size_t g=0;g<9;++g){v.ingredient[g]=be16(p+i+6+2*g);if(v.ingredient[g]>=sets.size())return false;if(v.ingredient[g])++used;}
  if(!used)return false;
  if(v.width){for(size_t g=size_t(v.width)*v.height;g<9;++g)if(v.ingredient[g])return false;}
  else {for(size_t g=0;g<9;++g)if(bool(v.ingredient[g])!=(g<used))return false;}
  if(k&&v.out<recipes.back().out)return false;
  if(v.width<=2&&v.height<=2&&used<=4)small.push_back(uint16_t(k));
  recipes.push_back(v);i+=24;
 }
 sets_.swap(sets);remainders_.swap(remainder);recipes_.swap(recipes);small_recipes_.swap(small);return true;
}
const RecipeCatalog::Recipe* RecipeCatalog::recipe_at(size_t i,bool table)const{
 if(i>=guide_count(table))return nullptr;
 return &recipes_[table?i:small_recipes_[i]];
}
bool RecipeCatalog::guide(size_t i,bool table,RecipeGuideEntry& out)const{
 auto r=recipe_at(i,table);if(!r)return false;
 RecipeGuideEntry value{};value.result={r->out,r->amount,true};value.width=r->width;value.height=r->height;
 for(size_t g=0;g<9;++g){auto set=r->ingredient[g];if(set)value.ingredients[g]={sets_[set].front(),uint16_t(sets_[set].size())};}
 out=value;return true;
}
bool RecipeCatalog::guide_choice(size_t i,bool table,size_t ingredient,size_t alternative,uint32_t& out)const{
 auto r=recipe_at(i,table);if(!r||ingredient>=9)return false;
 auto set=r->ingredient[ingredient];if(!set||alternative>=sets_[set].size())return false;
 out=sets_[set][alternative];return true;
}
bool RecipeCatalog::contains(uint16_t set,uint16_t item)const{
 if(!set)return !item;
 const auto& ids=sets_[set];return item&&std::binary_search(ids.begin(),ids.end(),item);
}
bool RecipeCatalog::matches(const Recipe&r,const std::array<uint16_t,9>& ids)const{
 if(r.width){
  for(unsigned mirror=0;mirror<2;++mirror)
   for(unsigned dy=0;dy<=3u-r.height;++dy)
    for(unsigned dx=0;dx<=3u-r.width;++dx){
     bool good=true;
     for(unsigned y=0;y<3&&good;++y)for(unsigned x=0;x<3&&good;++x){
      uint16_t set=0;
      if(x>=dx&&x<dx+r.width&&y>=dy&&y<dy+r.height){
       const unsigned rel=x-dx;set=r.ingredient[(y-dy)*r.width+(mirror?r.width-1-rel:rel)];
      }
      good=contains(set,ids[y*3+x]);
     }
     if(good)return true;
    }
  return false;
 }
 // Shapeless matching via bounded subset DP, not greedy assignment. Every
 // occupied item and ingredient used once; handles overlapping tags.
 std::array<uint16_t,9> items{};unsigned count=0,target=0;
 for(auto i:ids)if(i)items[count++]=i;
 for(auto s:r.ingredient)if(s)++target;
 if(count!=target)return false;
 std::array<bool,512> visited{};visited[0]=true;
 for(unsigned mask=0;mask<(1u<<count);++mask){
  if(!visited[mask])continue;
  unsigned filled=0;for(unsigned t=mask;t;t>>=1)filled+=t&1;
  if(filled==count)return true;
  for(unsigned i=0;i<count;++i)if(!(mask&(1u<<i))&&contains(r.ingredient[filled],items[i]))visited[mask|(1u<<i)]=true;
 }
 return false;
}
bool RecipeCatalog::project_dim(const std::array<ItemStack,9>&grid,unsigned dim,ItemStack result,std::array<ItemStack,9>&remaining)const{
 if(!result.complete||!result.item||result.item>65535||result.count<=0||result.count>99)return false;
 std::array<uint16_t,9> ids{};
 for(size_t i=0;i<9;++i){
  auto& v=grid[i];if(!v.complete||!v.hashable()||v.item>65535||v.count<0||v.count>65535||(v.count==0)!=(v.item==0))return false;
  ids[i]=uint16_t(v.item);
 }
 const auto begin=std::lower_bound(recipes_.begin(),recipes_.end(),result.item,[](const Recipe&r,uint32_t item){return r.out<item;});
 bool found=false;
 for(auto it=begin;it!=recipes_.end()&&it->out==result.item;++it)if(it->amount==result.count&&it->width<=dim&&it->height<=dim&&matches(*it,ids)){found=true;break;}
 if(!found)return false;
 std::array<ItemStack,9> projected{};
 for(size_t i=0;i<9;++i){
  auto it=std::lower_bound(remainders_.begin(),remainders_.end(),ids[i],[](auto x,uint16_t id){return x.first<id;});
  if(it!=remainders_.end()&&it->first==ids[i]){
    // If remainder cannot occupy the vacated slot, vanilla may merge it
    // elsewhere or drop it. Keep this unmodeled case explicit.
    if(grid[i].count!=1)return false;
    projected[i]={it->second,1,true};
  }
 }
 remaining=projected;return true;
}
bool RecipeCatalog::project(const std::array<ItemStack,9>& g,ItemStack r,std::array<ItemStack,9>& out)const{return project_dim(g,3,r,out);}
bool RecipeCatalog::project_grid(const std::array<ItemStack,4>& g,ItemStack r,std::array<ItemStack,4>& out)const{
 std::array<ItemStack,9> grid{},remaining{};
 for(unsigned i=0;i<4;++i)grid[i/2*3+i%2]=g[i];
 if(!project_dim(grid,2,r,remaining))return false;
 for(unsigned i=0;i<4;++i)out[i]=remaining[i/2*3+i%2];
 return true;
}
}
