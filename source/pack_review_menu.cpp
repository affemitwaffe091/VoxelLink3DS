#include "pack_review_menu.hpp"
#include "app_endpoint.hpp"
namespace mc {
namespace {
bool same(const PackTicket& a,const PackTicket& b){return a.id==b.id&&a.session_generation==b.session_generation&&a.revision==b.revision;}
}
bool PackReviewMenu::sync(const std::vector<PackState>& entries){
    for(const auto& entry:entries)if(entry.stage==PackStage::offered){
        if(!open_||!same(current_.ticket,entry.ticket)){current_=entry;open_=true;checked_=verified_=false;local_result_.clear();}
        return true;
    }
    clear();return false;
}
bool PackReviewMenu::inspect_local(std::istream& in,const PackTicket& captured){
    if(!open_||!same(current_.ticket,captured))return false;
    LocalResourcePack pack;checked_=true;verified_=pack.load(in,current_.offer.sha1,true);return verified_;
}
std::string PackReviewMenu::console()const{
    if(!open_)return {};
    std::string out="Server resource pack\n";
    out+=current_.offer.required?"REQUIRED by server\n":"Optional offer\n";
    out+="Download from:\n"+printable_preview(current_.offer.url,38)+"\n";
    out+=current_.offer.sha1.empty()?"No server hash supplied\n":"SHA-1 provided; verified on download\n";
    out+="Native asset support is limited.\nUnsupported resources fail reload.\n";
    if(current_.offer.required)out+="Declining may disconnect.\n";else out+="Optional pack.\n";
    if(!local_result_.empty())out+=printable_preview(local_result_,38)+"\n";else out+="\n";
    out+="\n\n[A Accept]\n\n\n[Y Always accept this server]\n\n\n[B Decline]\n";
    return out;
}
}
