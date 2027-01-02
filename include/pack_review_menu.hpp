#pragma once
#include "resource_pack_stack.hpp"
namespace mc {
// Owner-only local modal. No network, no automatic file access, and no
// permission to activate a catalog. Caller invokes inspection on explicit X.
class PackReviewMenu {
    PackState current_{};bool open_=false,checked_=false,verified_=false;std::string local_result_;
public:
    bool sync(const std::vector<PackState>&);
    bool open()const{return open_;}
    const PackTicket* ticket()const{return open_?&current_.ticket:nullptr;}
    bool inspect_local(std::istream&,const PackTicket& captured);
    std::string verified_digest()const{return open_&&verified_?current_.offer.sha1:std::string{};}
    void local_result(const std::string& message){local_result_=message.substr(0,120);}
    std::string console()const;
    void clear(){open_=checked_=verified_=false;current_={};local_result_.clear();}
};
}
