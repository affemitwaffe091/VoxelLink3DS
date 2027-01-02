#include "resource_pack_format.hpp"
#include <jansson.h>
#include <memory>
namespace mc { namespace {
bool bounded(std::string_view s){if(s.empty()||s.size()>128*1024)return false;unsigned d=0;bool str=false,esc=false;for(char c:s){if(str){if(esc)esc=false;else if(c==92)esc=true;else if(c==34)str=false;continue;}if(c==34)str=true;else if(c=='['||c=='{'){if(++d>24)return false;}else if(c==']'||c=='}'){if(!d)return false;--d;}}return !str&&!d;}
bool less(PackFormatVersion a,PackFormatVersion b){return a.major<b.major||(a.major==b.major&&a.minor<b.minor);}
bool component(json_t* v,uint16_t& n){if(!json_is_integer(v)||json_integer_value(v)<0||json_integer_value(v)>65535)return false;n=uint16_t(json_integer_value(v));return true;}
bool version(json_t* v,PackFormatVersion& n,bool upper){if(json_is_integer(v)){n.minor=upper?65535:0;return component(v,n.major)&&n.major>0;}if(!json_is_array(v)||json_array_size(v)!=2)return false;return component(json_array_get(v,0),n.major)&&n.major>0&&component(json_array_get(v,1),n.minor);}
}
ResourcePackFormatReport parse_resource_pack_format(std::string_view metadata,PackFormatVersion target){ResourcePackFormatReport r;auto bad=[&](){r.status=ResourcePackFormatStatus::malformed;return r;};if(!bounded(metadata)||!target.major)return bad();std::unique_ptr<json_t,decltype(&json_decref)> doc(json_loadb(metadata.data(),metadata.size(),JSON_REJECT_DUPLICATES,nullptr),json_decref);auto p=json_object_get(doc.get(),"pack");if(!json_is_object(p))return bad();auto min=json_object_get(p,"min_format"),max=json_object_get(p,"max_format"),legacy=json_object_get(p,"supported_formats"),single=json_object_get(p,"pack_format");if(min||max){if(!min||!max||!version(min,r.minimum,false)||!version(max,r.maximum,true))return bad();}
 else if(legacy){if(json_is_integer(legacy)){if(!version(legacy,r.minimum,false)||!version(legacy,r.maximum,true))return bad();}else if(json_is_array(legacy)&&json_array_size(legacy)==2){if(!version(json_array_get(legacy,0),r.minimum,false)||!version(json_array_get(legacy,1),r.maximum,true))return bad();}else if(json_is_object(legacy)){if(!version(json_object_get(legacy,"min_inclusive"),r.minimum,false)||!version(json_object_get(legacy,"max_inclusive"),r.maximum,true))return bad();}else return bad();}
 else if(single){if(!json_is_integer(single)||!version(single,r.minimum,false)||!version(single,r.maximum,true))return bad();}else return r;
 if(less(r.maximum,r.minimum))return bad();
 r.declared=true;r.status=less(target,r.minimum)||less(r.maximum,target)?ResourcePackFormatStatus::incompatible:ResourcePackFormatStatus::compatible;return r;}
}
