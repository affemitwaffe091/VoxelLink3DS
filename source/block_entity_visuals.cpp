#include "block_entity_visuals.hpp"
#include <algorithm>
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
// Keep valid UTF-8 scalar bytes; reject controls and invalid sequence forms.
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
  if(!valid||cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)){partial=true;++i;continue;}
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
bool component(Reader& r,uint8_t t,unsigned d,std::string& out,bool& partial){
 if(!r.enter(d))return false;
 if(t==8){std::string_view text;if(!r.str(text))return false;append_text(out,text,partial);return true;}
 if(t==9){uint8_t typ;uint32_t n;if(!r.byte(typ)||typ>12||!r.count(n)||(!typ&&n)||n>64)return false;while(n--)if(!component(r,typ,d+1,out,partial))return false;return true;}
 if(t==10){
  std::string base,extra;bool text=false,ex=false;
  bool ok=r.compound(d,[&](uint8_t typ,std::string_view k,unsigned depth){
   if(k=="text"||k.empty()){if(text)return false;text=true;return component(r,typ,depth,base,partial);}
   if(k=="extra"){if(ex)return false;ex=true;return component(r,typ,depth,extra,partial);}
   // Nonliteral components are not resolved. Styling/action objects ignored.
   if(k=="translate"||k=="score"||k=="selector"||k=="nbt"||k=="keybind")partial=true;
   return r.payload(typ,depth);
  });
  if(!ok)return false;
  if(!text&&!ex)partial=true;
  append_text(out,base,partial);append_text(out,extra,partial);return true;
 }
 partial=true;return r.payload(t,d);
}
bool sign_face(Reader& r,unsigned d,SignVisualFace& face){
 face.present=true;bool messages=false,color=false,glow=false;
 return r.compound(d,[&](uint8_t t,std::string_view k,unsigned depth){
  if(k=="messages"){
   if(messages||t!=9)return false;
   messages=true;uint8_t typ;uint32_t n;if(!r.byte(typ)||typ<1||typ>12||!r.count(n)||n!=4)return false;
   for(auto& line:face.messages)if(!component(r,typ,depth+1,line,face.partial))return false;
   return true;
  }
  if(k=="color"){std::string_view s;if(color||t!=8||!r.str(s)||!identifier(s,false))return false;color=true;face.color=s;return true;}
  if(k=="has_glowing_text"){uint8_t b;if(glow||t!=1||!r.byte(b)||b>1)return false;glow=true;face.glowing=b;return true;}
  return r.payload(t,depth);
 })&&messages;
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
