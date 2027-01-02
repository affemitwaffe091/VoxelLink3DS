#include "resource_pack_stack.hpp"
#include <algorithm>
namespace mc {
namespace {
bool hash_ok(const std::string& s){return s.size()==40&&std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});}
bool url_ok(const std::string& s){return s.size()<=2048&&(s.rfind("https://",0)==0||s.rfind("http://",0)==0)&&s.size()>7&&s.find('@')==s.npos&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=33&&c<=126;});}
}
Bytes pack_reply_body(const PackReply& reply){
    Bytes out(reply.ticket.id.begin(),reply.ticket.id.end());put_var(out,uint32_t(reply.response));return out;
}
PackState* ResourcePackStack::find(const PackTicket& t){
    if(t.session_generation!=session_)return nullptr;
    auto i=std::find_if(entries_.begin(),entries_.end(),[&](const PackState& p){return p.ticket.id==t.id&&p.ticket.revision==t.revision;});
    return i==entries_.end()?nullptr:&*i;
}
bool ResourcePackStack::begin(uint64_t fresh,std::vector<PackState>& retired){
    if(!fresh||fresh<=session_)return false;
    retired.swap(entries_);entries_.clear();session_=fresh;next_revision_=0;last_catalog_=0;return true;
}
bool ResourcePackStack::offer(const ResourcePackOffer& o,PackTicket& out,std::vector<PackState>& retired){
    if(!session_||o.session_generation!=session_||o.url.size()>2048||o.sha1.size()>40||next_revision_==UINT64_MAX)return false;
    auto old=std::find_if(entries_.begin(),entries_.end(),[&](const PackState& p){return p.offer.id==o.id;});
    if(old==entries_.end()&&entries_.size()>=cap)return false;
    retired.clear();if(old!=entries_.end()){retired.push_back(std::move(*old));entries_.erase(old);}
    out={o.id,session_,++next_revision_};entries_.push_back({out,o,PackStage::offered,0});return true;
}
bool ResourcePackStack::decide(const PackTicket& t,bool allow,PackReply& reply){
    auto* p=find(t);if(!p||p->stage!=PackStage::offered)return false;
    // Empty/unverified digest or unsupported URL can be declined but not accepted.
    if(allow&&((!p->offer.sha1.empty()&&!hash_ok(p->offer.sha1))||!url_ok(p->offer.url)))return false;
    p->stage=allow?PackStage::accepted:PackStage::declined;
    reply={t,allow?PackResponse779::accepted:PackResponse779::declined};return true;
}
bool ResourcePackStack::verified_local(const PackTicket& t,const LocalResourcePack& pack,PackReply& reply){
    auto* p=find(t);if(!p||p->stage!=PackStage::accepted||(!p->offer.sha1.empty()&&pack.verified_sha1()!=p->offer.sha1)||!hash_ok(pack.verified_sha1())||pack.entries()==0)return false;
    p->offer.sha1=pack.verified_sha1();p->stage=PackStage::verified_local;reply={t,PackResponse779::downloaded};return true;
}
bool ResourcePackStack::applied(const PackTicket& t,const std::string& digest,uint64_t catalog,PackReply& reply){
    auto* p=find(t);if(!p||p->stage!=PackStage::verified_local||digest!=p->offer.sha1||catalog<=last_catalog_)return false;
    p->stage=PackStage::applied;p->catalog_generation=catalog;last_catalog_=catalog;reply={t,PackResponse779::successfully_loaded};return true;
}
bool ResourcePackStack::fail(const PackTicket& t,PackResponse779 code,PackReply& reply){
    auto* p=find(t);if(!p)return false;
    bool ok=(code==PackResponse779::invalid_url&&p->stage==PackStage::offered&&!url_ok(p->offer.url))||
      (code==PackResponse779::failed_download&&p->stage==PackStage::accepted)||
      (code==PackResponse779::failed_reload&&p->stage==PackStage::verified_local)||
      (code==PackResponse779::discarded&&(p->stage==PackStage::accepted||p->stage==PackStage::verified_local));
    if(!ok)return false;
    p->stage=PackStage::failed;reply={t,code};return true;
}
bool ResourcePackStack::pop(const std::array<uint8_t,16>* id,std::vector<PackState>& retired){
    retired.clear();
    if(!id){retired.swap(entries_);return true;}
    auto old=std::find_if(entries_.begin(),entries_.end(),[&](const PackState& p){return p.offer.id==*id;});
    if(old==entries_.end())return true; // idempotent remove
    retired.push_back(std::move(*old));entries_.erase(old);return true;
}
}
