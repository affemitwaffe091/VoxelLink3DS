#include "block_entity_visuals.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>
namespace mc {
namespace {
struct Reader{
 const uint8_t* p;size_t n,i=0;unsigned tags=0;
 bool byte(uint8_t& v){if(i>=n)return false;v=p[i++];return true;}
 bool be(unsigned len,uint32_t& v){if(len>n-i)return false;v=0;while(len--)v=(v<<8)|p[i++];return true;}
 bool skip(size_t len){if(len>n-i)return false;i+=len;return true;}
 bool str(std::string_view& out){uint32_t len;if(!be(2,len)||len>n-i)return false;out={reinterpret_cast<const char*>(p+i),len};i+=len;return true;}
 bool count(uint32_t& len){return be(4,len)&&len<=4096;}
 bool enter(unsigned depth){return depth<=16&&++tags<=4096;}
 template<class F> bool compound(unsigned d,F&& f){
  if(!enter(d))return false;
  for(;;){uint8_t t;std::string_view key;if(!byte(t))return false;if(!t)return true;if(t>12||!str(key)||!f(t,key,d+1))return false;}
 }
 bool payload(uint8_t t,unsigned d){
  if(!enter(d))return false;
  uint32_t k;uint8_t typ;std::string_view s;
  switch(t){case 1:return skip(1);case 2:return skip(2);case 3:case 5:return skip(4);case 4:case 6:return skip(8);case 7:return count(k)&&skip(k);case 8:return str(s);
  case 9:if(!byte(typ)||typ>12||!count(k)||(!typ&&k))return false;while(k--)if(!payload(typ,d+1))return false;return true;
  case 10:return compound(d,[&](uint8_t typ,std::string_view,unsigned depth){return payload(typ,depth);});
  case 11:return count(k)&&k<=(n-i)/4&&skip(size_t(k)*4);
  case 12:return count(k)&&k<=(n-i)/8&&skip(size_t(k)*8);default:return false;}
 }
};
// Normalize valid Java modified-UTF8 surrogate pairs to canonical UTF-8.
// Matching official StringTag reads DataInput.readUTF; do not retain isolated
// surrogates, controls, overlong forms or invalid sequence bytes.
// A line holds at most 384 UTF-8 bytes. No markup parsing or URL activation.
void append_text(std::string& out,std::string_view s,bool& partial){
 for(size_t i=0;i<s.size();){
  const unsigned b=uint8_t(s[i]);unsigned len=0;uint32_t cp=0,min=0;
  if(b<128){len=1;cp=b;}
  else if(b>=0xc2&&b<=0xdf){len=2;cp=b&31;min=128;}
  else if(b>=0xe0&&b<=0xef){len=3;cp=b&15;min=2048;}
  else if(b>=0xf0&&b<=0xf4){len=4;cp=b&7;min=65536;}
  if(!len||len>s.size()-i){partial=true;++i;continue;}
  bool valid=true;for(unsigned j=1;j<len;++j){auto a=uint8_t(s[i+j]);if((a&192)!=128){valid=false;break;}cp=(cp<<6)|(a&63);}
  if(!valid||cp<min||cp>0x10ffff){partial=true;++i;continue;}
  if(cp>=0xd800&&cp<=0xdbff&&len==3&&s.size()-i>=6){
   const auto a=uint8_t(s[i+3]),b=uint8_t(s[i+4]),c=uint8_t(s[i+5]);
   if(a==0xed&&b>=0xb0&&b<=0xbf&&(c&192)==128){
    const uint32_t low=((a&15u)<<12)|((b&63u)<<6)|(c&63u);
    cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);
    if(out.size()+4>384){partial=true;return;}
    out.push_back(char(0xf0|(cp>>18)));out.push_back(char(0x80|((cp>>12)&63)));out.push_back(char(0x80|((cp>>6)&63)));out.push_back(char(0x80|(cp&63)));i+=6;continue;
   }
  }
  if(cp>=0xd800&&cp<=0xdfff){partial=true;i+=len;continue;}
  if(cp<32||(cp>=127&&cp<=159)||(cp>=0x202a&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)){partial=true;i+=len;continue;}
  if(out.size()+len>384){partial=true;return;}out.append(s.substr(i,len));i+=len;
 }
}
bool identifier(std::string_view s,bool namespace_required){
 if(s.empty()||s.size()>128)return false;
 unsigned colons=0;for(char c:s){if(c==':'){++colons;continue;}if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'))return false;}
 if(colons!=(namespace_required?1u:0u)||s.front()==':'||s.back()==':')return false;
 if(!namespace_required)return s.find('/')==s.npos&&s.find('.')==s.npos;
 const auto colon=s.find(':');if(s.substr(0,colon).find('/')!=s.npos)return false;
 auto path=s.substr(colon+1);
 while(true){auto slash=path.find('/');auto part=path.substr(0,slash);if(part.empty()||part=="."||part=="..")return false;if(slash==s.npos)break;path.remove_prefix(slash+1);}
 return true;
}
bool component(Reader& r,uint8_t t,unsigned d,std::string& out,bool& partial,bool* literal=nullptr){
 if(!r.enter(d))return false;
 if(t==8){std::string_view text;if(!r.str(text))return false;append_text(out,text,partial);return true;}
 if(t==9){if(literal)*literal=false;uint8_t typ;uint32_t n;if(!r.byte(typ)||typ>12||!r.count(n)||(!typ&&n)||n>64)return false;while(n--)if(!component(r,typ,d+1,out,partial))return false;return true;}
 if(t==10){
  std::string base,extra;bool text=false,ex=false;
  bool ok=r.compound(d,[&](uint8_t typ,std::string_view k,unsigned depth){
   if(k=="text"||k.empty()){if(text)return false;text=true;if(literal&&(k!="text"||typ!=8))*literal=false;return component(r,typ,depth,base,partial);}
   if(literal)*literal=false;
   if(k=="extra"){if(ex)return false;ex=true;return component(r,typ,depth,extra,partial);}
   // Nonliteral components are not resolved. Styling/action objects ignored.
   if(k=="translate"||k=="score"||k=="selector"||k=="nbt"||k=="keybind")partial=true;
   return r.payload(typ,depth);
  });
  if(!ok)return false;
  if(!text&&!ex)partial=true;
  if(literal&&!text)*literal=false;
  append_text(out,base,partial);append_text(out,extra,partial);return true;
 }
 if(literal)*literal=false;
 partial=true;return r.payload(t,d);
}
bool sign_face(Reader& r,unsigned d,SignVisualFace& face){
 face.present=true;bool messages=false,color=false,glow=false,literal=true;
 const bool ok=r.compound(d,[&](uint8_t t,std::string_view k,unsigned depth){
  if(k=="messages"){
   if(messages||t!=9)return false;
   messages=true;uint8_t typ;uint32_t n;if(!r.byte(typ)||typ<1||typ>12||!r.count(n)||n!=4)return false;
   for(auto& line:face.messages)if(!component(r,typ,depth+1,line,face.partial,&literal))return false;
   return true;
  }
  if(k=="color"){std::string_view s;if(color||t!=8||!r.str(s)||!identifier(s,false))return false;color=true;face.color=s;return true;}
  if(k=="has_glowing_text"){uint8_t b;if(glow||t!=1||!r.byte(b)||b>1)return false;glow=true;face.glowing=b;return true;}
  if(k=="filtered_messages")literal=false;
  return r.payload(t,depth);
 })&&messages;
 face.literal_only=ok&&literal&&!face.partial;return ok;
}
}
bool decode_sign_visual(const uint8_t* p,size_t n,SignVisual& out){
 if(!p||n<2||n>65536)return false;
 Reader r{p,n};uint8_t root;SignVisual next;bool wax=false;
 if(!r.byte(root)||root!=10||!r.compound(0,[&](uint8_t t,std::string_view k,unsigned d){
  if(k=="front_text")return t==10&&!next.front.present&&sign_face(r,d,next.front);
  if(k=="back_text")return t==10&&!next.back.present&&sign_face(r,d,next.back);
  if(k=="is_waxed"){uint8_t v;if(wax||t!=1||!r.byte(v)||v>1)return false;wax=true;next.waxed=v;return true;}
  return r.payload(t,d);
 })||r.i!=n||(!next.front.present&&!next.back.present))return false;
 out=std::move(next);return true;
}
bool decode_sign_editable(const uint8_t* bytes,size_t size,bool back,std::array<std::string,4>& out){
 SignVisual sign;if(!decode_sign_visual(bytes,size,sign)||sign.waxed)return false;
 const auto& face=back?sign.back:sign.front;if(!face.present||!face.literal_only||face.partial)return false;
 out=face.messages;return true;
}
bool decode_banner_visual(const uint8_t* p,size_t n,BannerVisual& out){
 if(!p||n<2||n>65536)return false;
 Reader r{p,n};uint8_t root;BannerVisual next;
 if(!r.byte(root)||root!=10||!r.compound(0,[&](uint8_t t,std::string_view k,unsigned d){
  if(k!="patterns")return r.payload(t,d);
  if(next.present||t!=9)return false;
  next.present=true;uint8_t typ;uint32_t count;if(!r.byte(typ)||!r.count(count)||count>64||(count&&typ!=10)||(!count&&typ!=0&&typ!=10))return false;
  next.patterns.resize(count);
  for(auto& pat:next.patterns){
   if(!r.compound(d+1,[&](uint8_t tag,std::string_view field,unsigned depth){
    if(field=="pattern"||field=="color"){std::string_view s;if(tag!=8||!r.str(s)||!identifier(s,field=="pattern"))return false;auto& dst=field=="pattern"?pat.pattern:pat.color;if(!dst.empty())return false;dst=s;return true;}
    return r.payload(tag,depth);
   })||pat.pattern.empty()||pat.color.empty())return false;
  }
  return true;
 })||r.i!=n)return false;
 out=std::move(next);return true;
}
bool decode_moving_piston_visual(const uint8_t* p,size_t n,MovingPistonVisual& out){
 if(!p||n<2||n>65536)return false;
 Reader r{p,n};uint8_t root;MovingPistonVisual next;bool state=false,facing=false,progress=false,extending=false,source=false;
 if(!r.byte(root)||root!=10||!r.compound(0,[&](uint8_t t,std::string_view key,unsigned depth){
  if(key=="blockState"){
   if(state||t!=10)return false;
   state=true;bool name=false;
   return r.compound(depth,[&](uint8_t typ,std::string_view field,unsigned d){
    if(field=="Name"){std::string_view v;if(name||typ!=8||!r.str(v)||!identifier(v,true))return false;name=true;next.block_name=v;return true;}
    if(field=="Properties"){
     if(next.properties_present||typ!=10)return false;
     next.properties_present=true;
     return r.compound(d,[&](uint8_t pt,std::string_view property,unsigned){std::string_view value;if(pt!=8||!identifier(property,false)||!r.str(value)||!identifier(value,false)||next.properties.size()>=16||std::any_of(next.properties.begin(),next.properties.end(),[&](const auto& a){return a.key==property;}))return false;next.properties.push_back({std::string(property),std::string(value)});return true;});
    }
    return false;
   })&&name;
  }
  if(key=="facing"){uint32_t value;if(facing||t!=3||!r.be(4,value)||value>5)return false;facing=true;next.facing=uint8_t(value);return true;}
  if(key=="progress"){uint32_t raw;if(progress||t!=5||!r.be(4,raw))return false;std::memcpy(&next.progress,&raw,4);if(!std::isfinite(next.progress)||next.progress<0||next.progress>1)return false;progress=true;return true;}
  if(key=="extending"||key=="source"){auto& seen=key=="extending"?extending:source;auto& flag=key=="extending"?next.extending:next.source;uint8_t value;if(seen||t!=1||!r.byte(value)||value>1)return false;seen=true;flag=value!=0;return true;}
  return r.payload(t,depth);
 })||r.i!=n||!state||!facing||!progress||!extending||!source)return false;
 std::sort(next.properties.begin(),next.properties.end(),[](const auto& a,const auto& b){return a.key<b.key;});out=std::move(next);return true;
}
bool plan_moving_piston_visual(const MovingPistonVisual& value,PistonStateResolve resolve,const void* context,MovingPistonPlan& output){
 if(!resolve||!identifier(value.block_name,true)||value.facing>5||!std::isfinite(value.progress)||value.progress<0||value.progress>1||value.properties.size()>16||(!value.properties_present&&!value.properties.empty()))return false;
 uint32_t carried=0;if(!resolve(value.block_name,value.properties,!value.properties_present,carried,context))return false;
 auto props=value.properties;auto replace=[&](std::string_view key,std::string_view v){for(auto& p:props)if(p.key==key){p.value=v;return true;}return false;};
 constexpr std::array<std::array<float,3>,6> normals={{{0,-1,0},{0,1,0},{0,0,-1},{0,0,1},{-1,0,0},{1,0,0}}};
 const float shift=value.extending?value.progress-1.f:1.f-value.progress;MovingPistonPlan next;
 auto& moving=next.parts[0];for(unsigned i=0;i<3;++i)moving.offset[i]=normals[value.facing][i]*shift;moving.state=carried;next.count=1;
 if(value.block_name=="minecraft:piston_head"){
  if(!replace("short",value.progress<=.5f?"true":"false")||!resolve(value.block_name,props,false,moving.state,context))return false;
 }else if(value.source&&!value.extending){
  const bool sticky=value.block_name=="minecraft:sticky_piston";if(!sticky&&value.block_name!="minecraft:piston")return false;
  std::string facing;for(const auto& p:props)if(p.key=="facing")facing=p.value;if(facing.empty())return false;
  std::vector<PistonStateProperty> head={{"facing",facing},{"short",value.progress>=.5f?"true":"false"},{"type",sticky?"sticky":"normal"}};
  if(!resolve("minecraft:piston_head",head,false,moving.state,context)||!replace("extended","true")||!resolve(value.block_name,props,false,next.parts[1].state,context))return false;
  next.count=2;
 }
 output=next;return true;
}
std::string sign_console_preview(const SignVisual& sign,bool back,std::size_t columns){
 const auto& face=back?sign.back:sign.front;
 if(!face.present)return "Sign text unavailable\n";
 columns=std::min<std::size_t>(columns,40);
 std::string out=back?"Sign back\n":"Sign front\n";
 for(const auto& line:face.messages){
  size_t used=0;for(size_t i=0;i<line.size()&&used<columns;){
   const auto c=uint8_t(line[i++]);
   if(c>=32&&c<=126)out.push_back(char(c));
   else{out.push_back('?');while(i<line.size()&&(uint8_t(line[i])&192)==128)++i;}
   ++used;
  }
  out.push_back('\n');
 }
 if(face.partial)out+="Partial text\n";
 return out;
}

}
