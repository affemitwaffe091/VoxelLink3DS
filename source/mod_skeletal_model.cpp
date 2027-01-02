#include "mod_skeletal_model.hpp"
#include <jansson.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <set>
namespace mc {
namespace {
constexpr size_t max_geometry_bytes=256*1024,max_animation_bytes=512*1024;
struct Json {json_t* v=nullptr;~Json(){if(v)json_decref(v);}};
bool bounded_json(const uint8_t* b,size_t n,size_t cap,Json& out){
 if(!b||!n||n>cap)return false;
 unsigned depth=0;bool quoted=false,escape=false;
 for(size_t i=0;i<n;++i){const auto c=b[i];if(quoted){if(escape)escape=false;else if(c=='\\')escape=true;else if(c=='"')quoted=false;continue;}if(c=='"')quoted=true;else if(c=='{'||c=='['){if(++depth>24)return false;}else if(c=='}'||c==']'){if(!depth)return false;--depth;}}
 if(depth||quoted)return false;
 out.v=json_loadb(reinterpret_cast<const char*>(b),n,JSON_REJECT_DUPLICATES,nullptr);return json_is_object(out.v);
}
bool allowed(json_t* o,std::initializer_list<const char*> names){if(!json_is_object(o))return false;const char* k;json_t* v;json_object_foreach(o,k,v){bool valid=false;for(auto* name:names)if(!std::strcmp(name,k)){valid=true;break;}if(!valid)return false;}return true;}
json_t* field(json_t* v,const char* key){return json_object_get(v,key);}
bool name_ok(std::string_view name){if(name.empty()||name.size()>128)return false;for(unsigned char c:name)if(c<33||c>126||c=='\\'||c=='"')return false;return true;}
bool string_value(json_t* v,std::string& out){if(!json_is_string(v))return false;std::string_view view(json_string_value(v),json_string_length(v));if(!name_ok(view))return false;out.assign(view);return true;}
bool number(json_t* v,float& out,float low,float high){if(!json_is_number(v))return false;const double d=json_number_value(v);if(!std::isfinite(d)||d<low||d>high)return false;out=float(d);return true;}
bool vec3(json_t* v,SkeletonVec& out,float low=-1024,float high=1024){if(!json_is_array(v)||json_array_size(v)!=3)return false;for(unsigned i=0;i<3;++i)if(!number(json_array_get(v,i),out[i],low,high))return false;return true;}
bool optional_vec(json_t* o,const char* key,SkeletonVec& out,float low=-1024,float high=1024){auto* v=field(o,key);return !v||vec3(v,out,low,high);}
bool boolean(json_t* o,const char* key,bool& out){auto* v=field(o,key);if(!v)return true;if(!json_is_boolean(v))return false;out=json_is_true(v);return true;}
bool dimensions(json_t* o,const char* key,unsigned& n){auto* v=field(o,key);float value;if(!number(v,value,1,256)||std::floor(value)!=value)return false;n=unsigned(value);return true;}
bool uv_pair(json_t* v,float& a,float& b){return json_is_array(v)&&json_array_size(v)==2&&number(json_array_get(v,0),a,-256,256)&&number(json_array_get(v,1),b,-256,256);}
bool valid_uv(const SkeletonUv& f,unsigned w,unsigned h){return !f.present||(std::min(f.u,f.u+f.w)>=0&&std::max(f.u,f.u+f.w)<=w&&std::min(f.v,f.v+f.h)>=0&&std::max(f.v,f.v+f.h)<=h);}
std::pair<float,float> face_size(const SkeletonVec& p,unsigned face){if(face<2)return {p[2],p[1]};if(face<4)return {p[0],p[2]};return {p[0],p[1]};}
const char* face_names[]={"west","east","down","up","north","south"};
bool cube(json_t* v,SkeletonCube& out,const SkeletonVec& parent_pivot,bool parent_mirror,float parent_inflate,unsigned tex_w,unsigned tex_h,SkeletonDialect dialect){
 if(!allowed(v,{"origin","size","uv","pivot","rotation","inflate","mirror"}))return false;
 SkeletonCube c;c.pivot=parent_pivot;c.mirror=parent_mirror;c.inflate=parent_inflate;
 if(!vec3(field(v,"origin"),c.origin)||!vec3(field(v,"size"),c.size,0,256)||!optional_vec(v,"pivot",c.pivot)||!optional_vec(v,"rotation",c.rotation,-3600,3600)||!boolean(v,"mirror",c.mirror))return false;
 if(auto* i=field(v,"inflate"))if(!number(i,c.inflate,-16,16))return false;
 unsigned positive=0;for(float n:c.size){if(n+2*c.inflate<0)return false;positive+=n+2*c.inflate>0;}if(positive<2)return false;
 auto* uv=field(v,"uv");if(json_is_array(uv)){
  float u=0,w=0;if(!uv_pair(uv,u,w))return false;const auto x=dialect==SkeletonDialect::geckolib4?std::floor(c.size[0]):c.size[0],y=dialect==SkeletonDialect::geckolib4?std::floor(c.size[1]):c.size[1],z=dialect==SkeletonDialect::geckolib4?std::floor(c.size[2]):c.size[2];
  c.faces={SkeletonUv{u,w+z,z,y,true},SkeletonUv{u+z+x,w+z,z,y,true},SkeletonUv{u+z+x,w,x,z,true},SkeletonUv{u+z,w,x,z,true},SkeletonUv{u+z,w+z,x,y,true},SkeletonUv{u+2*z+x,w+z,x,y,true}};
  if(dialect==SkeletonDialect::geckolib4){std::swap(c.faces[0],c.faces[1]);c.faces[2].v+=z;c.faces[2].h=-z;}
 }else if(json_is_object(uv)){
  const char* k;json_t* f;json_object_foreach(uv,k,f){unsigned face=0;for(;face<6&&std::strcmp(k,face_names[face]);++face){}if(face==6||!allowed(f,{"uv","uv_size","material_instance","uv_rotation"}))return false;
   if(auto* mat=field(f,"material_instance")){std::string s;if(!string_value(mat,s)||s!="default")return false;}
   auto& d=c.faces[face];if(!uv_pair(field(f,"uv"),d.u,d.v))return false;const auto size=face_size(c.size,face);d.w=size.first;d.h=size.second;if(auto* sz=field(f,"uv_size"))if(!uv_pair(sz,d.w,d.h))return false;if(auto* rot=field(f,"uv_rotation")){if(!json_is_integer(rot)||json_integer_value(rot)<0||json_integer_value(rot)>270||json_integer_value(rot)%90)return false;d.quarter=uint8_t(json_integer_value(rot)/90);}d.present=true;
  }
 }else return false;
 for(const auto& f:c.faces)if(!valid_uv(f,tex_w,tex_h))return false;
 if(dialect==SkeletonDialect::geckolib4){c.origin[0]=-c.origin[0]-c.size[0];c.pivot[0]=-c.pivot[0];c.rotation[0]=-c.rotation[0];c.rotation[1]=-c.rotation[1];}
 out=std::move(c);return true;
}
bool version(json_t* v,std::initializer_list<const char*> values){std::string s;if(!string_value(v,s))return false;for(auto* a:values)if(s==a)return true;return false;}
int bone_index(const ModSkeletalModel& model,std::string_view name){for(unsigned i=0;i<model.bones.size();++i)if(model.bones[i].name==name)return int(i);return -1;}
bool timestamp(const char* key,double& out){if(!key||!*key)return false;double a=0,div=1;bool fractional=false,digit=false;unsigned n=0;for(char c; (c=*key++);){if(++n>20)return false;if(c=='.'&&!fractional){fractional=true;continue;}if(c<'0'||c>'9')return false;digit=true;if(fractional){div*=10;a+=(c-'0')/div;}else a=a*10+c-'0';if(a>3600)return false;}if(!digit)return false;out=a;return true;}
bool channel_value(json_t* v,SkeletonVec& out,std::array<int16_t,3>& refs,float low,float high,bool uniform,ModSkeletalClip& clip,uint32_t enabled){
 auto value=[&](json_t* node,float& f,int16_t& ref){if(json_is_number(node))return number(node,f,low,high);if(!enabled||!json_is_string(node)||clip.expressions.size()>=64)return false;std::string_view expression(json_string_value(node),json_string_length(node));ModNumericExpression program;if(!compile_mod_numeric_expression(expression,enabled,program))return false;clip.expressions.push_back(std::move(program));ref=int16_t(clip.expressions.size());f=0;return true;};
 if(uniform&&(json_is_number(v)||json_is_string(v))){float f=0;int16_t ref=0;if(!value(v,f,ref))return false;out.fill(f);refs.fill(ref);return true;}
 if(!json_is_array(v)||json_array_size(v)!=3)return false;
 for(unsigned i=0;i<3;++i)if(!value(json_array_get(v,i),out[i],refs[i]))return false;
 return true;
}
bool easing(json_t* v,SkeletonInterpolation& out){std::string name;if(!string_value(v,name))return false;for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
 const char* names[]={"linear","catmullrom","easeinsine","easeoutsine","easeinoutsine","easeinquad","easeoutquad","easeinoutquad","easeincubic","easeoutcubic","easeinoutcubic","easeinquart","easeoutquart","easeinoutquart","easeinquint","easeoutquint","easeinoutquint","easeincirc","easeoutcirc","easeinoutcirc"};
 if(name=="none"){out=SkeletonInterpolation::linear;return true;}for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i)if(name==names[i]){out=SkeletonInterpolation(i);return true;}return false;
}
bool vector_object(json_t* node,SkeletonKey& frame,float low,float high,bool uniform,ModSkeletalClip& clip,uint32_t enabled){if(!allowed(node,{"vector","easing","easingArgs"})||!channel_value(field(node,"vector"),frame.pre,frame.pre_expr,low,high,uniform,clip,enabled))return false;frame.post=frame.pre;frame.post_expr=frame.pre_expr;if(auto* type=field(node,"easing"))if(!easing(type,frame.interpolation))return false;if(auto* args=field(node,"easingArgs"))if(!json_is_array(args)||json_array_size(args)!=0)return false;return true;}
bool boundary_value(json_t* node,SkeletonVec& out,std::array<int16_t,3>& refs,float low,float high,bool uniform,ModSkeletalClip& clip,uint32_t enabled){if(json_is_object(node)){if(!allowed(node,{"vector"}))return false;node=field(node,"vector");}return channel_value(node,out,refs,low,high,uniform,clip,enabled);}
bool channel(json_t* v,SkeletonChannel& output,float low,float high,bool uniform,size_t& total,ModSkeletalClip& clip,uint32_t enabled){if(!v)return true;SkeletonChannel c;
 if(json_is_array(v)||(uniform&&(json_is_number(v)||json_is_string(v)))){SkeletonKey k;if(!channel_value(v,k.pre,k.pre_expr,low,high,uniform,clip,enabled))return false;k.post=k.pre;k.post_expr=k.pre_expr;c.keys.push_back(k);}
 else if(json_is_object(v)&&field(v,"vector")){SkeletonKey k;if(!vector_object(v,k,low,high,uniform,clip,enabled))return false;c.keys.push_back(k);}
 else if(json_is_object(v)){if(!json_object_size(v)||json_object_size(v)>256)return false;const char* k;json_t* item;json_object_foreach(v,k,item){SkeletonKey frame;if(!timestamp(k,frame.time))return false;
   if(json_is_object(item)&&field(item,"vector")){if(!vector_object(item,frame,low,high,uniform,clip,enabled))return false;}
   else if(json_is_object(item)){if(!allowed(item,{"pre","post","lerp_mode"}))return false;auto* pre=field(item,"pre"),*post=field(item,"post");if(!pre&&!post)return false;if(pre&&!boundary_value(pre,frame.pre,frame.pre_expr,low,high,uniform,clip,enabled))return false;if(post&&!boundary_value(post,frame.post,frame.post_expr,low,high,uniform,clip,enabled))return false;if(!pre){frame.pre=frame.post;frame.pre_expr=frame.post_expr;}if(!post){frame.post=frame.pre;frame.post_expr=frame.pre_expr;}if(auto* lerp=field(item,"lerp_mode")){if(!easing(lerp,frame.interpolation))return false;}}
   else {if(!channel_value(item,frame.pre,frame.pre_expr,low,high,uniform,clip,enabled))return false;frame.post=frame.pre;frame.post_expr=frame.pre_expr;}c.keys.push_back(frame);
  }}else return false;
 std::sort(c.keys.begin(),c.keys.end(),[](const auto& a,const auto& b){return a.time<b.time;});for(size_t i=1;i<c.keys.size();++i)if(c.keys[i].time<=c.keys[i-1].time)return false;
 if(c.keys.size()>mod_skeleton_max_keys-total)return false;
 total+=c.keys.size();output=std::move(c);return true;
}
}
bool parse_mod_skeletal_geometry(const uint8_t* bytes,size_t size,std::string_view identifier,ModSkeletalModel& output,SkeletonDialect dialect){
 if(!name_ok(identifier)||(dialect!=SkeletonDialect::bedrock&&dialect!=SkeletonDialect::geckolib4))return false;
 Json j;if(!bounded_json(bytes,size,max_geometry_bytes,j)||!allowed(j.v,{"format_version","minecraft:geometry"})||!version(field(j.v,"format_version"),{"1.12.0","1.14.0","1.16.0","1.19.0","1.21.0"}))return false;
 auto* geometries=field(j.v,"minecraft:geometry");if(!json_is_array(geometries)||!json_array_size(geometries)||json_array_size(geometries)>32)return false;
 json_t* selected=nullptr;for(size_t i=0;i<json_array_size(geometries);++i){auto* entry=json_array_get(geometries,i);std::string name;if(!string_value(field(field(entry,"description"),"identifier"),name))return false;if(name==identifier){if(selected)return false;selected=entry;}}
 if(!selected||!allowed(selected,{"description","bones"}))return false;
 ModSkeletalModel model;model.identifier=identifier;model.dialect=dialect;auto* desc=field(selected,"description");
 if(!allowed(desc,{"identifier","texture_width","texture_height","visible_bounds_width","visible_bounds_height","visible_bounds_offset"})||!dimensions(desc,"texture_width",model.width)||!dimensions(desc,"texture_height",model.height))return false;
 auto* bones=field(selected,"bones");if(!json_is_array(bones)||!json_array_size(bones)||json_array_size(bones)>mod_skeleton_max_bones)return false;
 std::vector<std::string> parents;std::set<std::string> locators;
 for(size_t i=0;i<json_array_size(bones);++i){auto* b=json_array_get(bones,i);SkeletonBone bone;std::string parent;bool mirror=false;float inflate=0;
  if(!allowed(b,{"name","parent","pivot","rotation","mirror","inflate","cubes","locators"})||!string_value(field(b,"name"),bone.name)||bone_index(model,bone.name)>=0||!optional_vec(b,"pivot",bone.pivot)||!optional_vec(b,"rotation",bone.rotation,-3600,3600)||!boolean(b,"mirror",mirror))return false;
  if(auto* p=field(b,"parent"))if(!string_value(p,parent))return false;
  if(auto* p=field(b,"inflate"))if(!number(p,inflate,-16,16))return false;
  if(auto* cubes=field(b,"cubes")){if(!json_is_array(cubes)||json_array_size(cubes)>mod_skeleton_max_cubes-model.cubes)return false;for(size_t q=0;q<json_array_size(cubes);++q){SkeletonCube c;if(!cube(json_array_get(cubes,q),c,bone.pivot,mirror,inflate,model.width,model.height,dialect))return false;bone.cubes.push_back(std::move(c));++model.cubes;}}
  if(auto* ls=field(b,"locators")){if(!json_is_object(ls)||json_object_size(ls)>16)return false;const char* k;json_t* node;json_object_foreach(ls,k,node){SkeletonLocator loc;loc.name=k;if(!name_ok(loc.name)||locators.size()>=128||!locators.insert(bone.name+":"+loc.name).second)return false;if(json_is_array(node)){if(!vec3(node,loc.position))return false;}else if(!allowed(node,{"offset","rotation","ignore_inherited_scale"})||!vec3(field(node,"offset"),loc.position)||!optional_vec(node,"rotation",loc.rotation,-3600,3600)||(field(node,"ignore_inherited_scale")&&!json_is_false(field(node,"ignore_inherited_scale"))))return false;bone.locators.push_back(std::move(loc));}}
  parents.push_back(std::move(parent));model.bones.push_back(std::move(bone));
 }
 if(!model.cubes)return false;
 if(dialect==SkeletonDialect::geckolib4)for(auto& bone:model.bones){bone.pivot[0]=-bone.pivot[0];bone.rotation[0]=-bone.rotation[0];bone.rotation[1]=-bone.rotation[1];for(auto& l:bone.locators){l.position[0]=-l.position[0];l.rotation[0]=-l.rotation[0];l.rotation[1]=-l.rotation[1];}}
 for(unsigned i=0;i<model.bones.size();++i)if(!parents[i].empty()){const int p=bone_index(model,parents[i]);if(p<0||p==int(i))return false;model.bones[i].parent=p;}
 // Parent-first deterministic topological ordering without recursive stack.
 std::vector<uint8_t> ready(model.bones.size());while(model.order.size()<model.bones.size()){bool progress=false;for(unsigned i=0;i<model.bones.size();++i)if(!ready[i]&&(model.bones[i].parent<0||ready[unsigned(model.bones[i].parent)])){ready[i]=1;model.order.push_back(i);progress=true;}if(!progress)return false;}
 output=std::move(model);return true;
}
bool parse_mod_skeletal_animation(const uint8_t* bytes,size_t size,std::string_view name,const ModSkeletalModel& model,ModSkeletalClip& output,uint32_t explicit_numeric_queries){
 if((explicit_numeric_queries&~mod_numeric_query_mask)||!name_ok(name)||model.bones.empty()||model.bones.size()>mod_skeleton_max_bones)return false;
 Json j;if(!bounded_json(bytes,size,max_animation_bytes,j)||!allowed(j.v,{"format_version","animations"})||((field(j.v,"format_version")||model.dialect!=SkeletonDialect::geckolib4)&&!version(field(j.v,"format_version"),{"1.8.0","1.10.0","1.12.0"})))return false;auto* list=field(j.v,"animations");if(!json_is_object(list)||json_object_size(list)>256)return false;
 std::string exact(name);auto* selected=field(list,exact.c_str());if(!allowed(selected,{"loop","animation_length","bones","override_previous_animation"}))return false;
 ModSkeletalClip c;c.name=name;c.model_identifier=model.identifier;c.dialect=model.dialect;if(auto* loop=field(selected,"loop")){if(json_is_boolean(loop))c.loop=json_is_true(loop)?SkeletonLoop::loop:SkeletonLoop::once;else {std::string v;if(!string_value(loop,v)||v!="hold_on_last_frame")return false;c.loop=SkeletonLoop::hold;}}
 if(!boolean(selected,"override_previous_animation",c.override_previous))return false;
 float declared=0;bool known_duration=field(selected,"animation_length")!=nullptr;if(known_duration&&!number(field(selected,"animation_length"),declared,0,3600))return false;
 auto* tracks=field(selected,"bones");if(!json_is_object(tracks)||json_object_size(tracks)>model.bones.size())return false;size_t total=0;double max_time=0;const char* key;json_t* node;
 json_object_foreach(tracks,key,node){const int bone=bone_index(model,key);if(bone<0||!allowed(node,{"position","rotation","scale"}))return false;SkeletonTrack t;t.bone=unsigned(bone);
  if(!channel(field(node,"position"),t.position,-1024,1024,false,total,c,explicit_numeric_queries)||!channel(field(node,"rotation"),t.rotation,-3600,3600,false,total,c,explicit_numeric_queries)||!channel(field(node,"scale"),t.scale,0,16,true,total,c,explicit_numeric_queries))return false;
  if(model.dialect==SkeletonDialect::geckolib4)for(auto& key:t.rotation.keys){key.pre[0]=-key.pre[0];key.pre[1]=-key.pre[1];key.post[0]=-key.post[0];key.post[1]=-key.post[1];key.pre_expr[0]=-key.pre_expr[0];key.pre_expr[1]=-key.pre_expr[1];key.post_expr[0]=-key.post_expr[0];key.post_expr[1]=-key.post_expr[1];}
  for(const auto* ch:{&t.position,&t.rotation,&t.scale})if(!ch->keys.empty())max_time=std::max(max_time,ch->keys.back().time);
  c.tracks.push_back(std::move(t));
 }
 c.duration=known_duration?declared:max_time;if(c.duration+1e-5<max_time||(c.loop==SkeletonLoop::loop&&c.duration<=0))return false;
 output=std::move(c);return true;
}
namespace {
SkeletonMatrix multiply(const SkeletonMatrix& a,const SkeletonMatrix& b)noexcept{
 SkeletonMatrix c;for(unsigned r=0;r<3;++r){for(unsigned col=0;col<3;++col){c.m[r*4+col]=0;for(unsigned k=0;k<3;++k)c.m[r*4+col]+=a.m[r*4+k]*b.m[k*4+col];}c.m[r*4+3]=a.m[r*4+3];for(unsigned k=0;k<3;++k)c.m[r*4+3]+=a.m[r*4+k]*b.m[k*4+3];}return c;
}
SkeletonMatrix translation(SkeletonVec p)noexcept{SkeletonMatrix m;m.m[3]=p[0];m.m[7]=p[1];m.m[11]=p[2];return m;}
SkeletonMatrix scale_matrix(SkeletonVec v)noexcept{SkeletonMatrix m;m.m[0]=v[0];m.m[5]=v[1];m.m[10]=v[2];return m;}
SkeletonMatrix rotation_matrix(SkeletonVec d)noexcept{
 constexpr float rad=.017453292519943295f;for(auto& x:d)x=std::remainder(x,360.f)*rad;
 const float x=std::cos(d[0]),xx=std::sin(d[0]),y=std::cos(d[1]),yy=std::sin(d[1]),z=std::cos(d[2]),zz=std::sin(d[2]);
 SkeletonMatrix rx,ry,rz;rx.m={1,0,0,0,0,x,-xx,0,0,xx,x,0};ry.m={y,0,yy,0,0,1,0,0,-yy,0,y,0};rz.m={z,-zz,0,0,zz,z,0,0,0,0,1,0};return multiply(rz,multiply(ry,rx));
}
SkeletonVec add(SkeletonVec a,SkeletonVec b)noexcept{for(unsigned i=0;i<3;++i)a[i]+=b[i];return a;}
SkeletonVec neg(SkeletonVec a)noexcept{for(auto& d:a)d=-d;return a;}
SkeletonMatrix around(SkeletonVec pivot,SkeletonVec rot,SkeletonVec position={},SkeletonVec scale={1,1,1})noexcept{
 return multiply(translation(add(pivot,position)),multiply(rotation_matrix(rot),multiply(scale_matrix(scale),translation(neg(pivot)))));
}
bool finite(const SkeletonMatrix& m)noexcept{for(float x:m.m)if(!std::isfinite(x)||std::abs(x)>1e6f)return false;return true;}
float ease_parameter(float t,SkeletonInterpolation mode){const unsigned v=unsigned(mode);if(v<2)return t;const unsigned group=(v-2)/3,kind=(v-2)%3;auto shape=[&](float x){switch(group){case 0:return 1.f-std::cos(x*1.57079632679f);case 1:return x*x;case 2:return x*x*x;case 3:return x*x*x*x;case 4:return x*x*x*x*x;case 5:return 1.f-std::sqrt(std::max(0.f,1.f-x*x));default:return x;}};if(kind==0)return shape(t);if(kind==1)return 1.f-shape(1.f-t);return t<.5f?.5f*shape(2.f*t):1.f-.5f*shape(2.f-2.f*t);}
bool animation_value(const SkeletonVec& v,const std::array<int16_t,3>& refs,const ModSkeletalClip& clip,const ModNumericQueries* queries,float lo,float hi,SkeletonVec& out){out=v;for(unsigned i=0;i<3;++i){if(refs[i]){const auto j=unsigned(std::abs(int(refs[i]))-1);double n=0;if(j>=clip.expressions.size()||!queries||!evaluate_mod_numeric_expression(clip.expressions[j],*queries,n))return false;out[i]=float(refs[i]<0?-n:n);}if(!std::isfinite(out[i])||out[i]<lo||out[i]>hi)return false;}return true;}
bool sample(const SkeletonChannel& channel,double t,SkeletonVec fallback,const ModSkeletalClip& clip,const ModNumericQueries* queries,float lo,float hi,SkeletonVec& value){
 const auto& k=channel.keys;if(k.empty()){value=fallback;return true;}
 auto read=[&](const SkeletonKey& key,bool pre,SkeletonVec& out){return animation_value(pre?key.pre:key.post,pre?key.pre_expr:key.post_expr,clip,queries,lo,hi,out);};
 if(t<k.front().time)return read(k.front(),true,value);
 auto right=std::upper_bound(k.begin(),k.end(),t,[](double a,const SkeletonKey& b){return a<b.time;});
 if(right==k.end())return read(k.back(),false,value);
 auto left=right-1;if(t==left->time)return read(*left,false,value);
 const float p=float((t-left->time)/(right->time-left->time));SkeletonVec a,b,q,r;if(!read(*left,false,a)||!read(*right,true,b))return false;
 if(right->interpolation==SkeletonInterpolation::catmullrom){q=a;r=b;if(left!=k.begin()&&!read(*(left-1),false,q))return false;if(right+1!=k.end()&&!read(*(right+1),true,r))return false;}
 for(unsigned i=0;i<3;++i){if(right->interpolation==SkeletonInterpolation::catmullrom)value[i]=.5f*((2*a[i])+(-q[i]+b[i])*p+(2*q[i]-5*a[i]+4*b[i]-r[i])*p*p+(-q[i]+3*a[i]-3*b[i]+r[i])*p*p*p);
  else value[i]=a[i]+(b[i]-a[i])*ease_parameter(p,right->interpolation);
  if(!std::isfinite(value[i]))return false;
 }return true;
}
struct BoneDelta {SkeletonVec position{},rotation{},scale{1,1,1};};
bool channel_valid(const SkeletonChannel& channel,size_t expressions){double previous=-1;for(const auto& k:channel.keys){if(!std::isfinite(k.time)||k.time<=previous||k.time<0||k.time>3600)return false;previous=k.time;for(float v:k.pre)if(!std::isfinite(v)||std::abs(v)>3600)return false;for(float v:k.post)if(!std::isfinite(v)||std::abs(v)>3600)return false;for(auto id:k.pre_expr)if(unsigned(std::abs(int(id)))>expressions)return false;for(auto id:k.post_expr)if(unsigned(std::abs(int(id)))>expressions)return false;}return channel.keys.size()<=256;}
}
SkeletonVec transform_skeleton_point(const SkeletonMatrix& m,SkeletonVec p)noexcept{SkeletonVec r{};for(unsigned i=0;i<3;++i)r[i]=m.m[4*i]*p[0]+m.m[4*i+1]*p[1]+m.m[4*i+2]*p[2]+m.m[4*i+3];return r;}
bool evaluate_mod_skeleton(const ModSkeletalModel& model,const std::vector<SkeletonAnimationLayer>& layers,SkeletonPose& output){
 if(model.bones.empty()||model.bones.size()>mod_skeleton_max_bones||model.order.size()!=model.bones.size()||layers.size()>4)return false;
 std::vector<BoneDelta> delta(model.bones.size());
 for(const auto& layer:layers){if(!layer.clip||!std::isfinite(layer.seconds)||layer.seconds<0||layer.seconds>1e8||!std::isfinite(layer.weight)||layer.weight<0||layer.weight>1)return false;const auto& clip=*layer.clip;if(clip.model_identifier!=model.identifier||clip.dialect!=model.dialect||!std::isfinite(clip.duration)||clip.duration<0||clip.duration>3600||clip.tracks.size()>model.bones.size()||clip.expressions.size()>64)return false;
  double time=layer.seconds;if(clip.loop==SkeletonLoop::loop){if(clip.duration<=0)return false;time=std::fmod(time,clip.duration);}else if(clip.duration>0&&time>clip.duration){if(clip.loop==SkeletonLoop::once)continue;time=clip.duration;}
  std::vector<uint8_t> seen(model.bones.size());size_t keys=0;
  for(const auto& t:clip.tracks){if(t.bone>=model.bones.size()||seen[t.bone]||!channel_valid(t.position,clip.expressions.size())||!channel_valid(t.rotation,clip.expressions.size())||!channel_valid(t.scale,clip.expressions.size()))return false;seen[t.bone]=1;keys+=t.position.keys.size()+t.rotation.keys.size()+t.scale.keys.size();if(keys>mod_skeleton_max_keys)return false;auto& d=delta[t.bone];
   if(clip.override_previous)d=BoneDelta{};
   SkeletonVec p,r,s;if(!sample(t.position,time,{},clip,layer.queries,-1024,1024,p)||!sample(t.rotation,time,{},clip,layer.queries,-3600,3600,r)||!sample(t.scale,time,{1,1,1},clip,layer.queries,0,16,s))return false;
   for(unsigned i=0;i<3;++i){d.position[i]+=p[i]*layer.weight;d.rotation[i]+=r[i]*layer.weight;d.scale[i]*=1.f+(s[i]-1.f)*layer.weight;if(!std::isfinite(d.scale[i])||d.scale[i]<0||d.scale[i]>16.f)return false;}
  }
 }
 SkeletonPose candidate;candidate.bones.resize(model.bones.size());std::array<uint8_t,mod_skeleton_max_bones> ready{};
 for(auto i:model.order){if(i>=model.bones.size()||ready[i])return false;const auto& b=model.bones[i];const auto& d=delta[i];if(b.parent>=int(model.bones.size())||b.parent< -1||(b.parent>=0&&!ready[unsigned(b.parent)]))return false;
  auto m=around(b.pivot,add(b.rotation,d.rotation),d.position,d.scale);if(b.parent>=0)m=multiply(candidate.bones[unsigned(b.parent)],m);if(!finite(m))return false;candidate.bones[i]=m;ready[i]=1;}
 output=std::move(candidate);return true;
}
bool skeleton_attachment(const ModSkeletalModel& model,const SkeletonPose& pose,std::string_view bone,std::string_view locator,SkeletonMatrix& out){
 int i=bone_index(model,bone);if(i<0||pose.bones.size()!=model.bones.size())return false;const auto& b=model.bones[unsigned(i)];
 for(const auto& l:b.locators)if(l.name==locator){const auto m=multiply(pose.bones[unsigned(i)],multiply(translation(l.position),rotation_matrix(l.rotation)));if(!finite(m))return false;out=m;return true;}
 return false;
}
bool prepare_mod_skeletal_texture(unsigned width,unsigned height,const uint8_t* pixels,size_t count,ModSkeletalTexture& output){
 if(!width||!height||width>256||height>256||!pixels||count!=size_t(width)*height*4)return false;
 ModSkeletalTexture candidate;candidate.width=width;candidate.height=height;const unsigned largest=std::max(width,height);candidate.tile=largest<=16?16:largest<=32?32:64;candidate.columns=(width+candidate.tile-1)/candidate.tile;candidate.rows=(height+candidate.tile-1)/candidate.tile;
 unsigned side=32;while(side/(candidate.tile+2)<std::max(candidate.columns,candidate.rows))side*=2;if(side>512||!candidate.atlas.initialize(side,candidate.tile))return false;
 std::vector<uint8_t> tile(size_t(candidate.tile)*candidate.tile*4);candidate.blended_tiles.reserve(candidate.columns*candidate.rows);
 for(unsigned row=0;row<candidate.rows;++row)for(unsigned col=0;col<candidate.columns;++col){bool blend=false;
  for(unsigned y=0;y<candidate.tile;++y)for(unsigned x=0;x<candidate.tile;++x){const unsigned sx=std::min(width-1,col*candidate.tile+x),sy=std::min(height-1,row*candidate.tile+y);const auto* p=pixels+(size_t(sy)*width+sx)*4;auto* dst=tile.data()+(size_t(y)*candidate.tile+x)*4;std::memcpy(dst,p,4);blend|=p[3]!=0&&p[3]!=255;}
  if(!candidate.atlas.insert(row*candidate.columns+col,tile.data(),tile.size()))return false;
  candidate.blended_tiles.push_back(uint8_t(blend));candidate.transparent|=blend;
 }
 output=std::move(candidate);return true;
}
namespace {
SkeletonVec face_point(unsigned face,const SkeletonVec& lo,const SkeletonVec& hi,float u,float v){
 const auto lerp=[](float a,float b,float t){return a+(b-a)*t;};
 switch(face){case 0:return {lo[0],lerp(hi[1],lo[1],v),lerp(lo[2],hi[2],u)};case 1:return {hi[0],lerp(hi[1],lo[1],v),lerp(hi[2],lo[2],u)};
 case 2:return {lerp(lo[0],hi[0],u),lo[1],lerp(hi[2],lo[2],v)};case 3:return {lerp(lo[0],hi[0],u),hi[1],lerp(lo[2],hi[2],v)};
 case 4:return {lerp(hi[0],lo[0],u),lerp(hi[1],lo[1],v),lo[2]};default:return {lerp(lo[0],hi[0],u),lerp(hi[1],lo[1],v),hi[2]};}
}
std::vector<float> splits(float start,float extent,unsigned tile){std::vector<float> result{0,1};const float a=std::min(start,start+extent),b=std::max(start,start+extent);if(extent!=0){for(float p=(std::floor(a/tile)+1)*tile;p<b;p+=tile)result.push_back((p-start)/extent);}std::sort(result.begin(),result.end());return result;}
}
bool build_mod_skeletal_mesh(const ModSkeletalModel& model,const SkeletonPose& pose,const ModSkeletalTexture& texture,const SkeletonMeshInput& input,size_t max_vertices,TexturedMesh& output){
 if(!max_vertices||max_vertices>4096||model.width!=texture.width||model.height!=texture.height||!texture.tile||!texture.columns||!texture.rows||pose.bones.size()!=model.bones.size()||model.bones.size()>mod_skeleton_max_bones||model.cubes>mod_skeleton_max_cubes||texture.blended_tiles.size()!=size_t(texture.columns)*texture.rows||!std::isfinite(input.yaw)||!std::isfinite(input.scale)||input.scale<=0||input.scale>16||!std::isfinite(input.light)||input.light<0||input.light>1)return false;
 if(input.attachment&&!finite(*input.attachment))return false;
 for(double p:{input.x,input.y,input.z})if(!std::isfinite(p)||std::abs(p)>64)return false;
 for(float d:input.view_direction)if(!std::isfinite(d)||std::abs(d)>1.f)return false;
 TexturedMesh candidate;std::vector<TexturedVertex> blend;const auto yaw=rotation_matrix({0,180.f-input.yaw,0});unsigned counted=0;
 for(unsigned bi=0;bi<model.bones.size();++bi){const auto& bone=model.bones[bi];if(!finite(pose.bones[bi]))return false;for(const auto& cube:bone.cubes){if(++counted>mod_skeleton_max_cubes)return false;
  auto transform=multiply(pose.bones[bi],around(cube.pivot,cube.rotation));if(input.attachment)transform=multiply(*input.attachment,transform);transform=multiply(yaw,transform);if(!finite(transform))return false;SkeletonVec lo{},hi{};for(unsigned k=0;k<3;++k){lo[k]=cube.origin[k]-cube.inflate;hi[k]=cube.origin[k]+cube.size[k]+cube.inflate;if(!std::isfinite(lo[k])||!std::isfinite(hi[k])||hi[k]<lo[k])return false;}
  for(unsigned face=0;face<6;++face){const unsigned axis=face/2;const auto& f0=cube.faces[cube.mirror&&face<2?face^1:face];SkeletonUv f=f0;if(cube.mirror){f.u+=f.w;f.w=-f.w;}if(!f.present)continue;if(!valid_uv(f,texture.width,texture.height))return false;if(f.w==0||f.h==0||hi[(axis+1)%3]==lo[(axis+1)%3]||hi[(axis+2)%3]==lo[(axis+2)%3])continue;
   const auto us=splits(f.u,f.w,texture.tile),vs=splits(f.v,f.h,texture.tile);
   for(size_t u=1;u<us.size();++u)for(size_t v=1;v<vs.size();++v){if(candidate.vertices.size()+blend.size()+6>max_vertices)return false;
    const float um=(us[u-1]+us[u])*.5f,vm=(vs[v-1]+vs[v])*.5f;const unsigned tc=std::min(texture.columns-1,unsigned((f.u+f.w*um)/texture.tile)),tr=std::min(texture.rows-1,unsigned((f.v+f.h*vm)/texture.tile));const unsigned id=tr*texture.columns+tc;AtlasRect rect;if(!texture.atlas.find(id,rect))return false;
    const float su[]={us[u-1],us[u],us[u],us[u-1]},sv[]={vs[v-1],vs[v-1],vs[v],vs[v]};constexpr unsigned indices[]={0,1,2,0,2,3};auto& out=texture.blended_tiles[id]?blend:candidate.vertices;
    const float light=input.light*(face==2?.55f:face==3?1.f:face<2?.8f:.9f);
    for(auto k:indices){float gu=su[k],gv=sv[k];switch(f.quarter){case 1:gu=sv[k];gv=1.f-su[k];break;case 2:gu=1.f-su[k];gv=1.f-sv[k];break;case 3:gu=1.f-sv[k];gv=su[k];break;default:break;}auto p=transform_skeleton_point(transform,face_point(face,lo,hi,gu,gv));const float px=float(input.x+p[0]*input.scale/16.f),py=float(input.y+p[1]*input.scale/16.f),pz=float(input.z+p[2]*input.scale/16.f);if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(pz)||std::abs(px)>128||std::abs(py)>128||std::abs(pz)>128)return false;
     const float uu=(rect.x+std::clamp(f.u+f.w*su[k]-tc*texture.tile,0.f,float(texture.tile)))/texture.atlas.side();const float vv=1.f-(rect.y+std::clamp(f.v+f.h*sv[k]-tr*texture.tile,0.f,float(texture.tile)))/texture.atlas.side();out.push_back({px,py,pz,light,light,light,1.f,uu,vv});}
    ++candidate.stats.quads;++candidate.stats.faces;
   }
  }
 }}if(counted!=model.cubes||candidate.stats.quads==0)return false;
 candidate.stats.opaque_vertices=candidate.vertices.size();
 struct Depth {size_t start;float value;};std::vector<Depth> sorted;sorted.reserve(blend.size()/6);
 for(size_t i=0;i<blend.size();i+=6){float depth=0;for(size_t k=0;k<6;++k){const auto& p=blend[i+k];depth+=p.x*input.view_direction[0]+p.y*input.view_direction[1]+p.z*input.view_direction[2];}sorted.push_back({i,depth});}
 std::stable_sort(sorted.begin(),sorted.end(),[](const auto& a,const auto& b){return a.value>b.value;});
 for(const auto& row:sorted)candidate.vertices.insert(candidate.vertices.end(),blend.begin()+row.start,blend.begin()+row.start+6);
 output=std::move(candidate);return true;
}
}
