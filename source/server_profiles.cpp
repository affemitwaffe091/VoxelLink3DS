#include "server_profiles.hpp"
#include <algorithm>
#include <array>
namespace mc {
namespace {
constexpr size_t max_lines=32,max_line=320,max_bytes=16*1024;
bool slug(const std::string& s){
    return !s.empty()&&s.size()<=32&&std::all_of(s.begin(),s.end(),[](char c){
        return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_';
    });
}
bool record(const std::string& line,ServerProfile& out){
    std::array<std::string,4> t{};
    size_t off=0;
    for(size_t i=0;i<t.size();++i){
        auto end=line.find(' ',off);
        if(i+1<t.size()&&end==line.npos)return false;
        if(i+1==t.size()&&end!=line.npos)return false;
        t[i]=line.substr(off,end==line.npos?end:end-off);
        if(t[i].empty())return false;
        off=end==line.npos?line.size():end+1;
    }
    if(!slug(t[0]))return false;
    ServerEdition edition;
    if(t[1]=="java")edition=ServerEdition::java;
    else if(t[1]=="bedrock")edition=ServerEdition::bedrock;
    else return false;
    ServerPurpose purpose;
    if(t[2]=="fixture")purpose=ServerPurpose::fixture;
    else if(t[2]=="normal")purpose=ServerPurpose::normal;
    else return false;
    Endpoint ep;
    auto endpoint=t[3];
    if(endpoint.find(':')==endpoint.npos&&edition==ServerEdition::bedrock)endpoint+=":19132";
    if(!(purpose==ServerPurpose::fixture?parse_fixture_endpoint(endpoint,ep):parse_endpoint(endpoint,ep)))return false;
    out={std::move(t[0]),edition,purpose,std::move(ep)};return true;
}
enum class Line { ok,done,error };
Line bounded_line(std::istream& in,std::string& line,size_t& total){
    line.clear();
    for(;;){
        int c=in.get();
        if(c==std::char_traits<char>::eof())return in.eof()&&!in.bad()&&line.empty()?Line::done:Line::error;
        if(++total>max_bytes)return Line::error;
        if(c=='\n')return Line::ok;
        if(c<32||c>126||line.size()>=max_line)return Line::error;
        line.push_back(char(c));
    }
}
}
bool ServerProfiles::load(std::istream& in){
    std::vector<ServerProfile> next;std::string line;size_t total=0;
    if(bounded_line(in,line,total)!=Line::ok||line!="VLP1")return false;
    for(;;){
        if(bounded_line(in,line,total)!=Line::ok)return false;
        if(line=="END"){
            if(bounded_line(in,line,total)!=Line::done)return false;
            entries_.swap(next);return true;
        }
        ServerProfile p;
        if(next.size()>=max_lines||!record(line,p)||std::any_of(next.begin(),next.end(),[&](const ServerProfile& e){return e.id==p.id;}))return false;
        next.push_back(std::move(p));
    }
}
bool ServerProfiles::write(std::ostream& out)const {
    out<<"VLP1\n";
    for(const auto& p:entries_)out<<p.id<<' '<<(p.edition==ServerEdition::java?"java":"bedrock")<<' '
      <<(p.purpose==ServerPurpose::fixture?"fixture":"normal")<<' '<<p.endpoint.host<<':'<<p.endpoint.port<<'\n';
    out<<"END\n";return bool(out);
}
const ServerProfile* ServerProfiles::find(const std::string& id)const{
    auto it=std::find_if(entries_.begin(),entries_.end(),[&](const ServerProfile& p){return p.id==id;});
    return it==entries_.end()?nullptr:&*it;
}
}
