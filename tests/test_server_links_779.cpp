#include "server_links_779.hpp"
#include "gameplay_wire.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    Bytes packet{4,1,6};assert(put_string(packet,"https://example.invalid/path",32767));
    packet.push_back(0);packet.insert(packet.end(),{8,0,6,'C','u','s','t','o','m'});assert(put_string(packet,"https://community.example.invalid/",32767));
    packet.insert(packet.end(),{1,2});assert(put_string(packet,"https://secret@example.invalid/",32767));
    packet.insert(packet.end(),{1,1});assert(put_string(packet,"javascript:alert(1)",32767));
    ServerLinks779 links;assert(decode_server_links779(packet,links,decode_plain_notice779));
    assert(links.entries.size()==2&&links.omitted==2&&links.entries[0].known_type==6&&links.entries[0].label=="Website"&&links.entries[1].known_type==255&&links.entries[1].label=="Custom");
    assert(!display_server_https779("https://example.invalid\\x")&&!display_server_https779("https:///path")&&!display_server_https779("http://example.invalid")&&!display_server_https779("https://%61@example.invalid"));
    for(size_t n=0;n<packet.size();++n){Bytes cut(packet.begin(),packet.begin()+n);assert(!decode_server_links779(cut,links,decode_plain_notice779)&&links.entries.size()==2);}
    assert(decode_server_links779(Bytes{0},links,decode_plain_notice779)&&links.entries.empty()&&!links.omitted);
    puts("PASS actual server links type/custom structures, inert HTTPS filter and transactional truncations");
}
