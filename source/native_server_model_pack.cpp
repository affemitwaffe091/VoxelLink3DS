#include "native_server_model_pack.hpp"
#include "resource_pack_format.hpp"
#include "texture_override.hpp"
#include <jansson.h>
#include <chrono>
#include <algorithm>
#include <fstream>
#include <memory>
#include <sstream>
#include <set>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
namespace mc { namespace {
constexpr uint64_t minimum_config_budget=180000,audit_cap=1024*1024;
constexpr auto marker_name="server-model-audit.vsa";
bool hex(const std::string& s,size_t n){return s.size()==n&&std::all_of(s.begin(),s.end(),[](char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f');});}
bool same_ticket(const PackTicket& a,const PackTicket& b){return a.id==b.id&&a.session_generation==b.session_generation&&a.revision==b.revision;}
bool verified(const NativeServerModelLayer& l,uint64_t session){const auto& p=l.state;return l.archive&&session&&p.ticket.session_generation==session&&p.offer.session_generation==session&&p.ticket.id==p.offer.id&&p.ticket.revision&&(p.stage==PackStage::verified_local||p.stage==PackStage::applied)&&p.offer.sha1==l.archive->verified_sha1()&&hex(p.offer.sha1,40)&&hex(l.archive->verified_sha256(),64)&&l.archive->entries();}
bool build_stack(const std::vector<const LocalResourcePack*>& local,const std::vector<NativeServerModelLayer>& server,uint64_t session,std::vector<const LocalResourcePack*>& all,NativeServerModelCandidate& c){
    if(!session||local.size()>4||server.size()>ResourcePackStack::cap||local.size()+server.size()>8)return false;
    std::set<std::string> hashes;std::set<std::array<uint8_t,16>> ids;size_t bytes=0;uint64_t revision=0;
    auto add=[&](const LocalResourcePack* p){if(!p||!hex(p->verified_sha256(),64)||!p->entries()||!hashes.insert(p->verified_sha256()).second||p->archive_bytes()>32u*1024u*1024u-bytes)return false;bytes+=p->archive_bytes();all.push_back(p);return true;};
    for(auto* p:local){if(!add(p))return false;c.ordered_local_sha256.push_back(p->verified_sha256());}
    for(auto& row:server){if(!verified(row,session)||row.state.ticket.revision<=revision||!ids.insert(row.state.ticket.id).second||!add(row.archive))return false;revision=row.state.ticket.revision;c.ordered_server.push_back({row.state.ticket,row.archive->verified_sha1(),row.archive->verified_sha256()});}
    c.session_generation=session;return true;
}
bool ends(std::string_view value,std::string_view suffix){return value.size()>=suffix.size()&&value.substr(value.size()-suffix.size())==suffix;}
bool supported_path(const std::string& path){std::string_view p(path);if(p.rfind("assets/",0)!=0)return false;auto sep=p.find('/',7);if(sep==p.npos||sep==7)return false;auto ns=p.substr(7,sep-7),part=p.substr(sep+1);return(ns=="minecraft"&&part.rfind("blockstates/",0)==0&&ends(part,".json"))||(part.rfind("models/block/",0)==0&&ends(part,".json"))||(part.rfind("textures/block/",0)==0&&ends(part,".png"));}
bool strict_metadata(const LocalResourcePack& p){std::vector<uint8_t> bytes;if(!p.read_asset("pack.mcmeta",bytes,64*1024)||bytes.empty())return false;std::string_view text(reinterpret_cast<const char*>(bytes.data()),bytes.size());if(parse_resource_pack_format(text,{104,0}).status!=ResourcePackFormatStatus::compatible)return false;std::unique_ptr<json_t,decltype(&json_decref)> doc(json_loadb(text.data(),text.size(),JSON_REJECT_DUPLICATES,nullptr),json_decref);if(!json_is_object(doc.get())||json_object_size(doc.get())!=1)return false;auto pack=json_object_get(doc.get(),"pack");if(!json_is_object(pack))return false;const char* key;json_t* val;json_object_foreach(pack,key,val){(void)val;std::string_view k(key);if(k!="description"&&k!="pack_format"&&k!="supported_formats"&&k!="min_format"&&k!="max_format")return false;}return true;}
bool strict_paths(const std::vector<NativeServerModelLayer>& server,std::set<std::string>& paths,const std::atomic<bool>& cancel){for(const auto& l:server){if(cancel.load()||l.archive->ignored_entries()||!strict_metadata(*l.archive))return false;for(const auto& p:l.archive->paths()){if(cancel.load())return false;if(p=="pack.mcmeta")continue;if(!supported_path(p)||paths.size()>=4096)return false;paths.insert(p);}}return server.empty()||!paths.empty();}
bool regular_size(const std::string& path,uint64_t& size){struct stat s{};
#ifdef __3DS__
    if(stat(path.c_str(),&s)!=0)return false;
#else
    if(lstat(path.c_str(),&s)!=0)return false;
#endif
    if(!S_ISREG(s.st_mode)||s.st_size<0)return false;
    size=uint64_t(s.st_size);return true;}
bool absent(const std::string& path){struct stat s{};
#ifdef __3DS__
    return stat(path.c_str(),&s)!=0&&errno==ENOENT;
#else
    return lstat(path.c_str(),&s)!=0&&errno==ENOENT;
#endif
}
bool text_exact(const std::string& path,const std::string& expected,const std::atomic<bool>& cancel){uint64_t n;if(cancel.load()||!regular_size(path,n)||n!=expected.size()||n>audit_cap)return false;std::ifstream in(path,std::ios::binary);char b[4096];size_t pos=0;while(pos<expected.size()){if(cancel.load())return false;size_t k=std::min(sizeof b,expected.size()-pos);if(!in.read(b,k)||!std::equal(b,b+k,expected.data()+pos))return false;pos+=k;}return !cancel.load()&&in.peek()==std::char_traits<char>::eof()&&!in.bad();}
bool audit_prefix(const NativeLayeredInstall& a,const std::atomic<bool>& cancel,std::string& prefix){uint64_t n;std::string hash;if(!regular_size(a.visual_root+"/receipt.txt",n)||n>8192||!hex(a.stack_digest,64)||!hex(a.base_receipt_sha256,64))return false;std::ifstream in(a.visual_root+"/receipt.txt",std::ios::binary);if(!hash_vft_stream(in,hash,&cancel))return false;prefix="VSERVERMODEL2 779 "+a.stack_digest+" "+a.base_receipt_sha256+" "+hash+" ";return true;}
bool audit_text(const NativeLayeredInstall& a,const std::set<std::string>& paths,const std::atomic<bool>& cancel,std::string& text){std::string prefix;if(!audit_prefix(a,cancel,prefix))return false;std::ostringstream s;for(auto& path:paths)s<<path<<'\n';s<<"END\n";auto body=s.str();if(body.size()>audit_cap-256)return false;std::istringstream hash_input(body);std::string digest;if(!hash_vft_stream(hash_input,digest,&cancel))return false;text=prefix+digest+"\n"+body;return true;}
bool audit_marker_valid(const NativeLayeredInstall& a,const std::set<std::string>& required,const std::vector<const LocalResourcePack*>& all,const std::atomic<bool>& cancel){
    std::string prefix;if(!audit_prefix(a,cancel,prefix))return false;auto path=a.visual_root+"/"+marker_name;uint64_t size;if(!regular_size(path,size)||!size||size>audit_cap)return false;std::ifstream in(path,std::ios::binary);std::string file(size_t(size),'\0');size_t pos=0;while(pos<file.size()){if(cancel.load())return false;size_t n=std::min<size_t>(4096,file.size()-pos);if(!in.read(file.data()+pos,n))return false;pos+=n;}if(in.peek()!=std::char_traits<char>::eof()||file.rfind(prefix,0)!=0)return false;auto end=file.find('\n');if(end!=prefix.size()+64)return false;std::string expected=file.substr(prefix.size(),64),body=file.substr(end+1),digest;if(!hex(expected,64))return false;std::istringstream hash_input(body);if(!hash_vft_stream(hash_input,digest,&cancel)||digest!=expected)return false;
    if(!ends(body,"END\n"))return false;
    std::istringstream rows(body);std::set<std::string> paths;std::string row,previous;bool ended=false;while(std::getline(rows,row)){if(cancel.load())return false;if(row=="END"){ended=true;break;}if(row.size()>240||row.empty()||row<=previous||paths.size()>=8192||!paths.insert(row).second||!std::any_of(all.begin(),all.end(),[&](const auto* p){return p->has_asset(row);}))return false;previous=row;}return ended&&!std::getline(rows,row)&&std::includes(paths.begin(),paths.end(),required.begin(),required.end());
}
bool publish_marker(const std::string& root,const std::string& text,const std::atomic<bool>& cancel){auto dest=root+"/"+marker_name,stage=dest+".part";if(text_exact(dest,text,cancel))return true;if(cancel.load()||!absent(dest))return false;if(!absent(stage)){if(!text_exact(stage,text,cancel))return false;}else{int fd=open(stage.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}bool ok=std::fwrite(text.data(),1,text.size(),f)==text.size()&&std::fflush(f)==0;if(std::fclose(f)!=0)ok=false;if(!ok){unlink(stage.c_str());return false;}}
    if(cancel.load()||!absent(dest)||rename(stage.c_str(),dest.c_str())!=0)return false;
    return text_exact(dest,text,cancel);}
bool no_new_approximation(const NativeMaterialProjectionReport& a,const NativeIconProjectionReport& i,const NativeMaterialProjectionReport& b,const NativeIconProjectionReport& j){return a.dynamic_approximate_states<=b.dynamic_approximate_states&&a.weighted_representative-a.weighted_runtime<=b.weighted_representative-b.weighted_runtime&&a.animated_first_frame_tiles-a.animated_runtime_tiles<=b.animated_first_frame_tiles-b.animated_runtime_tiles&&i.model_proxy<=j.model_proxy;}
} // namespace
bool native_server_model_candidate_current(const NativeServerModelCandidate& candidate,const std::vector<std::string>& local,const std::vector<NativeServerModelCurrentLayer>& server,uint64_t session){
    if(!candidate.owner_ready||!session||candidate.session_generation!=session||local!=candidate.ordered_local_sha256||server.size()!=candidate.ordered_server.size())return false;
    for(auto& hash:local)if(!hex(hash,64))return false;
    for(size_t i=0;i<server.size();++i){const auto& a=candidate.ordered_server[i];const auto& b=server[i];const auto& p=b.state;if(p.ticket.session_generation!=session||p.offer.session_generation!=session||p.ticket.id!=p.offer.id||!p.ticket.revision||(p.stage!=PackStage::verified_local&&p.stage!=PackStage::applied)||!same_ticket(a.ticket,p.ticket)||a.sha1!=p.offer.sha1||!hex(p.offer.sha1,40)||a.sha256!=b.verified_sha256||!hex(b.verified_sha256,64))return false;}
    return true;
}
bool native_server_model_candidate_current(const NativeServerModelCandidate& candidate,const std::vector<const LocalResourcePack*>& local,const std::vector<NativeServerModelLayer>& server,uint64_t session){
    std::vector<std::string> hashes;std::vector<NativeServerModelCurrentLayer> rows;
    for(auto* p:local){if(!p)return false;hashes.push_back(p->verified_sha256());}for(auto& row:server){if(!verified(row,session))return false;rows.push_back({row.state,row.archive->verified_sha256()});}return native_server_model_candidate_current(candidate,hashes,rows,session);
}
NativeServerModelStatus prepare_native_server_model(const std::string& jar,const std::string& root,const std::string& parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& local,const std::vector<NativeServerModelLayer>& server,uint64_t session,const NativeServerModelPolicy& policy,ResourceProgress& progress,NativeServerModelCandidate& out){
    auto start=std::chrono::steady_clock::now();auto expired=[&](){return !policy.explicit_offline_prepare&&policy.remaining_ms&&uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count())>=policy.remaining_ms;};
    auto finish=[&](NativeServerModelStatus status){if(progress.cancel.load())status=NativeServerModelStatus::cancelled;const bool ok=status==NativeServerModelStatus::ready_for_owner||status==NativeServerModelStatus::prepared_offline;progress.error.store(ok?ResourceError::none:ResourceError::integrity);progress.state.store(status==NativeServerModelStatus::cancelled?ResourceState::cancelled:ok?ResourceState::complete:ResourceState::failed);return status;};
    progress.state.store(ResourceState::working);progress.error.store(ResourceError::none);if(progress.cancel.load())return finish(NativeServerModelStatus::cancelled);
    if(!policy.no_authoritative_world||(!policy.configuration_phase&&!policy.explicit_offline_prepare))return finish(NativeServerModelStatus::unsafe_phase);
    NativeServerModelCandidate next;std::vector<const LocalResourcePack*> all;if(protocol!=779||!build_stack(local,server,session,all,next))return finish(NativeServerModelStatus::invalid_stack);
    std::set<std::string> paths;if(!strict_paths(server,paths,progress.cancel))return finish(NativeServerModelStatus::unsupported_content);
    NativeVersionReport base;std::array<uint8_t,32> source{};bool latest=false;if(!validate_native_runtime_version(root,protocol,base,source,latest,&progress.cancel)||(!server.empty()&&!latest))return finish(NativeServerModelStatus::invalid_stack);
    NativeLayeredInstall local_visual;if(!local.empty()&&!validate_native_layered_runtime_pack(root,parent,protocol,local,local_visual,&progress.cancel))return finish(NativeServerModelStatus::cache_miss);
    auto publish=[&](){if(progress.cancel.load())return finish(NativeServerModelStatus::cancelled);if(expired())return finish(NativeServerModelStatus::deadline);next.owner_ready=policy.configuration_phase&&!policy.explicit_offline_prepare;bool ready=next.owner_ready;out=std::move(next);return finish(ready?NativeServerModelStatus::ready_for_owner:NativeServerModelStatus::prepared_offline);};
    if(server.empty()){if(local.empty()){next.direct_base=true;next.visuals.visual_root=base.asset_root;next.visuals.base_asset_root=base.asset_root;next.visuals.item_digest=source;next.visuals.vft_sha256=base.vft_sha256;next.visuals.bytes=base.bytes;std::ifstream receipt(base.asset_root+"/receipt.txt",std::ios::binary);if(!hash_vft_stream(receipt,next.visuals.base_receipt_sha256,&progress.cancel))return finish(NativeServerModelStatus::invalid_stack);next.visuals.generation=base.generation;next.visuals.latest=latest;next.visuals.matches_selected_base=true;}else next.visuals=std::move(local_visual);return publish();}
    std::string stack;if(!native_layer_stack_id(protocol,all,stack))return finish(NativeServerModelStatus::invalid_stack);
    const auto& base_material=local.empty()?base.materials:local_visual.report.materials;const auto& base_icons=local.empty()?base.icons:local_visual.report.icons;
    auto acceptable=[&](const NativeLayeredInstall& x){return !x.report.lost_states&&!x.report.lost_icons&&no_new_approximation(x.report.materials,x.report.icons,base_material,base_icons);};
    NativeLayeredInstall candidate;std::string marker;if(validate_native_layered_pack(root,parent,protocol,stack,candidate,&progress.cancel)&&acceptable(candidate)&&audit_marker_valid(candidate,paths,all,progress.cancel)){next.visuals=std::move(candidate);return publish();}
    if(expired())return finish(NativeServerModelStatus::deadline);
    if(!policy.allow_uncached)return finish(NativeServerModelStatus::cache_miss);
    if(!policy.explicit_offline_prepare&&policy.remaining_ms<minimum_config_budget)return finish(NativeServerModelStatus::deadline);
    NativeLayerReadAudit reads;if(!generate_native_layered_pack(jar,root,parent,protocol,all,progress,candidate,false,&reads))return finish(NativeServerModelStatus::projection_failed);
    progress.state.store(ResourceState::working);
    if(expired())return finish(NativeServerModelStatus::deadline);
    if(!acceptable(candidate)||!std::includes(reads.paths.begin(),reads.paths.end(),paths.begin(),paths.end()))return finish(NativeServerModelStatus::unsupported_content);
    if(!audit_text(candidate,reads.paths,progress.cancel,marker)||!publish_marker(candidate.visual_root,marker,progress.cancel))return finish(NativeServerModelStatus::projection_failed);
    next.visuals=std::move(candidate);return publish();
}
}
